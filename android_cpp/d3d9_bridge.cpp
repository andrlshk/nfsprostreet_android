#include "d3d9_bridge.h"
#include "ps_vk_d3d9_router.h"
#include "fx_fast_view.h"
#include "runtime_log.h"
#include "dxt_shadow.h"
#include "vertex_formats.h"
#include <d3d9.h>
#include <algorithm>
#include <map>
#include <type_traits>
#include <unordered_map>
#include <cstring>
#include <cmath>
#include <stdexcept>
#ifdef __ANDROID__
#include <android/native_window.h>
#endif
#include <atomic>
#include <chrono>
#include <thread>
#include <cstdlib>

extern "C" IDirect3D9* Direct3DCreate9(UINT sdk);
extern "C" void dxvkAndroidSetWindow(ANativeWindow* window);
extern "C" HWND dxvkAndroidGetWindowHandle();
extern "C" void dxvkAndroidSetRenderSize(uint32_t width,uint32_t height);
void setD3D9RenderSize(unsigned width,unsigned height){dxvkAndroidSetRenderSize(width,height);}
#ifndef __ANDROID__
extern "C" ANativeWindow* dxvkCreateTestWindow();
extern "C" void dxvkDestroyTestWindow(ANativeWindow* window);
#endif
extern "C" thread_local uint32_t g_d3d9_guest_ret;
extern "C" void gfx_prefs_tick(long);
extern "C" void ps_reg_set_res(uint32_t,uint32_t);
extern "C" void dxvk_ps_take_cpu_diag(uint32_t*,int*,int*);
extern "C" int ps_vb_noow_enabled(void);
extern "C" int ps_vb_wrap_disc_enabled(void);
extern "C" int ps_cube_swap_enabled(void);
extern "C" int ps_cube_rgba8_enabled(void);
extern "C" int ps_sh_res(void);
extern "C" int ps_no_fx_cache(void);
extern "C" int ps_fx_sr_active(void);
extern "C" void ps_fx_sr_note_rs(uint32_t rs,uint32_t prev_val,uint8_t was_valid);
extern "C" void ps_fx_sr_note_samp(uint32_t st,uint32_t tp,uint32_t prev_val,uint8_t was_valid);
extern "C" void ps_fx_sr_note_tex(uint32_t st,uint32_t prev_tex,uint8_t was_valid);
extern "C" void ps_fx_sr_note_vs(uint32_t prev_vs,uint8_t was_valid);
extern "C" void ps_fx_sr_note_ps(uint32_t prev_ps,uint8_t was_valid);
extern "C" void ps_fx_sr_note_vsc_one(uint32_t reg,const float* prev_val,uint8_t was_valid,uint64_t prev_tag,uint32_t prev_ver);
extern "C" void ps_fx_sr_note_psc_one(uint32_t reg,const float* prev_val,uint8_t was_valid,uint64_t prev_tag,uint32_t prev_ver);
static uint32_t g_cubeRT=0,g_cubeStatic=0,g_cubeRTFace[6]={};
static int g_activeRTFace=-1;
static uint32_t g_cubeRTBinds[6]={},g_cubeRTDraws[6]={};
extern "C" void ps_d3d9_take_cube_stats(uint32_t* out_rt,uint32_t* out_st,uint32_t binds[6],uint32_t draws[6]){
    if(out_rt)*out_rt=g_cubeRT;
    if(out_st)*out_st=g_cubeStatic;
    for(int i=0;i<6;++i){binds[i]=g_cubeRTBinds[i];g_cubeRTBinds[i]=0;draws[i]=g_cubeRTDraws[i];g_cubeRTDraws[i]=0;}
}
extern "C" void plat_audio_get_stats(uint64_t*,uint64_t*,uint64_t*,uint32_t*);
namespace {
constexpr uint32_t methodBase=0x7e000000;
enum class Kind:uint32_t {D3D9=1,Device=2,Texture=3,Cube=4,Surface=5,VertexBuffer=6,IndexBuffer=7,
    VertexShader=8,PixelShader=9,Declaration=10,StateBlock=11,Query=12,SwapChain=13,VolumeTexture=14,Volume=15};
// mirror: guest copy of a dynamic write-only buffer (d3d9_locks.inc lockBuffer).
struct Object {IUnknown* native;Kind kind;uint32_t references=1;CompressedView compressed;uint32_t parent=0;uint32_t children=0;uint32_t mirror=0;uint32_t bufSize=0;uint32_t writtenHi=0;uint64_t drawnMask=0;uint32_t fxPins=0;uint8_t isAssetTex=0;uint8_t nativeHeldByFx=0;uint8_t isDynVB=0;};
static uint32_t g_fx_vs_epoch=1u, g_fx_ps_epoch=1u;
static uint16_t g_ext_samp_dirty_mask=0u;
std::unordered_map<uint32_t,Object> objects;
// Ordinary Device methods dominate a frame. Retain its validated handle so
// setters/draws do not repeat the registry hash lookup. Never cache QI/refcounts.
uint32_t hotDeviceAddress=0;IUnknown* hotDeviceNative=nullptr;
std::map<IUnknown*,uint32_t> addresses;
void* guestBase;
uint32_t (*allocateGuest)(uint32_t);
void (*freeGuest)(uint32_t);
std::atomic<ANativeWindow*> hostWindow{nullptr};
std::atomic<bool> surfaceRequested{false},surfaceAvailable{false};
void* pointer(uint32_t address){return address?static_cast<uint8_t*>(guestBase)+address:nullptr;}
void write(uint32_t address,uint32_t value){if(!address)throw std::runtime_error("Null D3D9 output");std::memcpy(pointer(address),&value,4);}
uint32_t wrap(IUnknown* native,Kind kind){
    if(!native)return 0;auto previous=addresses.find(native);if(previous!=addresses.end()){++objects.at(previous->second).references;return previous->second;}
    static constexpr uint32_t sizes[]={0,17,119,22,22,17,14,14,5,5,5,6,8,10,22,11};
    uint32_t count=sizes[static_cast<uint32_t>(kind)];
    uint32_t table=allocateGuest(count*4),object=allocateGuest(4);
    for(uint32_t i=0;i<count;++i)write(table+i*4,methodBase+static_cast<uint32_t>(kind)*4096+i*16);
    write(object,table);objects.emplace(object,Object{native,kind});addresses.emplace(native,object);return object;
}
// The guest handle's kind decides the interface: D3D9 interfaces form single
// inheritance chains from IUnknown, so once the kind matches, static_cast is
// exact. dynamic_cast on every SetTexture/SetStreamSource cost ~3% of a race.
template<class T>bool kindMatches(Kind kind){
    if constexpr(std::is_same_v<T,IDirect3DSurface9>)return kind==Kind::Surface;
    else if constexpr(std::is_same_v<T,IDirect3DBaseTexture9>)return kind==Kind::Texture||kind==Kind::Cube||kind==Kind::VolumeTexture;
    else if constexpr(std::is_same_v<T,IDirect3DTexture9>)return kind==Kind::Texture;
    else if constexpr(std::is_same_v<T,IDirect3DCubeTexture9>)return kind==Kind::Cube;
    else if constexpr(std::is_same_v<T,IDirect3DVolumeTexture9>)return kind==Kind::VolumeTexture;
    else if constexpr(std::is_same_v<T,IDirect3DVolume9>)return kind==Kind::Volume;
    else if constexpr(std::is_same_v<T,IDirect3DVertexBuffer9>)return kind==Kind::VertexBuffer;
    else if constexpr(std::is_same_v<T,IDirect3DIndexBuffer9>)return kind==Kind::IndexBuffer;
    else if constexpr(std::is_same_v<T,IDirect3DVertexShader9>)return kind==Kind::VertexShader;
    else if constexpr(std::is_same_v<T,IDirect3DPixelShader9>)return kind==Kind::PixelShader;
    else if constexpr(std::is_same_v<T,IDirect3DVertexDeclaration9>)return kind==Kind::Declaration;
    else return false;
}
/* 96 KB 2-way associative cache (2048 sets x 2 ways x 24B = 4096 entries) + 1-slot MRU.
 * v0.9.3 showed 256x2 (512 entries) thrashed in races (unordered_map::find ~14.1%). */
struct ObjCacheEnt{uint32_t addr;uint32_t kind;IUnknown* native;Object* obj;};
constexpr uint32_t kObjCacheSets=2048u;
static ObjCacheEnt g_objCache[kObjCacheSets][2]{};
static ObjCacheEnt g_objMru{};
static inline ObjCacheEnt* objCacheSet(uint32_t addr){
    return g_objCache[((addr>>4)*0x9e3779b1u)>>21];
}
static inline void cachePutObj(uint32_t addr,Object* obj){
    ObjCacheEnt e{addr,uint32_t(obj->kind),obj->native,obj};
    g_objMru=e;
    auto* set=objCacheSet(addr);
    if(set[0].addr==addr){set[0]=e;return;}
    if(set[1].addr==addr){set[1]=set[0];set[0]=e;return;}
    set[1]=set[0];set[0]=e;
}
static inline void cacheEraseObj(uint32_t addr){
    if(g_objMru.addr==addr)g_objMru={};
    auto* set=objCacheSet(addr);
    if(set[0].addr==addr)set[0]={};
    if(set[1].addr==addr)set[1]={};
}
static inline Object* findObjectCached(uint32_t address){
    if(__builtin_expect(!address,0))return nullptr;
    if(__builtin_expect(g_objMru.addr==address&&g_objMru.obj,1))return g_objMru.obj;
    auto* set=objCacheSet(address);
    if(__builtin_expect(set[0].addr==address&&set[0].obj,1)){g_objMru=set[0];return set[0].obj;}
    if(__builtin_expect(set[1].addr==address&&set[1].obj,1)){ObjCacheEnt t=set[1];set[1]=set[0];set[0]=t;g_objMru=t;return t.obj;}
    auto found=objects.find(address);
    if(found==objects.end())return nullptr;
    Object* obj=&found->second;
    cachePutObj(address,obj);
    return obj;
}
template<class T>T* nativeObject(uint32_t address){
    if(!address)return nullptr;
    IUnknown* nat=nullptr; Kind k=Kind::D3D9;
    if(__builtin_expect(g_objMru.addr==address&&g_objMru.native,1)){nat=g_objMru.native;k=static_cast<Kind>(g_objMru.kind);}
    else{
        Object* obj=findObjectCached(address);
        if(!obj)throw std::runtime_error("Invalid D3D9 resource handle");
        nat=obj->native;k=obj->kind;
    }
    if(kindMatches<T>(k))return static_cast<T*>(nat);
    auto native=dynamic_cast<T*>(nat);
    if(!native){
        static int mmLog=0;
        if(mmLog++<12){NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","D3D9 mismatch addr=%08x actualKind=%u caller=%08x",address,uint32_t(k),g_d3d9_guest_ret);}
        throw std::runtime_error("D3D9 resource interface mismatch");
    }
    return native;
}
uint32_t wrapTexture(IDirect3DBaseTexture9* texture){if(!texture)return 0;switch(texture->GetType()){case D3DRTYPE_TEXTURE:return wrap(texture,Kind::Texture);case D3DRTYPE_CUBETEXTURE:return wrap(texture,Kind::Cube);case D3DRTYPE_VOLUMETEXTURE:return wrap(texture,Kind::VolumeTexture);default:throw std::runtime_error("Unknown D3D9 base texture type");}}
void releaseObjectLocks(uint32_t address);
void retireGuestObject(uint32_t address);
static std::atomic<double> g_rel_ar{2400.0 / 1080.0 * 0.5625};
extern "C" double ps_get_rel_ar(void){return g_rel_ar.load(std::memory_order_relaxed);}
extern "C" void ps_set_active_res(uint32_t w,uint32_t h){if(w>=320&&h>=200)g_rel_ar.store((double(w)/double(h))*0.5625,std::memory_order_relaxed);}
static uint32_t g_ch_m94=0,g_ch_m109=0,g_ch_m65=0,g_ch_m69=0,g_ch_m104=0;
extern "C" void dxvk_ps_take_cache_hits(uint32_t* h94,uint32_t* h109,uint32_t* h65,uint32_t* h69,uint32_t* h104){
    if(h94)*h94=g_ch_m94; if(h109)*h109=g_ch_m109; if(h65)*h65=g_ch_m65; if(h69)*h69=g_ch_m69; if(h104)*h104=g_ch_m104;
    g_ch_m94=g_ch_m109=g_ch_m65=g_ch_m69=g_ch_m104=0;
}
// D3D9 redundant-state cache (no StateBlocks used by ProStreet; invalidated on Reset & object retire).
static float g_vsConstF[256 * 4];
static uint8_t g_vsConstValid[256];
static float g_psConstF[256 * 4];
static uint8_t g_psConstValid[256];
static FxConstStamp g_vsConstStamp[256];
static FxConstStamp g_psConstStamp[256];
static uint32_t g_boundTex[16];
static uint8_t g_boundTexValid[16];
static uint32_t g_sampState[16][32];
static uint8_t g_sampValid[16][32];
static uint32_t g_renderState[256];
static uint8_t g_rsValid[256];
static uint32_t g_boundIB=0; static uint8_t g_boundIBValid=0; static IDirect3DIndexBuffer9* g_boundIBNat=nullptr;
static uint32_t g_boundVS=0; static uint8_t g_boundVSValid=0; static IDirect3DVertexShader9* g_boundVSNat=nullptr;
static uint32_t g_boundPS=0; static uint8_t g_boundPSValid=0; static IDirect3DPixelShader9* g_boundPSNat=nullptr;
static uint32_t g_boundDecl=0; static uint8_t g_boundDeclValid=0; static IDirect3DVertexDeclaration9* g_boundDeclNat=nullptr;
static uint32_t g_streamVB[8]; static uint32_t g_streamOff[8]; static uint32_t g_streamStride[8]; static uint8_t g_streamValid[8];
static IDirect3DVertexBuffer9* g_streamVBNat[8]={};
static uint64_t* g_streamDrawnMask[8]={};
static uint32_t g_streamBufSize[8]={};
static uint8_t g_streamDynMask=0;
static inline uint64_t vbChunkMask(uint32_t bufSize,uint64_t lo,uint64_t hi){
    if(!bufSize||hi<=lo||lo>=bufSize)return 0ull;
    if(hi>bufSize)hi=bufSize;
    uint32_t shift=(bufSize<=65536u)?10u:(bufSize<=262144u)?12u:(bufSize<=1048576u)?14u:15u;
    uint32_t c0=uint32_t(lo>>shift),c1=uint32_t((hi-1ull)>>shift);
    if(c0>=64u)return 0ull;
    if(c1>=63u)return (~0ull)<<c0;
    uint32_t n=c1-c0+1u;
    return n>=64u?~0ull:(((1ull<<n)-1ull)<<c0);
}
static inline void markDrawIndexedStreams(INT baseV,UINT minV,UINT numV){
    uint8_t dm=g_streamDynMask;
    while(dm){
        int s=__builtin_ctz(uint32_t(dm));
        dm&=uint8_t(dm-1);
        uint64_t* mp=g_streamDrawnMask[s];
        if(!mp)continue;
        uint32_t bs=g_streamBufSize[s],st=g_streamStride[s];
        if(s==0&&baseV>=0&&numV>0&&st>0&&bs>0){
            uint64_t lo=uint64_t(g_streamOff[s])+uint64_t(uint32_t(baseV)+minV)*st;
            uint64_t hi=lo+uint64_t(numV)*st;
            *mp|=vbChunkMask(bs,lo,hi);
        }else{
            *mp=~0ull;
        }
    }
}
static inline void markDrawStreams(UINT startV,UINT primCnt){
    uint8_t dm=g_streamDynMask;
    while(dm){
        int s=__builtin_ctz(uint32_t(dm));
        dm&=uint8_t(dm-1);
        uint64_t* mp=g_streamDrawnMask[s];
        if(!mp)continue;
        uint32_t bs=g_streamBufSize[s],st=g_streamStride[s];
        if(s==0&&primCnt>0&&st>0&&bs>0){
            uint64_t lo=uint64_t(g_streamOff[s])+uint64_t(startV)*st;
            uint64_t hi=lo+uint64_t(primCnt)*3ull*st;
            *mp|=vbChunkMask(bs,lo,hi);
        }else{
            *mp=~0ull;
        }
    }
}
static uint64_t g_vsDirtyMask[4]={0,0,0,0};
static uint64_t g_psDirtyMask[4]={0,0,0,0};
static uint64_t g_rsDirtyMask[4]={0,0,0,0};
static uint32_t g_sampDirty[16]={0};
static uint16_t g_sampDirtyMask=0;
static uint32_t g_sampGen[16]={0};
static uint32_t g_flushedIB=0; static uint8_t g_flushedIBValid=0;
static uint32_t g_flushedVS=0; static uint8_t g_flushedVSValid=0;
static uint32_t g_flushedPS=0; static uint8_t g_flushedPSValid=0;
static uint32_t g_flushedDecl=0; static uint8_t g_flushedDeclValid=0;
static uint32_t g_flushedStreamVB[8]={0},g_flushedStreamOff[8]={0},g_flushedStreamStride[8]={0};
static uint8_t g_flushedStreamValid[8]={0};
static uint8_t g_ibDirty=0,g_vsDirty=0,g_psDirty=0,g_declDirty=0,g_streamDirtyMask=0;
static inline void flushRenderStates(IDirect3DDevice9* dev){
    for(int w=0;w<4;++w){
        uint64_t m=g_rsDirtyMask[w];
        if(!m)continue;
        g_rsDirtyMask[w]=0;
        while(m){
            int b=__builtin_ctzll(m);
            m&=m-1;
            UINT st=UINT(w*64+b);
            dev->SetRenderState(static_cast<D3DRENDERSTATETYPE>(st),g_renderState[st]);
        }
    }
}
static inline HRESULT setTextureEager(IDirect3DDevice9* dev,uint32_t st,uint32_t tex){
    if(__builtin_expect(st>=16u,0)){
        IDirect3DBaseTexture9* ntex=tex?nativeObject<IDirect3DBaseTexture9>(tex):nullptr;
        return dev->SetTexture(static_cast<DWORD>(st),ntex);
    }
    if(__builtin_expect(tex&&tex==g_cubeRT&&g_cubeStatic&&ps_cube_swap_enabled(),0))tex=g_cubeStatic;
    if(!ps_no_fx_cache()&&g_boundTexValid[st]&&g_boundTex[st]==tex){++g_ch_m65;return D3D_OK;}
    IDirect3DBaseTexture9* ntex=nullptr;
    if(tex){
        Object* obj=findObjectCached(tex);
        if(__builtin_expect(obj&&obj->native&&kindMatches<IDirect3DBaseTexture9>(obj->kind),1)){
            ntex=static_cast<IDirect3DBaseTexture9*>(obj->native);
        }else{
            static int stWarn=0;
            if(stWarn++<32)NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","SetTexture stale/non-tex st=%u addr=%08x kind=%u",st,tex,obj?uint32_t(obj->kind):0u);
            ntex=nullptr;tex=0;g_boundTexValid[st]=0;
        }
    }
    if(ps_fx_sr_active())ps_fx_sr_note_tex(st,g_boundTex[st],g_boundTexValid[st]);
    HRESULT hr=dev->SetTexture(static_cast<DWORD>(st),ntex);
    if(SUCCEEDED(hr)){g_boundTex[st]=tex;g_boundTexValid[st]=(!tex||ntex)?1:0;}
    return hr;
}
static inline void flushDirtyObjects(IDirect3DDevice9* dev){
    const bool noCache=ps_no_fx_cache()!=0;
    if(g_declDirty){g_declDirty=0;if(noCache||!g_flushedDeclValid||g_flushedDecl!=g_boundDecl){if(g_boundDecl&&!g_boundDeclNat){Object* o=findObjectCached(g_boundDecl);g_boundDeclNat=(o&&o->kind==Kind::Declaration)?static_cast<IDirect3DVertexDeclaration9*>(o->native):nativeObject<IDirect3DVertexDeclaration9>(g_boundDecl);}dev->SetVertexDeclaration(g_boundDecl?g_boundDeclNat:nullptr);g_flushedDecl=g_boundDecl;g_flushedDeclValid=1;}}
    if(g_vsDirty){g_vsDirty=0;if(noCache||!g_flushedVSValid||g_flushedVS!=g_boundVS){if(g_boundVS&&!g_boundVSNat){Object* o=findObjectCached(g_boundVS);g_boundVSNat=(o&&o->kind==Kind::VertexShader)?static_cast<IDirect3DVertexShader9*>(o->native):nativeObject<IDirect3DVertexShader9>(g_boundVS);}dev->SetVertexShader(g_boundVS?g_boundVSNat:nullptr);g_flushedVS=g_boundVS;g_flushedVSValid=1;}}
    if(g_psDirty){g_psDirty=0;if(noCache||!g_flushedPSValid||g_flushedPS!=g_boundPS){if(g_boundPS&&!g_boundPSNat){Object* o=findObjectCached(g_boundPS);g_boundPSNat=(o&&o->kind==Kind::PixelShader)?static_cast<IDirect3DPixelShader9*>(o->native):nativeObject<IDirect3DPixelShader9>(g_boundPS);}dev->SetPixelShader(g_boundPS?g_boundPSNat:nullptr);g_flushedPS=g_boundPS;g_flushedPSValid=1;}}
    if(g_ibDirty){g_ibDirty=0;if(noCache||!g_flushedIBValid||g_flushedIB!=g_boundIB){if(g_boundIB&&!g_boundIBNat){Object* o=findObjectCached(g_boundIB);g_boundIBNat=(o&&o->kind==Kind::IndexBuffer)?static_cast<IDirect3DIndexBuffer9*>(o->native):nativeObject<IDirect3DIndexBuffer9>(g_boundIB);}dev->SetIndices(g_boundIB?g_boundIBNat:nullptr);g_flushedIB=g_boundIB;g_flushedIBValid=1;}}
    uint8_t sm=g_streamDirtyMask;
    if(sm){
        g_streamDirtyMask=0;
        while(sm){
            int s=__builtin_ctz(uint32_t(sm));
            sm&=uint8_t(sm-1);
            if(!noCache&&g_flushedStreamValid[s]&&g_flushedStreamVB[s]==g_streamVB[s]&&g_flushedStreamOff[s]==g_streamOff[s]&&g_flushedStreamStride[s]==g_streamStride[s])continue;
            if(!g_streamVB[s]){g_streamDrawnMask[s]=nullptr;g_streamBufSize[s]=0;g_streamDynMask&=uint8_t(~(1u<<s));}
            else if(!g_streamVBNat[s]){
                Object* vo=findObjectCached(g_streamVB[s]);
                g_streamVBNat[s]=vo?static_cast<IDirect3DVertexBuffer9*>(vo->native):nativeObject<IDirect3DVertexBuffer9>(g_streamVB[s]);
                if(vo&&vo->isDynVB){g_streamDrawnMask[s]=&vo->drawnMask;g_streamBufSize[s]=vo->bufSize;g_streamDynMask|=uint8_t(1u<<s);}
                else{g_streamDrawnMask[s]=nullptr;g_streamBufSize[s]=0;g_streamDynMask&=uint8_t(~(1u<<s));}
            }
            dev->SetStreamSource(UINT(s),g_streamVB[s]?g_streamVBNat[s]:nullptr,g_streamOff[s],g_streamStride[s]);
            g_flushedStreamVB[s]=g_streamVB[s];g_flushedStreamOff[s]=g_streamOff[s];g_flushedStreamStride[s]=g_streamStride[s];g_flushedStreamValid[s]=1;
        }
    }
}
static inline void flushVSConstants(IDirect3DDevice9* dev){
    for(int w=0;w<4;++w){
        uint64_t m=g_vsDirtyMask[w];
        if(!m)continue;
        g_vsDirtyMask[w]=0;
        while(m){
            int s=__builtin_ctzll(m),b=s;
            while(b<64&&((m>>b)&1ull))++b;
            uint64_t clr=(b-s==64)?~0ull:(((1ull<<(b-s))-1ull)<<s);
            m&=~clr;
            UINT reg=UINT(w*64+s),cnt=UINT(b-s);
            dev->SetVertexShaderConstantF(reg,&g_vsConstF[reg*4],cnt);
        }
    }
}
static inline void flushPSConstants(IDirect3DDevice9* dev){
    for(int w=0;w<4;++w){
        uint64_t m=g_psDirtyMask[w];
        if(!m)continue;
        g_psDirtyMask[w]=0;
        while(m){
            int s=__builtin_ctzll(m),b=s;
            while(b<64&&((m>>b)&1ull))++b;
            uint64_t clr=(b-s==64)?~0ull:(((1ull<<(b-s))-1ull)<<s);
            m&=~clr;
            UINT reg=UINT(w*64+s),cnt=UINT(b-s);
            dev->SetPixelShaderConstantF(reg,&g_psConstF[reg*4],cnt);
        }
    }
}
static inline void flushSamplers(IDirect3DDevice9* dev){
    uint16_t sm=g_sampDirtyMask;
    if(!sm)return;
    g_sampDirtyMask=0;
    while(sm){
        int s=__builtin_ctz(uint32_t(sm));
        sm&=uint16_t(sm-1);
        uint32_t bm=g_sampDirty[s];
        g_sampDirty[s]=0;
        while(bm){
            int tp=__builtin_ctz(bm);
            bm&=bm-1;
            dev->SetSamplerState(UINT(s),static_cast<D3DSAMPLERSTATETYPE>(tp),g_sampState[s][tp]);
        }
    }
}
static inline void flushDirtyState(IDirect3DDevice9* dev){
    flushRenderStates(dev);
    flushVSConstants(dev);
    flushPSConstants(dev);
    flushSamplers(dev);
    flushDirtyObjects(dev);
}
static inline bool setVSConstLazy(UINT sr,const float* src,UINT cnt){
    const bool noCache=ps_no_fx_cache()!=0;
    const bool srOn=ps_fx_sr_active()!=0;
    bool any=false;
    for(UINT k=0;k<cnt;++k){
        UINT r=sr+k;
        float* dst=&g_vsConstF[r*4];
        const float* s=&src[k*4];
        if(noCache||!g_vsConstValid[r]||std::memcmp(dst,s,16u)!=0){
            if(srOn)ps_fx_sr_note_vsc_one(r,dst,g_vsConstValid[r],g_vsConstStamp[r].tag,g_vsConstStamp[r].ver);
            std::memcpy(dst,s,16u);
            g_vsConstValid[r]=1;
            g_vsDirtyMask[r>>6]|=(1ull<<(r&63u));
            any=true;
        }
        g_vsConstStamp[r].tag=0;
    }
    if(!any)++g_ch_m94;
    return any;
}
static inline bool setPSConstLazy(UINT sr,const float* src,UINT cnt){
    const bool noCache=ps_no_fx_cache()!=0;
    const bool srOn=ps_fx_sr_active()!=0;
    bool any=false;
    for(UINT k=0;k<cnt;++k){
        UINT r=sr+k;
        float* dst=&g_psConstF[r*4];
        const float* s=&src[k*4];
        if(noCache||!g_psConstValid[r]||std::memcmp(dst,s,16u)!=0){
            if(srOn)ps_fx_sr_note_psc_one(r,dst,g_psConstValid[r],g_psConstStamp[r].tag,g_psConstStamp[r].ver);
            std::memcpy(dst,s,16u);
            g_psConstValid[r]=1;
            g_psDirtyMask[r>>6]|=(1ull<<(r&63u));
            any=true;
        }
        g_psConstStamp[r].tag=0;
    }
    if(!any)++g_ch_m109;
    return any;
}
extern "C" int ps_fx_const_stamp_hit(int is_ps,uint32_t sr,uint32_t cnt,uint64_t tag,uint32_t ver){
    if(!hotDeviceNative||!tag||!cnt||sr+cnt>256u)return 0;
    const FxConstStamp* st=is_ps?g_psConstStamp:g_vsConstStamp;
    for(uint32_t k=0;k<cnt;++k){
        if(st[sr+k].tag!=tag||st[sr+k].ver!=ver)return 0;
    }
    if(is_ps)++g_ch_m109; else ++g_ch_m94;
    return 1;
}
extern "C" void ps_fx_const_stamp_set(int is_ps,uint32_t sr,uint32_t cnt,uint64_t tag,uint32_t ver){
    if(!tag||!cnt||sr+cnt>256u)return;
    FxConstStamp* st=is_ps?g_psConstStamp:g_vsConstStamp;
    for(uint32_t k=0;k<cnt;++k){st[sr+k].tag=tag;st[sr+k].ver=ver;}
}
extern "C" const FxFastStateView *ps_fx_get_fast_state_view(void){
    static FxFastStateView view = {
        reinterpret_cast<void**>(&hotDeviceNative),
        g_vsConstStamp,
        g_psConstStamp,
        g_vsConstF,
        g_vsConstValid,
        g_vsDirtyMask,
        g_psConstF,
        g_psConstValid,
        g_psDirtyMask,
        g_boundTex,
        g_boundTexValid,
        &g_fx_vs_epoch,
        &g_fx_ps_epoch,
        &g_ext_samp_dirty_mask,
        g_sampState,
        g_sampValid,
        g_sampDirty,
        &g_sampDirtyMask,
        g_sampGen,
        g_renderState,
        g_rsValid,
        g_rsDirtyMask,
        &g_boundVS,
        &g_boundVSValid,
        &g_vsDirty,
        reinterpret_cast<void**>(&g_boundVSNat),
        &g_boundPS,
        &g_boundPSValid,
        &g_psDirty,
        reinterpret_cast<void**>(&g_boundPSNat),
        &g_ch_m94,
        &g_ch_m109,
        &g_ch_m65,
        &g_ch_m69,
    };
    return &view;
}
extern "C" void ps_d3d9_get_rs_raw(uint32_t rs,uint32_t* out_val,uint8_t* out_ok){
    if(out_ok)*out_ok=0;
    if(!hotDeviceNative||rs>=256u||!out_val)return;
    DWORD v=0;
    if(SUCCEEDED(static_cast<IDirect3DDevice9*>(hotDeviceNative)->GetRenderState(static_cast<D3DRENDERSTATETYPE>(rs),&v))){
        *out_val=uint32_t(v); if(out_ok)*out_ok=1;
    }
}
extern "C" void ps_d3d9_get_samp_raw(uint32_t st,uint32_t tp,uint32_t* out_val,uint8_t* out_ok){
    if(out_ok)*out_ok=0;
    if(!hotDeviceNative||st>=16u||tp>=32u||!out_val)return;
    DWORD v=0;
    if(SUCCEEDED(static_cast<IDirect3DDevice9*>(hotDeviceNative)->GetSamplerState(static_cast<DWORD>(st),static_cast<D3DSAMPLERSTATETYPE>(tp),&v))){
        *out_val=uint32_t(v); if(out_ok)*out_ok=1;
    }
}
extern "C" void ps_d3d9_get_vsc_raw(uint32_t reg,float out_v[4],uint8_t* out_ok){
    if(out_ok)*out_ok=0;
    if(!hotDeviceNative||reg>=256u||!out_v)return;
    if(SUCCEEDED(static_cast<IDirect3DDevice9*>(hotDeviceNative)->GetVertexShaderConstantF(reg,out_v,1u))){
        if(out_ok)*out_ok=1;
    }
}
extern "C" void ps_d3d9_get_psc_raw(uint32_t reg,float out_v[4],uint8_t* out_ok){
    if(out_ok)*out_ok=0;
    if(!hotDeviceNative||reg>=256u||!out_v)return;
    if(SUCCEEDED(static_cast<IDirect3DDevice9*>(hotDeviceNative)->GetPixelShaderConstantF(reg,out_v,1u))){
        if(out_ok)*out_ok=1;
    }
}
extern "C" void ps_d3d9_restore_tex(uint32_t st,uint32_t tex,uint8_t was_valid){
    if(!hotDeviceNative||st>=16u)return;
    g_ext_samp_dirty_mask|=uint16_t(1u<<st);
    if(!was_valid){g_boundTexValid[st]=0;return;}
    if(!tex){setTextureEager(static_cast<IDirect3DDevice9*>(hotDeviceNative),st,0u);return;}
    Object* obj=findObjectCached(tex);
    if(obj&&obj->native&&kindMatches<IDirect3DBaseTexture9>(obj->kind)){
        setTextureEager(static_cast<IDirect3DDevice9*>(hotDeviceNative),st,tex);
    }else{
        g_boundTexValid[st]=0;
    }
}
extern "C" void ps_d3d9_restore_vs(uint32_t vs,uint8_t was_valid){
    if(!hotDeviceNative)return;
    ++g_fx_vs_epoch;
    if(!was_valid){g_boundVSValid=0;g_boundVSNat=nullptr;g_vsDirty=0;g_flushedVSValid=0;return;}
    if(vs==0u){g_boundVS=0u;g_boundVSNat=nullptr;g_boundVSValid=1;g_vsDirty=1;return;}
    Object* obj=findObjectCached(vs);
    if(obj&&obj->native&&obj->kind==Kind::VertexShader){
        g_boundVS=vs;g_boundVSNat=static_cast<IDirect3DVertexShader9*>(obj->native);g_boundVSValid=1;g_vsDirty=1;
    }else{
        g_boundVSValid=0;g_boundVSNat=nullptr;g_vsDirty=0;g_flushedVSValid=0;
    }
}
extern "C" void ps_d3d9_restore_ps(uint32_t ps,uint8_t was_valid){
    if(!hotDeviceNative)return;
    ++g_fx_ps_epoch;
    if(!was_valid){g_boundPSValid=0;g_boundPSNat=nullptr;g_psDirty=0;g_flushedPSValid=0;return;}
    if(ps==0u){g_boundPS=0u;g_boundPSNat=nullptr;g_boundPSValid=1;g_psDirty=1;return;}
    Object* obj=findObjectCached(ps);
    if(obj&&obj->native&&obj->kind==Kind::PixelShader){
        g_boundPS=ps;g_boundPSNat=static_cast<IDirect3DPixelShader9*>(obj->native);g_boundPSValid=1;g_psDirty=1;
    }else{
        g_boundPSValid=0;g_boundPSNat=nullptr;g_psDirty=0;g_flushedPSValid=0;
    }
}
extern "C" int ps_fx_try_fast_sm(uint32_t method,uint32_t a0,uint32_t a1,uint32_t a2,const float* const_src){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_try_fast_sm(method,a0,a1,a2,const_src);
    if(!hotDeviceNative)return 0;
    const bool noCache=ps_no_fx_cache()!=0;
    switch(method){
    case 94:
        if(!a2||a0+a2>256u||!const_src)return 0;
        if(setVSConstLazy(a0,const_src,a2)||noCache)++g_fx_vs_epoch;return 1;
    case 109:
        if(!a2||a0+a2>256u||!const_src)return 0;
        if(setPSConstLazy(a0,const_src,a2)||noCache)++g_fx_ps_epoch;return 1;
    case 65:{
        if(a0>=16u)return 0;
        if(FAILED(setTextureEager(static_cast<IDirect3DDevice9*>(hotDeviceNative),a0,a1)))return 0;
        g_ext_samp_dirty_mask|=uint16_t(1u<<a0);
        return 1;
    }
    case 69:
        if(a0<16u&&a1<32u){
            if(!noCache&&g_sampValid[a0][a1]&&g_sampState[a0][a1]==a2){++g_ch_m69;return 1;}
            if(ps_fx_sr_active())ps_fx_sr_note_samp(a0,a1,g_sampState[a0][a1],g_sampValid[a0][a1]);
            g_sampState[a0][a1]=a2;g_sampValid[a0][a1]=1;
            g_sampDirty[a0]|=(1u<<a1);g_sampDirtyMask|=uint16_t(1u<<a0);++g_sampGen[a0];
            g_ext_samp_dirty_mask|=uint16_t(1u<<a0);
            return 1;
        }
        return 0;
    case 57:
        if(a0<256u){
            if(!noCache&&g_rsValid[a0]&&g_renderState[a0]==a1)return 1;
            if(ps_fx_sr_active())ps_fx_sr_note_rs(a0,g_renderState[a0],g_rsValid[a0]);
            g_renderState[a0]=a1;g_rsValid[a0]=1;
            g_rsDirtyMask[a0>>6]|=(1ull<<(a0&63u));
            return 1;
        }
        return 0;
    case 92:
        if(!noCache&&g_boundVSValid&&g_boundVS==a0)return 1;
        if(ps_fx_sr_active())ps_fx_sr_note_vs(g_boundVS,g_boundVSValid);
        g_boundVS=a0;g_boundVSNat=nullptr;g_boundVSValid=1;g_vsDirty=1;++g_fx_vs_epoch;return 1;
    case 107:
        if(!noCache&&g_boundPSValid&&g_boundPS==a0)return 1;
        if(ps_fx_sr_active())ps_fx_sr_note_ps(g_boundPS,g_boundPSValid);
        g_boundPS=a0;g_boundPSNat=nullptr;g_boundPSValid=1;g_psDirty=1;++g_fx_ps_epoch;return 1;
    default:return 0;
    }
}
extern "C" int ps_fx_set_stream_source(uint32_t s,uint32_t vb,uint32_t off,uint32_t str){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_set_stream_source(s,vb,off,str);
    if(!hotDeviceNative||s>=8u)return 0;
    if(!ps_no_fx_cache()&&g_streamValid[s]&&g_streamVB[s]==vb&&g_streamOff[s]==off&&g_streamStride[s]==str)return 1;
    if(g_streamVB[s]!=vb){g_streamVBNat[s]=nullptr;g_streamDrawnMask[s]=nullptr;g_streamBufSize[s]=0;g_streamDynMask&=uint8_t(~(1u<<s));}
    g_streamVB[s]=vb;g_streamOff[s]=off;g_streamStride[s]=str;g_streamValid[s]=1;g_streamDirtyMask|=uint8_t(1u<<s);
    return 1;
}
extern "C" int ps_fx_set_indices(uint32_t ib){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_set_indices(ib);
    if(!hotDeviceNative)return 0;
    if(!ps_no_fx_cache()&&g_boundIBValid&&g_boundIB==ib){++g_ch_m104;return 1;}
    g_boundIB=ib;g_boundIBNat=nullptr;g_boundIBValid=1;g_ibDirty=1;
    return 1;
}
extern "C" int ps_fx_set_vertex_decl(uint32_t d){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_set_vertex_decl(d);
    if(!hotDeviceNative)return 0;
    if(!ps_no_fx_cache()&&g_boundDeclValid&&g_boundDecl==d)return 1;
    g_boundDecl=d;g_boundDeclNat=nullptr;g_boundDeclValid=1;g_declDirty=1;
    return 1;
}
extern "C" int ps_fx_set_rs(uint32_t st,uint32_t val){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_set_rs(st,val);
    if(!hotDeviceNative||st>=256u)return 0;
    if(!ps_no_fx_cache()&&g_rsValid[st]&&g_renderState[st]==val)return 1;
    if(ps_fx_sr_active())ps_fx_sr_note_rs(st,g_renderState[st],g_rsValid[st]);
    g_renderState[st]=val;g_rsValid[st]=1;
    g_rsDirtyMask[st>>6]|=(1ull<<(st&63u));
    return 1;
}
extern "C" int ps_d3d9_tex_addref(uint32_t addr){
    if(!addr)return 0;
    Object* obj=findObjectCached(addr);
    if(!obj||!obj->isAssetTex)return 0;
    ++obj->fxPins;
    return 1;
}
extern "C" void ps_d3d9_tex_release(uint32_t addr){
    if(!addr)return;
    Object* obj=findObjectCached(addr);
    if(!obj||!obj->fxPins)return;
    if(--obj->fxPins)return;
    if(obj->references){
        if(obj->nativeHeldByFx)obj->nativeHeldByFx=0;
        return;
    }
    if(obj->nativeHeldByFx){obj->nativeHeldByFx=0;obj->native->Release();}
    if(obj->children)return;
    uint32_t parent=obj->parent;
    retireGuestObject(addr);
    if(parent){auto owner=objects.find(parent);if(owner!=objects.end()&&!--owner->second.children&&!owner->second.references&&!owner->second.fxPins)retireGuestObject(parent);}
}
extern "C" void ps_d3d9_fill_volume_tex_1x1(uint32_t addr,uint32_t argb){
    Object* o=findObjectCached(addr);
    if(!o||o->kind!=Kind::VolumeTexture)return;
    auto* vt=static_cast<IDirect3DVolumeTexture9*>(o->native);
    D3DLOCKED_BOX lb{};
    if(SUCCEEDED(vt->LockBox(0,&lb,nullptr,0))&&lb.pBits){
        std::memcpy(lb.pBits,&argb,4);
        vt->UnlockBox(0);
    }
}
extern "C" int ps_d3d9_tex_addref_obj(uint32_t addr,void** out_obj){
    if(out_obj)*out_obj=nullptr;
    if(!addr)return 0;
    Object* obj=findObjectCached(addr);
    if(!obj||!obj->isAssetTex)return 0;
    ++obj->fxPins;
    if(out_obj)*out_obj=obj;
    return 1;
}
extern "C" void ps_d3d9_tex_release_obj(uint32_t addr,void* obj_p){
    if(!addr)return;
    Object* obj=obj_p?static_cast<Object*>(obj_p):findObjectCached(addr);
    if(!obj||!obj->fxPins)return;
    if(--obj->fxPins)return;
    if(obj->references){
        if(obj->nativeHeldByFx)obj->nativeHeldByFx=0;
        return;
    }
    if(obj->nativeHeldByFx){obj->nativeHeldByFx=0;obj->native->Release();}
    if(obj->children)return;
    uint32_t parent=obj->parent;
    retireGuestObject(addr);
    if(parent){auto owner=objects.find(parent);if(owner!=objects.end()&&!--owner->second.children&&!owner->second.references&&!owner->second.fxPins)retireGuestObject(parent);}
}
extern "C" int ps_d3d9_set_tex_obj(uint32_t st,uint32_t tex,void* obj_p){
    if(!hotDeviceNative||st>=16u)return 0;
    if(__builtin_expect(tex&&tex==g_cubeRT&&g_cubeStatic&&ps_cube_swap_enabled(),0))tex=g_cubeStatic;
    if(!ps_no_fx_cache()&&g_boundTexValid[st]&&g_boundTex[st]==tex){++g_ch_m65;return 1;}
    if(obj_p&&tex){
        Object* obj=static_cast<Object*>(obj_p);
        if(__builtin_expect(obj->native&&kindMatches<IDirect3DBaseTexture9>(obj->kind),1)){
            if(ps_fx_sr_active())ps_fx_sr_note_tex(st,g_boundTex[st],g_boundTexValid[st]);
            HRESULT hr=static_cast<IDirect3DDevice9*>(hotDeviceNative)->SetTexture(static_cast<DWORD>(st),static_cast<IDirect3DBaseTexture9*>(obj->native));
            if(SUCCEEDED(hr)){g_boundTex[st]=tex;g_boundTexValid[st]=1;return 1;}
            return 0;
        }
    }
    return SUCCEEDED(setTextureEager(static_cast<IDirect3DDevice9*>(hotDeviceNative),st,tex))?1:0;
}
extern "C" int ps_dxvk_is_fast_owner(void);
extern "C" void ps_dxvk_note_nat_m82(void);
extern "C" void ps_dxvk_note_nat_m81(void);
extern "C" int ps_d3d9_draw_prim(uint32_t prim,uint32_t startV,uint32_t primCnt){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_draw_prim(prim,startV,primCnt);
    if(__builtin_expect(!hotDeviceNative||!ps_dxvk_is_fast_owner(),0))return 0;
    auto* dev=static_cast<IDirect3DDevice9*>(hotDeviceNative);
    if(__builtin_expect(g_activeRTFace>=0,0))++g_cubeRTDraws[g_activeRTFace];
    flushDirtyState(dev);
    if(__builtin_expect(g_streamDynMask!=0,0))markDrawStreams(startV,primCnt);
    dev->DrawPrimitive(static_cast<D3DPRIMITIVETYPE>(prim),startV,primCnt);
    ps_dxvk_note_nat_m81();
    return 1;
}
extern "C" int ps_d3d9_draw_indexed(uint32_t prim,int32_t baseV,uint32_t minV,uint32_t numV,uint32_t startI,uint32_t primCnt){
    if(__builtin_expect(ps_vk_router_is_active(),1))return ps_vk_router_draw_indexed(prim,baseV,minV,numV,startI,primCnt);
    if(__builtin_expect(!hotDeviceNative||!ps_dxvk_is_fast_owner(),0))return 0;
    auto* dev=static_cast<IDirect3DDevice9*>(hotDeviceNative);
    if(__builtin_expect(g_activeRTFace>=0,0))++g_cubeRTDraws[g_activeRTFace];
    flushDirtyState(dev);
    if(__builtin_expect(g_streamDynMask!=0,0))markDrawIndexedStreams(baseV,minV,numV);
    dev->DrawIndexedPrimitive(static_cast<D3DPRIMITIVETYPE>(prim),baseV,minV,numV,startI,primCnt);
    ps_dxvk_note_nat_m82();
    return 1;
}
extern "C" bool d3d9_bridge_try_fast_state(uint32_t method,const uint32_t* args,uint32_t* out_argc){
    if(!hotDeviceNative||args[0]!=hotDeviceAddress)return false;
    const bool noCache=ps_no_fx_cache()!=0;
    switch(method){
    case 94:{
        uint32_t sr=args[1],cnt=args[3];
        if(!cnt||sr+cnt>256u||!args[2])return false;
        const float* src=static_cast<const float*>(pointer(args[2]));
        if(!src)return false;
        if(setVSConstLazy(sr,src,cnt)||noCache)++g_fx_vs_epoch;
        *out_argc=4;return true;
    }
    case 109:{
        uint32_t sr=args[1],cnt=args[3];
        if(!cnt||sr+cnt>256u||!args[2])return false;
        const float* src=static_cast<const float*>(pointer(args[2]));
        if(!src)return false;
        if(setPSConstLazy(sr,src,cnt)||noCache)++g_fx_ps_epoch;
        *out_argc=4;return true;
    }
    case 65:{
        uint32_t st=args[1],tex=args[2];
        if(st<16u){
            if(FAILED(setTextureEager(static_cast<IDirect3DDevice9*>(hotDeviceNative),st,tex)))return false;
            g_ext_samp_dirty_mask|=uint16_t(1u<<st);
            *out_argc=3;return true;
        }
        return false;
    }
    case 69:{
        uint32_t sm=args[1],tp=args[2],val=args[3];
        if(sm<16u&&tp<32u){
            if(!noCache&&g_sampValid[sm][tp]&&g_sampState[sm][tp]==val){++g_ch_m69;*out_argc=4;return true;}
            if(ps_fx_sr_active())ps_fx_sr_note_samp(sm,tp,g_sampState[sm][tp],g_sampValid[sm][tp]);
            g_sampState[sm][tp]=val;g_sampValid[sm][tp]=1;
            g_sampDirty[sm]|=(1u<<tp);g_sampDirtyMask|=uint16_t(1u<<sm);++g_sampGen[sm];
            g_ext_samp_dirty_mask|=uint16_t(1u<<sm);
            *out_argc=4;return true;
        }
        return false;
    }
    case 57:{
        uint32_t st=args[1],val=args[2];
        if(st<256u){
            if(!noCache&&g_rsValid[st]&&g_renderState[st]==val){*out_argc=3;return true;}
            if(ps_fx_sr_active())ps_fx_sr_note_rs(st,g_renderState[st],g_rsValid[st]);
            g_renderState[st]=val;g_rsValid[st]=1;
            g_rsDirtyMask[st>>6]|=(1ull<<(st&63u));
            *out_argc=3;return true;
        }
        return false;
    }
    case 104:{
        uint32_t ib=args[1];
        if(!noCache&&g_boundIBValid&&g_boundIB==ib){++g_ch_m104;*out_argc=2;return true;}
        g_boundIB=ib;g_boundIBNat=nullptr;g_boundIBValid=1;g_ibDirty=1;
        *out_argc=2;return true;
    }
    case 87:{
        uint32_t d=args[1];
        if(!noCache&&g_boundDeclValid&&g_boundDecl==d){*out_argc=2;return true;}
        g_boundDecl=d;g_boundDeclNat=nullptr;g_boundDeclValid=1;g_declDirty=1;
        *out_argc=2;return true;
    }
    case 92:{
        uint32_t v=args[1];
        if(!noCache&&g_boundVSValid&&g_boundVS==v){*out_argc=2;return true;}
        if(ps_fx_sr_active())ps_fx_sr_note_vs(g_boundVS,g_boundVSValid);
        g_boundVS=v;g_boundVSNat=nullptr;g_boundVSValid=1;g_vsDirty=1;++g_fx_vs_epoch;
        *out_argc=2;return true;
    }
    case 107:{
        uint32_t p=args[1];
        if(!noCache&&g_boundPSValid&&g_boundPS==p){*out_argc=2;return true;}
        if(ps_fx_sr_active())ps_fx_sr_note_ps(g_boundPS,g_boundPSValid);
        g_boundPS=p;g_boundPSNat=nullptr;g_boundPSValid=1;g_psDirty=1;++g_fx_ps_epoch;
        *out_argc=2;return true;
    }
    case 100:{
        uint32_t s=args[1],vb=args[2],off=args[3],str=args[4];
        if(s<8u){
            if(!noCache&&g_streamValid[s]&&g_streamVB[s]==vb&&g_streamOff[s]==off&&g_streamStride[s]==str){*out_argc=5;return true;}
            if(g_streamVB[s]!=vb){g_streamVBNat[s]=nullptr;g_streamDrawnMask[s]=nullptr;g_streamBufSize[s]=0;g_streamDynMask&=uint8_t(~(1u<<s));}
            g_streamVB[s]=vb;g_streamOff[s]=off;g_streamStride[s]=str;g_streamValid[s]=1;g_streamDirtyMask|=uint8_t(1u<<s);
            *out_argc=5;return true;
        }
        return false;
    }
    default:return false;
    }
}
static void resetD3D9StateCache(){
    std::memset(g_objCache,0,sizeof g_objCache);
    g_objMru={};
    std::memset(g_vsConstValid,0,sizeof g_vsConstValid);
    std::memset(g_psConstValid,0,sizeof g_psConstValid);
    std::memset(g_vsConstStamp,0,sizeof g_vsConstStamp);
    std::memset(g_psConstStamp,0,sizeof g_psConstStamp);
    std::memset(g_vsDirtyMask,0,sizeof g_vsDirtyMask);
    std::memset(g_psDirtyMask,0,sizeof g_psDirtyMask);
    std::memset(g_rsDirtyMask,0,sizeof g_rsDirtyMask);
    std::memset(g_sampDirty,0,sizeof g_sampDirty);
    g_sampDirtyMask=0;
    ++g_fx_vs_epoch;++g_fx_ps_epoch;
    g_ext_samp_dirty_mask=0xFFFFu;
    for(int i=0;i<16;++i)++g_sampGen[i];
    g_ibDirty=g_vsDirty=g_psDirty=g_declDirty=g_streamDirtyMask=0;
    std::memset(g_boundTexValid,0,sizeof g_boundTexValid);
    std::memset(g_sampValid,0,sizeof g_sampValid);
    std::memset(g_rsValid,0,sizeof g_rsValid);
    std::memset(g_streamValid,0,sizeof g_streamValid);
    std::memset(g_flushedStreamValid,0,sizeof g_flushedStreamValid);
    std::memset(g_streamVBNat,0,sizeof g_streamVBNat);
    std::memset(g_streamDrawnMask,0,sizeof g_streamDrawnMask);
    std::memset(g_streamBufSize,0,sizeof g_streamBufSize);
    g_streamDynMask=0;
    g_boundIBValid=g_boundVSValid=g_boundPSValid=g_boundDeclValid=0;
    g_flushedIBValid=g_flushedVSValid=g_flushedPSValid=g_flushedDeclValid=0;
    g_boundIBNat=nullptr;g_boundVSNat=nullptr;g_boundPSNat=nullptr;g_boundDeclNat=nullptr;
}
static void retireFromStateCache(uint32_t address){
    bool vsHit=false,psHit=false;
    for(int i=0;i<16;++i){
        if(g_boundTexValid[i]&&g_boundTex[i]==address){g_boundTexValid[i]=0;g_ext_samp_dirty_mask|=uint16_t(1u<<i);}
    }
    for(int i=0;i<8;++i){
        if(g_streamVB[i]==address){g_streamValid[i]=0;g_streamVBNat[i]=nullptr;g_streamDrawnMask[i]=nullptr;g_streamBufSize[i]=0;g_streamDynMask&=uint8_t(~(1u<<i));g_streamDirtyMask&=uint8_t(~(1u<<i));}
        if(g_flushedStreamValid[i]&&g_flushedStreamVB[i]==address)g_flushedStreamValid[i]=0;
    }
    if(g_boundIB==address){g_boundIBValid=0;g_boundIBNat=nullptr;g_ibDirty=0;}
    if(g_flushedIBValid&&g_flushedIB==address)g_flushedIBValid=0;
    if(g_boundVS==address){g_boundVSValid=0;g_boundVSNat=nullptr;g_vsDirty=0;vsHit=true;}
    if(g_flushedVSValid&&g_flushedVS==address){g_flushedVSValid=0;vsHit=true;}
    if(g_boundPS==address){g_boundPSValid=0;g_boundPSNat=nullptr;g_psDirty=0;psHit=true;}
    if(g_flushedPSValid&&g_flushedPS==address){g_flushedPSValid=0;psHit=true;}
    if(g_boundDecl==address){g_boundDeclValid=0;g_boundDeclNat=nullptr;g_declDirty=0;}
    if(g_flushedDeclValid&&g_flushedDecl==address)g_flushedDeclValid=0;
    if(vsHit)++g_fx_vs_epoch;
    if(psHit)++g_fx_ps_epoch;
}
void retireGuestObject(uint32_t address){
    if(address==hotDeviceAddress){hotDeviceAddress=0;hotDeviceNative=nullptr;}
    cacheEraseObj(address);
    retireFromStateCache(address);
    releaseObjectLocks(address);
    auto found=objects.find(address);if(found==objects.end())return;
    uint32_t table;std::memcpy(&table,pointer(address),4);
    if(found->second.mirror)freeGuest(found->second.mirror);
    freeGuest(table);freeGuest(address);addresses.erase(found->second.native);objects.erase(found);
}
void attachTextureSurface(uint32_t texture,uint32_t surface){
    if(!surface)return;
    auto& child=objects.at(surface);
    if(!child.parent){child.parent=texture;++objects.at(texture).children;}
    else if(child.parent!=texture)throw std::runtime_error("D3D9 subresource changed parent");
}
// MW obtains depth at 0x6BD7ED into 0x982A2C, then copies it at
// 0x6BD123 into descriptor 0x93DAC4 without AddRef. Rebuild releases
// both (0x6BD646 and 0x6BD6A3+); retain that descriptor's ownership.
void retainInitialDepthDescriptor(uint32_t outputAddress,uint32_t surfaceAddress){
    if(outputAddress!=0x982A2C||!surfaceAddress)return;
    auto& surface=objects.at(surfaceAddress);surface.native->AddRef();++surface.references;
}
float floatValue(uint32_t bits){float value;std::memcpy(&value,&bits,4);return value;}
uint32_t floatBits(float value){uint32_t bits;std::memcpy(&bits,&value,4);return bits;}
CompressedView compressionView(uint32_t address){auto found=objects.find(address);return found==objects.end()?CompressedView{}:found->second.compressed;}
// DXVK lets the CPU run at most BackBufferCount+1 frames ahead of the GPU.
// Fewer back buffers (the game's request is logged) serialise a CPU-heavy frame
// with its GPU work (Present waited 7-10 ms with the GPU 67% busy). Two
// back buffers allow DXVK's default latency of 3; the game only ever reads
// back buffer 0, so the extra buffers are invisible to it.
// Launcher "Sincronía CPU/GPU": 2 (default) or 1 for the lowest input latency.
std::atomic<uint32_t> configuredBackBuffers{2};
// Launcher "Texturas comprimidas: convertir en CPU": DXT decoded to RGBA8 even when the
// driver reports BC support, for drivers whose BC sampling is broken.
std::atomic<bool> forceCpuTextures{false};
uint32_t hostBackBufferCount(uint32_t requested){
    uint32_t count=std::max(requested,configuredBackBuffers.load());
    static bool logged=false;
    if(!logged){logged=true;NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 game back buffers %u -> host %u",requested,count);}
    return count;
}
D3DPRESENT_PARAMETERS presentation(uint32_t address){
    auto p=static_cast<const uint32_t*>(pointer(address));if(!p)throw std::runtime_error("Null D3D9 presentation parameters");
    D3DPRESENT_PARAMETERS result{};result.BackBufferWidth=p[0];result.BackBufferHeight=p[1];result.BackBufferFormat=static_cast<D3DFORMAT>(p[2]);result.BackBufferCount=hostBackBufferCount(p[3]);
    result.MultiSampleType=static_cast<D3DMULTISAMPLE_TYPE>(p[4]);result.MultiSampleQuality=p[5];result.SwapEffect=static_cast<D3DSWAPEFFECT>(p[6]);result.hDeviceWindow=dxvkAndroidGetWindowHandle();
    result.Windowed=p[8];result.EnableAutoDepthStencil=p[9];result.AutoDepthStencilFormat=static_cast<D3DFORMAT>(p[10]);result.Flags=p[11];result.FullScreen_RefreshRateInHz=p[12];result.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;return result;
}
std::atomic<uint64_t> g_dxtDecodeNs{0};
std::atomic<uint32_t> g_dxtDecodeCount{0};
std::atomic<uint64_t> g_presentNs{0};
std::atomic<uint64_t> g_overlayNs{0};
#if defined(NFSPS_ONLINE_TOUCH)
struct TouchBtnState{float x0,y0,x1,y1;uint32_t color_idle,color_down;int pressed;char label[4];};
extern "C" int ps_touch_get_ui(TouchBtnState* out,int max_n);
extern "C" void ps_touch_set_bb(int w,int h);
extern "C" void dxvk_ps_take_stats(uint64_t* ns,uint32_t* calls);
extern "C" void dxvk_ps_log_top(void);
extern "C" void win32_ps_take_stats(uint64_t* ns,uint64_t* calls);
extern "C" void win32_ps_log_top(void);
#endif
#if defined(NFSPS_ONLINE_TOUCH)
#include "../ps_online/android/touch_icons.h"
static IDirect3DDevice9* g_touchDev=nullptr;
static IDirect3DTexture9* g_touchAtlas=nullptr;
static void releaseTouchOverlay(){
    if(g_touchAtlas){g_touchAtlas->Release();g_touchAtlas=nullptr;}
    g_touchDev=nullptr;
}
static bool ensureTouchOverlay(IDirect3DDevice9* device){
    if(g_touchDev!=device){releaseTouchOverlay();g_touchDev=device;}
    if(!g_touchAtlas){
        const UINT aw=TOUCH_ICON_SIZE*TOUCH_ICON_COUNT;
        const UINT ah=TOUCH_ICON_SIZE*2;
        IDirect3DTexture9* tx=nullptr;
        HRESULT hr=device->CreateTexture(aw,ah,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&tx,nullptr);
        if(FAILED(hr)||!tx){
            NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSPS","Touch atlas CreateTexture %ux%u failed hr=%08x",aw,ah,uint32_t(hr));
            return false;
        }
        D3DLOCKED_RECT lr{};
        hr=tx->LockRect(0,&lr,nullptr,0);
        if(SUCCEEDED(hr)&&lr.pBits){
            for(int st=0;st<2;++st){
                for(int y=0;y<TOUCH_ICON_SIZE;++y){
                    uint32_t* dst=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(lr.pBits)+size_t(st*TOUCH_ICON_SIZE+y)*lr.Pitch);
                    for(int i=0;i<TOUCH_ICON_COUNT;++i){
                        for(int x=0;x<TOUCH_ICON_SIZE;++x){
                            uint32_t p=g_touch_icon_argb[i][st][y*TOUCH_ICON_SIZE+x];
                            if(st==0){
                                /* Boost idle visibility cleanly so all 5 circles stay crisp in bright 3D scenes. */
                                uint32_t a=(p>>24)&0xffu;
                                if(a>0){a=std::min(255u,a*2u);p=(p&0x00ffffffu)|(a<<24);}
                            }
                            dst[i*TOUCH_ICON_SIZE+x]=p;
                        }
                    }
                }
            }
            tx->UnlockRect(0);
        }else{
            NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSPS","Touch atlas LockRect failed hr=%08x",uint32_t(hr));
            tx->Release();
            return false;
        }
        g_touchAtlas=tx;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","Touch atlas ready %ux%u (%d icons x2)",aw,ah,TOUCH_ICON_COUNT);
    }
    return true;
}
#endif
static void drawFpsOverlay(IDirect3DDevice9* device){
    using clock=std::chrono::steady_clock;
    static auto lastLog=clock::now();
    static auto lastFrame=clock::now();
    static uint32_t frames=0;
    static uint32_t shownFps=0;
    static double maxFrameMs=0.0;
    static double sumFrameMs=0.0;
    auto now=clock::now();
    double dtMs=std::chrono::duration<double,std::milli>(now-lastFrame).count();
    lastFrame=now;
    if(frames>0||dtMs<5000.0){sumFrameMs+=dtMs;if(dtMs>maxFrameMs)maxFrameMs=dtMs;}
    ++frames;
#if defined(NFSPS_ONLINE_TOUCH)
    { static long s_gfx_f=0; gfx_prefs_tick(++s_gfx_f); }
#endif
    double elapsed=std::chrono::duration<double>(now-lastLog).count();
    if(elapsed>=1.0){
        shownFps=static_cast<uint32_t>(frames/elapsed+0.5);
        double avgMs=frames?sumFrameMs/frames:0.0;
        double presMs=static_cast<double>(g_presentNs.exchange(0))/1e6;
        double ovlMs=static_cast<double>(g_overlayNs.exchange(0))/1e6;
        double dxtMs=static_cast<double>(g_dxtDecodeNs.exchange(0))/1e6;
        uint32_t dxtCnt=g_dxtDecodeCount.exchange(0);
#if defined(NFSPS_ONLINE_TOUCH)
        uint64_t dxNs=0,wNs=0,wCnt=0,aWr=0,aTk=0,aDr=0;uint32_t dxCnt=0,aRing=0;
        uint32_t rtPct=0;int f7=0,f4=0;
        dxvk_ps_take_stats(&dxNs,&dxCnt);
        win32_ps_take_stats(&wNs,&wCnt);
        dxvk_ps_take_cpu_diag(&rtPct,&f7,&f4);
        plat_audio_get_stats(&aWr,&aTk,&aDr,&aRing);
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","FPS: %.1f (frames=%u avg=%.1fms max=%.1fms present=%.1fms ovl=%.1fms dxt=%.1fms/%u dxvk=%.1fms/%u win32=%.1fms/%llu rt=%u%% f=%d/%dMHz aud=%llu/%llu/d%llu/r%u)",
                        frames/elapsed,frames,avgMs,maxFrameMs,presMs,ovlMs,dxtMs,dxtCnt,
                        dxNs/1e6,dxCnt,wNs/1e6,(unsigned long long)wCnt,rtPct,f7,f4,
                        (unsigned long long)aWr,(unsigned long long)aTk,(unsigned long long)aDr,aRing);
        dxvk_ps_log_top();
        win32_ps_log_top();
#else
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","FPS: %.1f (frames=%u avg=%.1fms max=%.1fms present=%.1fms dxt=%.1fms/%u)",
                        frames/elapsed,frames,avgMs,maxFrameMs,presMs,dxtMs,dxtCnt);
#endif
        frames=0;sumFrameMs=0.0;maxFrameMs=0.0;lastLog=now;
    }
    auto _ot0=clock::now();
    IDirect3DSurface9* bb=nullptr;
    if(FAILED(device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb))||!bb)return;
    D3DSURFACE_DESC desc{};
    if(SUCCEEDED(bb->GetDesc(&desc))&&desc.Width>=64&&desc.Height>=64){
        static const uint8_t kDigits[10][5]={
            {0b111,0b101,0b101,0b101,0b111}, // 0
            {0b010,0b110,0b010,0b010,0b111}, // 1
            {0b111,0b001,0b111,0b100,0b111}, // 2
            {0b111,0b001,0b111,0b001,0b111}, // 3
            {0b101,0b101,0b111,0b001,0b001}, // 4
            {0b111,0b100,0b111,0b001,0b111}, // 5
            {0b111,0b100,0b111,0b101,0b111}, // 6
            {0b111,0b001,0b001,0b001,0b001}, // 7
            {0b111,0b101,0b111,0b101,0b111}, // 8
            {0b111,0b101,0b111,0b001,0b111}, // 9
        };
        uint32_t v=shownFps>999?999:shownFps;
        int digits[3],nd=0;
        if(v>=100)digits[nd++]=int(v/100);
        if(v>=10)digits[nd++]=int((v/10)%10);
        digits[nd++]=int(v%10);
        int s=std::max(2,int(desc.Height)/160);
        int pad=s*2;
        int totalW=nd*4*s-s+pad*2;
        int totalH=5*s+pad*2;
        int x0=int(desc.Width)-totalW-pad;
        int y0=pad;
        // Flush lazy D3D9 state so Get*/Set* save & restore the real live state.
        flushDirtyState(device);
        struct ColorVtx{float x,y,z,rhw;D3DCOLOR col;};
        ColorVtx fverts[48*6];
        int nfq=0;
        auto pushRect=[&](int rx0,int ry0,int rx1,int ry1,D3DCOLOR col){
            if(nfq>=48)return;
            float fx0=float(rx0)-0.5f,fy0=float(ry0)-0.5f,fx1=float(rx1)-0.5f,fy1=float(ry1)-0.5f;
            ColorVtx* q=&fverts[nfq*6];
            q[0]={fx0,fy0,0.f,1.f,col}; q[1]={fx1,fy0,0.f,1.f,col}; q[2]={fx0,fy1,0.f,1.f,col};
            q[3]={fx1,fy0,0.f,1.f,col}; q[4]={fx1,fy1,0.f,1.f,col}; q[5]={fx0,fy1,0.f,1.f,col};
            ++nfq;
        };
        if(x0>=0&&y0>=0){
            pushRect(x0,y0,x0+totalW,y0+totalH,D3DCOLOR_ARGB(255,0,0,0));
            D3DCOLOR fg=v>=30?D3DCOLOR_ARGB(255,64,255,64):(v>=15?D3DCOLOR_ARGB(255,255,220,40):D3DCOLOR_ARGB(255,255,64,64));
            for(int i=0;i<nd;++i){
                int dx=x0+pad+i*4*s;
                for(int r=0;r<5;++r)for(int c=0;c<3;++c){
                    if((kDigits[digits[i]][r]>>(2-c))&1)
                        pushRect(dx+c*s,y0+pad+r*s,dx+(c+1)*s,y0+pad+(r+1)*s,fg);
                }
            }
        }
#if defined(NFSPS_ONLINE_TOUCH)
        ps_touch_set_bb(int(desc.Width),int(desc.Height));
        TouchBtnState btns[8];
        int nb=ps_touch_get_ui(btns,8);
        int bw=int(desc.Width),bh=int(desc.Height);
        bool drawTouch=(nb>0&&ensureTouchOverlay(device));
#else
        bool drawTouch=false;
#endif
        if(nfq>0||drawTouch){
            flushDirtyState(device);
            /* Restore from bridge shadow arrays (zero Get* stalls when valid; keeps caches hot!). */
            bool hasVS=g_boundVSValid!=0,hasPS=g_boundPSValid!=0,hasDecl=g_boundDeclValid!=0;
            bool hasTex0=g_boundTexValid[0]!=0,hasVB0=g_streamValid[0]!=0;
            IDirect3DVertexShader9* oldVS=hasVS?g_boundVSNat:nullptr;
            IDirect3DPixelShader9* oldPS=hasPS?g_boundPSNat:nullptr;
            IDirect3DVertexDeclaration9* oldDecl=hasDecl?g_boundDeclNat:nullptr;
            DWORD oldFVF=0;
            IDirect3DBaseTexture9* oldTex0=nullptr;
            IDirect3DVertexBuffer9* oldVB0=hasVB0?g_streamVBNat[0]:nullptr;
            UINT oldOff0=hasVB0?g_streamOff[0]:0,oldStr0=hasVB0?g_streamStride[0]:0;
            if(!hasVS)device->GetVertexShader(&oldVS);
            if(!hasPS)device->GetPixelShader(&oldPS);
            if(!hasDecl){device->GetVertexDeclaration(&oldDecl);}
            if(!oldDecl)device->GetFVF(&oldFVF);
            if(hasTex0&&g_boundTex[0]){Object* to=findObjectCached(g_boundTex[0]);oldTex0=(to&&kindMatches<IDirect3DBaseTexture9>(to->kind))?static_cast<IDirect3DBaseTexture9*>(to->native):nullptr;}
            else if(!hasTex0)device->GetTexture(0,&oldTex0);
            if(!hasVB0)device->GetStreamSource(0,&oldVB0,&oldOff0,&oldStr0);
            static const D3DRENDERSTATETYPE kRS[12]={
                D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_CULLMODE,D3DRS_LIGHTING,
                D3DRS_FOGENABLE,D3DRS_ALPHATESTENABLE,D3DRS_SCISSORTESTENABLE,D3DRS_STENCILENABLE,
                D3DRS_ALPHABLENDENABLE,D3DRS_SRCBLEND,D3DRS_DESTBLEND,D3DRS_COLORWRITEENABLE
            };
            DWORD oldRS[12]{};
            bool rsGot[12]{};
            for(int k=0;k<12;++k){
                uint32_t rs=uint32_t(kRS[k]);
                if(g_rsValid[rs]){oldRS[k]=g_renderState[rs];rsGot[k]=true;}
                else device->GetRenderState(kRS[k],&oldRS[k]);
            }
            bool needTSS=(oldVS==nullptr||oldPS==nullptr);
            DWORD oldTSS[6]{};
            if(needTSS){
                device->GetTextureStageState(0,D3DTSS_COLOROP,&oldTSS[0]);
                device->GetTextureStageState(0,D3DTSS_COLORARG1,&oldTSS[1]);
                device->GetTextureStageState(0,D3DTSS_ALPHAOP,&oldTSS[2]);
                device->GetTextureStageState(0,D3DTSS_ALPHAARG1,&oldTSS[3]);
                device->GetTextureStageState(1,D3DTSS_COLOROP,&oldTSS[4]);
                device->GetTextureStageState(1,D3DTSS_ALPHAOP,&oldTSS[5]);
            }
            static const D3DSAMPLERSTATETYPE kSP[5]={
                D3DSAMP_MINFILTER,D3DSAMP_MAGFILTER,D3DSAMP_MIPFILTER,D3DSAMP_ADDRESSU,D3DSAMP_ADDRESSV
            };
            DWORD oldSamp[5]{};
            bool spGot[5]{};
            for(int k=0;k<5;++k){
                uint32_t tp=uint32_t(kSP[k]);
                if(g_sampValid[0][tp]){oldSamp[k]=g_sampState[0][tp];spGot[k]=true;}
                else device->GetSamplerState(0,kSP[k],&oldSamp[k]);
            }

            if(SUCCEEDED(device->BeginScene())){
                device->SetVertexShader(nullptr);
                device->SetPixelShader(nullptr);
                device->SetRenderState(D3DRS_ZENABLE,FALSE);
                device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
                device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
                device->SetRenderState(D3DRS_LIGHTING,FALSE);
                device->SetRenderState(D3DRS_FOGENABLE,FALSE);
                device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
                device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
                device->SetRenderState(D3DRS_STENCILENABLE,FALSE);
                device->SetRenderState(D3DRS_COLORWRITEENABLE,0x0Fu);
                device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
                device->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
                if(nfq>0){
                    device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
                    device->SetTexture(0,nullptr);
                    device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
                    device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
                    device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
                    device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
                    device->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
                    device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(nfq*2),fverts,sizeof(ColorVtx));
                }
#if defined(NFSPS_ONLINE_TOUCH)
                if(drawTouch){
                    struct OverlayVtx{float x,y,z,rhw,u,v;};
                    device->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
                    device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
                    device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
                    device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
                    device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
                    device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
                    device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
                    device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
                    device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);
                    device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
                    device->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
                    device->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
                    device->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
                    device->SetTexture(0,g_touchAtlas);
                    OverlayVtx verts[TOUCH_ICON_COUNT*6];
                    int nq=0;
                    const float du=1.0f/float(TOUCH_ICON_COUNT);
                    for(int i=0;i<nb&&i<TOUCH_ICON_COUNT;++i){
                        const auto& b=btns[i];
                        float x0=b.x0*bw-0.5f,y0=b.y0*bh-0.5f,x1=b.x1*bw-0.5f,y1=b.y1*bh-0.5f;
                        float u0=float(i)*du,u1=u0+du;
                        float v0=b.pressed?0.5f:0.0f,v1=v0+0.5f;
                        OverlayVtx* q=&verts[nq*6];
                        q[0]={x0,y0,0.f,1.f,u0,v0}; q[1]={x1,y0,0.f,1.f,u1,v0}; q[2]={x0,y1,0.f,1.f,u0,v1};
                        q[3]={x1,y0,0.f,1.f,u1,v0}; q[4]={x1,y1,0.f,1.f,u1,v1}; q[5]={x0,y1,0.f,1.f,u0,v1};
                        ++nq;
                    }
                    if(nq>0)device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(nq*2),verts,sizeof(OverlayVtx));
                }
#endif
                device->EndScene();
            }

            device->SetTexture(0,oldTex0); if(!hasTex0&&oldTex0)oldTex0->Release();
            device->SetStreamSource(0,oldVB0,oldOff0,oldStr0); if(!hasVB0&&oldVB0)oldVB0->Release();
            for(int k=0;k<5;++k)device->SetSamplerState(0,kSP[k],oldSamp[k]);
            if(needTSS){
                device->SetTextureStageState(0,D3DTSS_COLOROP,oldTSS[0]);
                device->SetTextureStageState(0,D3DTSS_COLORARG1,oldTSS[1]);
                device->SetTextureStageState(0,D3DTSS_ALPHAOP,oldTSS[2]);
                device->SetTextureStageState(0,D3DTSS_ALPHAARG1,oldTSS[3]);
                device->SetTextureStageState(1,D3DTSS_COLOROP,oldTSS[4]);
                device->SetTextureStageState(1,D3DTSS_ALPHAOP,oldTSS[5]);
            }
            for(int k=0;k<12;++k)device->SetRenderState(kRS[k],oldRS[k]);
            if(oldDecl){device->SetVertexDeclaration(oldDecl);if(!hasDecl)oldDecl->Release();}
            else device->SetFVF(oldFVF);
            device->SetVertexShader(oldVS); if(!hasVS&&oldVS)oldVS->Release();
            device->SetPixelShader(oldPS); if(!hasPS&&oldPS)oldPS->Release();
            /* Only invalidate slots that weren't shadow-backed; valid shadow slots match live DXVK! */
            if(!hasTex0||!oldTex0){g_boundTexValid[0]=0;g_ext_samp_dirty_mask|=1u;}
            if(!hasVB0){g_streamValid[0]=0;g_streamVBNat[0]=nullptr;g_flushedStreamValid[0]=0;}
            if(!hasDecl||!oldDecl){g_boundDeclValid=0;g_boundDeclNat=nullptr;g_declDirty=0;g_flushedDeclValid=0;}
            if(!hasVS){g_boundVSValid=0;g_boundVSNat=nullptr;g_flushedVSValid=0;++g_fx_vs_epoch;}
            if(!hasPS){g_boundPSValid=0;g_boundPSNat=nullptr;g_flushedPSValid=0;++g_fx_ps_epoch;}
            for(int k=0;k<5;++k)if(!spGot[k]){g_sampValid[0][uint32_t(kSP[k])]=0;++g_sampGen[0];}
            for(int k=0;k<12;++k)if(!rsGot[k]){uint32_t rs=uint32_t(kRS[k]);if(rs<256u)g_rsValid[rs]=0;}
        }
    }
    bb->Release();
    g_overlayNs.fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-_ot0).count()));
}
#include "d3d9_locks.inc"
bool compressedFormat(D3DFORMAT format){return format>=D3DFMT_DXT1&&format<=D3DFMT_DXT5;}
D3DFORMAT nativeTextureFormat(IDirect3DDevice9* device,D3DFORMAT format,DWORD usage,D3DRESOURCETYPE type){
    if(!compressedFormat(format)||(usage&(D3DUSAGE_RENDERTARGET|D3DUSAGE_DEPTHSTENCIL)))return format;
    // DXT1 decodes to A8B8G8R8 for cubemaps (cube_rgba8=1) to eliminate 5-bit banding in env/(1-env),
    // and to A1R5G5B5 for ordinary 2D textures to save memory bandwidth.
    const bool cubeRgba8=(type==D3DRTYPE_CUBETEXTURE&&format==D3DFMT_DXT1&&ps_cube_rgba8_enabled());
    const D3DFORMAT decoded=(format==D3DFMT_DXT1&&!cubeRgba8)?D3DFMT_A1R5G5B5:D3DFMT_A8B8G8R8;
    if(forceCpuTextures.load())return decoded;
    IDirect3D9* d3d=nullptr;D3DDEVICE_CREATION_PARAMETERS parameters{};D3DDISPLAYMODE mode{};
    if(FAILED(device->GetDirect3D(&d3d)))return format;
    device->GetCreationParameters(&parameters);d3d->GetAdapterDisplayMode(parameters.AdapterOrdinal,&mode);
    HRESULT supported=d3d->CheckDeviceFormat(parameters.AdapterOrdinal,parameters.DeviceType,mode.Format,usage,type,format);d3d->Release();
    return SUCCEEDED(supported)?format:decoded;
}
void describeOriginal(uint32_t address,D3DSURFACE_DESC* desc){auto view=compressionView(address);if(view.texture&&desc)desc->Format=static_cast<D3DFORMAT>(view.texture->format);}
static inline uint32_t dds_u32(const uint8_t* p){uint32_t v;std::memcpy(&v,p,4);return v;}
static inline uint32_t dds_bytes_per_row(D3DFORMAT fmt,uint32_t w){
    if(fmt==D3DFMT_DXT1)return ((w+3u)/4u)*8u;
    if(fmt>=D3DFMT_DXT2&&fmt<=D3DFMT_DXT5)return ((w+3u)/4u)*16u;
    return rowBytes(fmt,w);
}
static D3DFORMAT dds_d3d_format(const uint8_t* dds,uint32_t len,uint32_t* outDataOff){
    if(len<128u||dds_u32(dds)!=0x20534444u||dds_u32(dds+4u)!=124u)return D3DFMT_UNKNOWN;
    const uint8_t* pf=dds+76u;
    uint32_t pfFlags=dds_u32(pf+4u),fourCC=dds_u32(pf+8u),rgbBits=dds_u32(pf+12u);
    uint32_t rMask=dds_u32(pf+16u),gMask=dds_u32(pf+20u),bMask=dds_u32(pf+24u),aMask=dds_u32(pf+28u);
    *outDataOff=128u;
    if(pfFlags&0x4u){
        if(fourCC==0x30315844u){
            if(len<148u)return D3DFMT_UNKNOWN;
            *outDataOff=148u;
            uint32_t dxgi=dds_u32(dds+128u);
            switch(dxgi){
            case 2:return D3DFMT_A32B32G32R32F; case 10:return D3DFMT_A16B16G16R16F;
            case 16:return D3DFMT_G32R32F; case 28:return D3DFMT_A8B8G8R8;
            case 34:return D3DFMT_G16R16F; case 41:return D3DFMT_R32F;
            case 54:return D3DFMT_R16F; case 61:return D3DFMT_L8;
            case 65:return D3DFMT_A8; case 71:return D3DFMT_DXT1;
            case 74:return D3DFMT_DXT3; case 77:return D3DFMT_DXT5;
            case 87:return D3DFMT_A8R8G8B8; case 88:return D3DFMT_X8R8G8B8;
            default:return D3DFMT_UNKNOWN;
            }
        }
        return static_cast<D3DFORMAT>(fourCC);
    }
    if(pfFlags&0x40u){
        if(rgbBits==32u){
            if(rMask==0x00ff0000u&&gMask==0x0000ff00u&&bMask==0x000000ffu)return aMask?D3DFMT_A8R8G8B8:D3DFMT_X8R8G8B8;
            if(rMask==0x000000ffu&&gMask==0x0000ff00u&&bMask==0x00ff0000u)return aMask?D3DFMT_A8B8G8R8:D3DFMT_X8B8G8R8;
        }else if(rgbBits==24u)return D3DFMT_R8G8B8;
        else if(rgbBits==16u){
            if(rMask==0xf800u&&gMask==0x07e0u&&bMask==0x001fu)return D3DFMT_R5G6B5;
            if(rMask==0x7c00u&&gMask==0x03e0u&&bMask==0x001fu)return aMask?D3DFMT_A1R5G5B5:D3DFMT_X1R5G5B5;
            if(rMask==0x0f00u&&gMask==0x00f0u&&bMask==0x000fu)return D3DFMT_A4R4G4B4;
        }
    }
    if((pfFlags&0x20000u)||((pfFlags&0x80000u)&&rgbBits==8u)){
        if(rgbBits==8u)return D3DFMT_L8;
        if(rgbBits==16u)return (pfFlags&0x80000u)?D3DFMT_V8U8:D3DFMT_A8L8;
        if(rgbBits==32u&&(pfFlags&0x80000u))return D3DFMT_Q8W8V8U8;
    }
    if(pfFlags&0x2u&&rgbBits==8u)return D3DFMT_A8;
    return D3DFMT_UNKNOWN;
}
}
extern "C" int ps_d3d9_upload_volume_dds(uint32_t d3d9_dev_addr,const uint8_t* dds,uint32_t len,uint32_t* out_tex){
    if(out_tex)*out_tex=0;
    if(!d3d9_dev_addr||!dds||len<128u)return 0;
    Object* devObj=findObjectCached(d3d9_dev_addr);
    if(!devObj||devObj->kind!=Kind::Device)return 0;
    auto* dev=static_cast<IDirect3DDevice9*>(devObj->native);
    uint32_t dataOff=128u;
    D3DFORMAT srcFmt=dds_d3d_format(dds,len,&dataOff);
    uint32_t h=dds_u32(dds+12u),w=dds_u32(dds+16u),depth=dds_u32(dds+24u),mips=dds_u32(dds+28u);
    if(depth==0u)depth=1u;
    if(mips==0u)mips=1u;
    if(srcFmt==D3DFMT_UNKNOWN||!w||!h||w>2048u||h>2048u||depth>512u||mips>16u){
        NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","DDSVol rejected: %ux%ux%u mips=%u srcFmt=%08x len=%u",w,h,depth,mips,uint32_t(srcFmt),len);
        return 0;
    }
    bool isDxt=blockCompressed(srcFmt);
    D3DFORMAT dstFmt=srcFmt;
    bool cpuDecode=false;
    if(isDxt){
        IDirect3D9* d3d=nullptr;D3DDEVICE_CREATION_PARAMETERS cp{};D3DDISPLAYMODE dm{};
        bool ok=false;
        if(!forceCpuTextures.load()&&SUCCEEDED(dev->GetDirect3D(&d3d))&&d3d){
            dev->GetCreationParameters(&cp);d3d->GetAdapterDisplayMode(cp.AdapterOrdinal,&dm);
            ok=SUCCEEDED(d3d->CheckDeviceFormat(cp.AdapterOrdinal,cp.DeviceType,dm.Format,0,D3DRTYPE_VOLUMETEXTURE,srcFmt));
            d3d->Release();
        }
        if(!ok){dstFmt=D3DFMT_A8B8G8R8;cpuDecode=true;}
    }
    IDirect3DVolumeTexture9* vt=nullptr;
    HRESULT hr=dev->CreateVolumeTexture(w,h,depth,mips,0,dstFmt,D3DPOOL_MANAGED,&vt,nullptr);
    if(FAILED(hr)||!vt){
        if(isDxt&&!cpuDecode){
            dstFmt=D3DFMT_A8B8G8R8;cpuDecode=true;
            hr=dev->CreateVolumeTexture(w,h,depth,mips,0,dstFmt,D3DPOOL_MANAGED,&vt,nullptr);
        }
    }
    if(FAILED(hr)||!vt){
        NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","DDSVol CreateVolumeTexture failed: %ux%ux%u mips=%u srcFmt=%08x dstFmt=%08x hr=%08x",w,h,depth,mips,uint32_t(srcFmt),uint32_t(dstFmt),uint32_t(hr));
        return 0;
    }
    uint32_t mode=(srcFmt==D3DFMT_DXT1)?1u:(srcFmt==D3DFMT_DXT2||srcFmt==D3DFMT_DXT3)?3u:5u;
    uint32_t off=dataOff;
    uint32_t actualMips=vt->GetLevelCount();
    uint32_t mw=w,mh=h,md=depth;
    for(uint32_t lv=0;lv<mips&&lv<actualMips;++lv){
        uint32_t srcRows=isDxt?(mh+3u)/4u:mh;
        uint32_t srcRowB=dds_bytes_per_row(srcFmt,mw);
        uint64_t srcSliceB=uint64_t(srcRowB)*srcRows;
        uint64_t srcMipB=srcSliceB*md;
        if(off+srcMipB>len){
            NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","DDSVol truncated at mip %u (%u+%llu>%u)",lv,off,(unsigned long long)srcMipB,len);
            break;
        }
        D3DLOCKED_BOX lb{};
        if(SUCCEEDED(vt->LockBox(lv,&lb,nullptr,0))&&lb.pBits){
            for(uint32_t z=0;z<md;++z){
                const uint8_t* sSlice=dds+off+size_t(z)*srcSliceB;
                uint8_t* dSlice=static_cast<uint8_t*>(lb.pBits)+size_t(z)*lb.SlicePitch;
                if(cpuDecode){
                    decodeDXTRect(mode,mw,mh,sSlice,size_t(srcSliceB),0,0,mw,mh,dSlice,size_t(lb.RowPitch));
                }else{
                    for(uint32_t r=0;r<srcRows;++r)
                        std::memcpy(dSlice+size_t(r)*lb.RowPitch,sSlice+size_t(r)*srcRowB,srcRowB);
                }
            }
            vt->UnlockBox(lv);
        }
        off+=uint32_t(srcMipB);
        mw=mw>1u?mw>>1:1u; mh=mh>1u?mh>>1:1u; md=md>1u?md>>1:1u;
    }
    uint32_t addr=wrap(vt,Kind::VolumeTexture);
    if(addr)objects.at(addr).isAssetTex=1;
    if(out_tex)*out_tex=addr;
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","DDSVol LOADED REAL %ux%ux%u mips=%u/%u srcFmt=%08x dstFmt=%08x cpuDec=%d bytes=%u/%u addr=%08x",
                    w,h,depth,actualMips,mips,uint32_t(srcFmt),uint32_t(dstFmt),cpuDecode?1:0,off,len,addr);
    return addr!=0;
}
namespace {
}
void setD3D9Compatibility(bool cpuTextures,unsigned backBuffers){
    forceCpuTextures=cpuTextures;configuredBackBuffers=backBuffers<1?1u:backBuffers>3?3u:backBuffers;
}
void configureD3D9Bridge(void* base,uint32_t (*allocator)(uint32_t),void (*deallocator)(uint32_t)){
    guestBase=base;allocateGuest=allocator;freeGuest=deallocator;
#ifdef __ANDROID__
    // android_main provides a writable private cache before creating DXVK.
    // Other bring-up callers can still run without a writable working directory.
    if(!std::getenv("DXVK_STATE_CACHE_PATH"))setenv("DXVK_STATE_CACHE","0",1);
    setenv("DXVK_LOG_PATH","none",1);
#endif
#ifndef __ANDROID__
    if(std::getenv("NFS_D3D9_TEST_DISPLAY")){auto window=dxvkCreateTestWindow();if(!window)throw std::runtime_error("Xlib test display unavailable");setD3D9HostWindow(window);acknowledgeD3D9Surface(true);}
#endif
}
void shutdownD3D9Bridge(){
#if defined(NFSPS_ONLINE_TOUCH)
    releaseTouchOverlay();
#endif
    hotDeviceAddress=0;hotDeviceNative=nullptr;
    std::memset(g_objCache,0,sizeof g_objCache);
    g_objMru={};
    for(auto& lock:resourceLocks)if(!lock.val.mirrored)freeGuest(lock.val.guest);resourceLocks.clear();
    for(uint32_t kind=15;kind;--kind)for(auto it=objects.begin();it!=objects.end();){
        if(static_cast<uint32_t>(it->second.kind)!=kind){++it;continue;}
        auto object=it->second;for(uint32_t n=0;n<object.references;++n)object.native->Release();if(object.nativeHeldByFx)object.native->Release();
        uint32_t table;std::memcpy(&table,pointer(it->first),4);if(object.mirror)freeGuest(object.mirror);freeGuest(table);freeGuest(it->first);addresses.erase(object.native);it=objects.erase(it);
    }
    surfaceRequested=false;surfaceAvailable=false;
#ifndef __ANDROID__
    if(std::getenv("NFS_D3D9_TEST_DISPLAY")){auto window=hostWindow.load();setD3D9HostWindow(nullptr);dxvkDestroyTestWindow(window);}
#endif
}
void setD3D9HostWindow(ANativeWindow* window){hostWindow=window;dxvkAndroidSetWindow(window);}
bool d3d9RequestsSurface(){return surfaceRequested;}
void acknowledgeD3D9Surface(bool available){surfaceAvailable=available;}
uint32_t createGuestD3D9(uint32_t sdk){
    auto native=Direct3DCreate9(sdk);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","DXVK native Direct3DCreate9 sdk=%u",sdk);
    return wrap(native,Kind::D3D9);
}
// Logs each vertex declaration type the first time the game uses it, flagging the
// ones this GPU cannot fetch (see vertex_formats.h): the evidence for stretched geometry.
void noteVertexDeclaration(const D3DVERTEXELEMENT9* elements){
    static bool seen[32]{};
    static int scaledDeclLog=0;
    bool hasScaled=false;
    for(unsigned i=0;elements&&i<64&&elements[i].Stream!=0xff;++i){
        unsigned type=elements[i].Type;
        if(type==5||type==6||type==7||type==13)hasScaled=true;
        if(type>=32||seen[type])continue;
        seen[type]=true;
        const char* name="?";for(auto& entry:kD3DVertexFormats)if(entry.type==type)name=entry.name;
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 game vertex type %s (usage %u)",name,unsigned(elements[i].Usage));
    }
    if(hasScaled&&scaledDeclLog++<12){
        char buf[384];int p=snprintf(buf,sizeof buf,"D3D9 scaled-decl:");
        for(unsigned i=0;elements&&i<32&&elements[i].Stream!=0xff&&p<int(sizeof buf)-36;++i)
            p+=snprintf(buf+p,sizeof buf-size_t(p)," s%u+@%u:t%u:u%u[%u]",unsigned(elements[i].Stream),unsigned(elements[i].Offset),unsigned(elements[i].Type),unsigned(elements[i].Usage),unsigned(elements[i].UsageIndex));
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","%s",buf);
    }
}
// nfs.exe marks which of its 4:3 modes (640x480 ... 1280x1024) the adapter lists
// and then scans upward, without a bound, for the first one present; on Android
// DXVK lists only the panel's own size. The swapchain is scaled to the surface
// anyway, so the classic modes are offered first, then the native ones.
std::vector<D3DDISPLAYMODE> adapterModes(IDirect3D9* d3d,UINT adapter,D3DFORMAT format){
    std::vector<D3DDISPLAYMODE> modes;
    if(format==D3DFMT_X8R8G8B8||format==D3DFMT_R5G6B5)
        for(auto size:{std::pair<UINT,UINT>{640,480},{800,600},{1024,768},{1280,1024},{1280,720},{1920,1080},{1280,576},{1600,720},{1920,864},{2400,1080},{2560,1080}})modes.push_back({size.first,size.second,60,format});
    UINT count=d3d->GetAdapterModeCount(adapter,format);
    for(UINT i=0;i<count;++i){D3DDISPLAYMODE mode{};
        if(FAILED(d3d->EnumAdapterModes(adapter,format,i,&mode)))continue;
        if(std::none_of(modes.begin(),modes.end(),[&](const D3DDISPLAYMODE& m){return m.Width==mode.Width&&m.Height==mode.Height&&m.RefreshRate==mode.RefreshRate;}))modes.push_back(mode);}
    return modes;
}
// Set when DXVK could not rebuild the swap chain in Reset. DXVK's TestCooperativeLevel
// always reports D3D_OK, so the game would keep drawing on the half-reset device and
// crash (null dereference, Mali reports); until a Reset succeeds the device reads as
// lost and needing a reset, which the game handles as on Windows.
bool deviceResetPending=false;
uint32_t dispatchGuestD3D9(uint32_t token,const uint32_t* args,uint32_t* argumentCount){
    uint32_t kind=(token-methodBase)/4096,method=((token-methodBase)%4096)/16;
    auto found=objects.end();IUnknown* object=nullptr;
    if(kind==2&&method>2&&args[0]==hotDeviceAddress&&hotDeviceNative)object=hotDeviceNative;
    else{
        found=objects.find(args[0]);
        if(found==objects.end()||static_cast<uint32_t>(found->second.kind)!=kind){
            NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSPS","Invalid D3D9 COM call object=%08x token=%08x kind=%u method=%u actualKind=%u",args[0],token,kind,method,
                found==objects.end()?0:static_cast<uint32_t>(found->second.kind));
            throw std::runtime_error("Invalid guest D3D9 COM object");
        }
        object=found->second.native;
        if(kind==2){hotDeviceAddress=args[0];hotDeviceNative=object;}
    }
    // Android may replace ANativeWindow after backgrounding, even at the same
    // pointer address. Override the destination with this surface generation so
    // DXVK recreates its presenter while keeping the game's device/resources.
    if((kind==2&&method==17)||(kind==13&&method==3)){
        *argumentCount=kind==2?5:6;auto window=dxvkAndroidGetWindowHandle();
        if(!window||deviceResetPending)return D3DERR_DEVICELOST;
        auto source=static_cast<const RECT*>(pointer(args[1])),destination=static_cast<const RECT*>(pointer(args[2]));
        auto dirty=static_cast<const RGNDATA*>(pointer(args[4]));
        if(kind==2){
            drawFpsOverlay(static_cast<IDirect3DDevice9*>(object));
        }else{
            IDirect3DDevice9* dev=nullptr;
            if(SUCCEEDED(static_cast<IDirect3DSwapChain9*>(object)->GetDevice(&dev))&&dev){drawFpsOverlay(dev);dev->Release();}
        }
        auto _pt0=std::chrono::steady_clock::now();
        HRESULT _ps=kind==2?static_cast<IDirect3DDevice9*>(object)->Present(source,destination,window,dirty):
            static_cast<IDirect3DSwapChain9*>(object)->Present(source,destination,window,dirty,args[5]);
        g_presentNs.fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-_pt0).count()));
        static uint32_t s_lodFrame=0,s_prevS[4]={0};
        if((s_lodFrame++%60u)==0u&&guestBase){
            const auto* gb=static_cast<const uint8_t*>(guestBase);
            uint32_t s0=0,s1=0,s2=0,s3=0;
            std::memcpy(&s0,gb+0x019eab00u,4);
            std::memcpy(&s1,gb+0x019eaeccu,4);
            std::memcpy(&s2,gb+0x019ee424u,4);
            std::memcpy(&s3,gb+0x019f1420u,4);
            if(s0!=s_prevS[0]||s1!=s_prevS[1]||s2!=s_prevS[2]||s3!=s_prevS[3]){
                s_prevS[0]=s0;s_prevS[1]=s1;s_prevS[2]=s2;s_prevS[3]=s3;
                NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","[SLOTS] 19eab00=%08x 19eaecc=%08x 19ee424=%08x 19f1420=%08x",s0,s1,s2,s3);
            }
        }
        return _ps;
    }
    // Log the first calls of each method; tokens span 0x7e000000..0x7e00ffff.
    static uint8_t methodCalls[4096];auto& calls=methodCalls[((token-methodBase)/16)&4095];
    if(calls<3&&++calls)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 COM kind=%u method=%u",kind,method);
    // Counts belong to the guest COM wrapper. DXVK texture subresources
    // delegate AddRef/Release to their parent texture, so native counts can
    // include ownership through a different guest object. Returning them made
    // the game's release-until-zero loop call an already freed surface wrapper.
    if(method==1){*argumentCount=1;if(found->second.nativeHeldByFx&&!found->second.references){found->second.nativeHeldByFx=0;return ++found->second.references;}object->AddRef();return ++found->second.references;}
    if(method==2){*argumentCount=1;
        // The game's detail rebuild releases the cube parent after every face
        // lookup, although only its first Release owns a parent reference.
        // Keep the callable wrapper until the acquired faces are released.
        if(!found->second.references){
            if(found->second.children)return 0;
            throw std::runtime_error("D3D9 COM Release without owned reference");
        }
        if(found->second.references==1&&found->second.fxPins){
            found->second.nativeHeldByFx=1;
            found->second.references=0;
            return 0;
        }
        auto nativeReferences=object->Release();uint32_t references=--found->second.references;
        // Only the last guest reference: surfaces are fetched and released
        // every frame, and a log line per call showed up as frame-time spikes.
        if(kind==5&&!references)NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","Surface Release object=%08x nativeRefs=%u",args[0],uint32_t(nativeReferences));
        if(!references){
            if(found->second.children||found->second.fxPins)return uint32_t(nativeReferences);
            auto parent=found->second.parent;retireGuestObject(args[0]);
            if(parent){auto owner=objects.find(parent);if(owner!=objects.end()&&!--owner->second.children&&!owner->second.references&&!owner->second.fxPins)retireGuestObject(parent);}
        }
        return references;}
    if(method==0){
        *argumentCount=3;IUnknown* result=nullptr;HRESULT status=object->QueryInterface(*static_cast<const GUID*>(pointer(args[1])),reinterpret_cast<void**>(&result));
        if(SUCCEEDED(status))write(args[2],wrap(result,found->second.kind));else write(args[2],0);return status;
    }
    if(kind==1){
        auto d3d=static_cast<IDirect3D9*>(object);
        switch(method){
        case 3:*argumentCount=2;return D3DERR_NOTAVAILABLE;
        case 4:*argumentCount=1;return d3d->GetAdapterCount();
        case 5:*argumentCount=4;return d3d->GetAdapterIdentifier(args[1],args[2],static_cast<D3DADAPTER_IDENTIFIER9*>(pointer(args[3])));
        case 6:*argumentCount=3;return uint32_t(adapterModes(d3d,args[1],static_cast<D3DFORMAT>(args[2])).size());
        case 7:{*argumentCount=5;auto modes=adapterModes(d3d,args[1],static_cast<D3DFORMAT>(args[2]));
            if(args[3]>=modes.size())return D3DERR_INVALIDCALL;
            std::memcpy(pointer(args[4]),&modes[args[3]],sizeof(D3DDISPLAYMODE));return D3D_OK;}
        case 8:*argumentCount=3;return d3d->GetAdapterDisplayMode(args[1],static_cast<D3DDISPLAYMODE*>(pointer(args[2])));
        case 9:*argumentCount=6;return d3d->CheckDeviceType(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),static_cast<D3DFORMAT>(args[4]),args[5]);
        case 10:{*argumentCount=7;auto format=static_cast<D3DFORMAT>(args[6]);auto type=static_cast<D3DRESOURCETYPE>(args[5]);
            HRESULT status=d3d->CheckDeviceFormat(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),args[4],type,format);
            if(FAILED(status)&&compressedFormat(format)&&!(args[4]&(D3DUSAGE_RENDERTARGET|D3DUSAGE_DEPTHSTENCIL))&&(type==D3DRTYPE_TEXTURE||type==D3DRTYPE_CUBETEXTURE||type==D3DRTYPE_SURFACE))
                status=d3d->CheckDeviceFormat(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),args[4],type,D3DFMT_A8B8G8R8);
            return status;}
        case 11:*argumentCount=7;return d3d->CheckDeviceMultiSampleType(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),args[4],static_cast<D3DMULTISAMPLE_TYPE>(args[5]),static_cast<DWORD*>(pointer(args[6])));
        case 12:*argumentCount=6;return d3d->CheckDepthStencilMatch(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),static_cast<D3DFORMAT>(args[4]),static_cast<D3DFORMAT>(args[5]));
        case 13:*argumentCount=5;return d3d->CheckDeviceFormatConversion(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DFORMAT>(args[3]),static_cast<D3DFORMAT>(args[4]));
        case 14:*argumentCount=4;return d3d->GetDeviceCaps(args[1],static_cast<D3DDEVTYPE>(args[2]),static_cast<D3DCAPS9*>(pointer(args[3])));
        case 15:*argumentCount=2;return d3d->GetAdapterMonitor(args[1])?0xf0000300:0;
        case 16:{
            *argumentCount=7;auto p=static_cast<const uint32_t*>(pointer(args[5]));if(!p||!args[6])return D3DERR_INVALIDCALL;
            if(!hostWindow.load())throw std::runtime_error("D3D9 CreateDevice requires Android surface");
            surfaceRequested=true;auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
            while(!surfaceAvailable){if(std::chrono::steady_clock::now()>deadline)throw std::runtime_error("Android surface handover timed out");std::this_thread::sleep_for(std::chrono::milliseconds(1));}
            auto window=dxvkAndroidGetWindowHandle();if(!window)return D3DERR_DEVICELOST;
            D3DPRESENT_PARAMETERS parameters{};parameters.BackBufferWidth=p[0];parameters.BackBufferHeight=p[1];parameters.BackBufferFormat=static_cast<D3DFORMAT>(p[2]);parameters.BackBufferCount=hostBackBufferCount(p[3]);
            parameters.MultiSampleType=static_cast<D3DMULTISAMPLE_TYPE>(p[4]);parameters.MultiSampleQuality=p[5];parameters.SwapEffect=static_cast<D3DSWAPEFFECT>(p[6]);parameters.hDeviceWindow=window;
            parameters.Windowed=p[8];parameters.EnableAutoDepthStencil=p[9];parameters.AutoDepthStencilFormat=static_cast<D3DFORMAT>(p[10]);parameters.Flags=p[11];parameters.FullScreen_RefreshRateInHz=p[12];parameters.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
            IDirect3DDevice9* device=nullptr;HRESULT status=d3d->CreateDevice(args[1],static_cast<D3DDEVTYPE>(args[2]),window,args[4],&parameters,&device);
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 backbuffer %ux%u CreateDevice result=%08x",parameters.BackBufferWidth,parameters.BackBufferHeight,uint32_t(status));
            // Without a device the game carries on and faults later in its own
            // code (PowerVR GE8322 reports): after its retry also fails, stop
            // here with the reason instead.
            static unsigned failures=0;failures=FAILED(status)?failures+1:0;
            if(FAILED(status)&&failures<2)return status;
            if(FAILED(status))throw std::runtime_error("La GPU no pudo crear el dispositivo grafico (Vulkan, CreateDevice "+
                std::to_string(uint32_t(status))+"). Usa \"Probar driver\" en el launcher para ver que le falta.");
            {
                int wantSh=ps_sh_res();
                if(wantSh>0&&guestBase){
                    uint32_t opts=0;std::memcpy(&opts,static_cast<const uint8_t*>(guestBase)+0xac6ec0u+0x54u,4);
                    if(opts>=0x00100000u&&opts<0x7f000000u){
                        uint32_t oldSh=0,newSh=static_cast<uint32_t>(wantSh);
                        std::memcpy(&oldSh,static_cast<const uint8_t*>(guestBase)+opts+0x58u,4);
                        std::memcpy(static_cast<uint8_t*>(guestBase)+opts+0x58u,&newSh,4);
                        NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","ShadowDetail(opt 0x0e) %u -> %u (opts=%08x)",oldSh,newSh,opts);
                    }else{
                        NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","ShadowDetail(opt 0x0e) opts=%08x not ready at CreateDevice",opts);
                    }
                }
            }
            write(args[6],wrap(device,Kind::Device));return status;
        }
        }
    }
    if(kind==2){auto device=static_cast<IDirect3DDevice9*>(object);switch(method){
        case 9:{*argumentCount=2;D3DDEVICE_CREATION_PARAMETERS p{};HRESULT status=device->GetCreationParameters(&p);if(SUCCEEDED(status)){write(args[1],p.AdapterOrdinal);write(args[1]+4,p.DeviceType);write(args[1]+8,0xf0000301);write(args[1]+12,p.BehaviorFlags);}return status;}
        case 13:{*argumentCount=3;auto p=presentation(args[1]);IDirect3DSwapChain9* result=nullptr;HRESULT status=device->CreateAdditionalSwapChain(&p,&result);write(args[2],SUCCEEDED(status)?wrap(result,Kind::SwapChain):0);return status;}
        case 16:{*argumentCount=2;auto p=presentation(args[1]);HRESULT status=D3DERR_DEVICELOST;
            // DXVK throws (DxvkError) when it cannot rebuild the swap chain; Windows
            // would report a lost device, which the game retries (Mali G615 report).
            // The old Android window can stay busy for a moment: retry once before giving up.
            for(int attempt=0;attempt<2;++attempt){
                try{status=device->Reset(&p);break;}catch(...){
                    NFS_RUNTIME_LOG(ANDROID_LOG_ERROR,"NFSPS","D3D9 Reset raised a DXVK error (attempt %d)",attempt+1);status=D3DERR_DEVICELOST;
                    if(!attempt)std::this_thread::sleep_for(std::chrono::milliseconds(100));}
            }
            deviceResetPending=status==D3DERR_DEVICELOST;
            resetD3D9StateCache();
            if(SUCCEEDED(status)){
                ps_set_active_res(p.BackBufferWidth,p.BackBufferHeight);
                ps_reg_set_res(p.BackBufferWidth,p.BackBufferHeight);
            }
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 Reset backbuffer %ux%u result=%08x",p.BackBufferWidth,p.BackBufferHeight,uint32_t(status));return status;}
        case 23:{*argumentCount=9;if(args[8])throw std::runtime_error("Shared texture handle pending");if(!args[7])return D3DERR_INVALIDCALL;
            auto original=static_cast<D3DFORMAT>(args[5]),format=nativeTextureFormat(device,original,args[4],D3DRTYPE_TEXTURE);IDirect3DTexture9* texture=nullptr;
            HRESULT status=device->CreateTexture(args[1],args[2],args[3],args[4],format,static_cast<D3DPOOL>(args[6]),&texture,nullptr);
            uint32_t address=SUCCEEDED(status)?wrap(texture,Kind::Texture):0;
            if(address&&!(args[4]&(D3DUSAGE_RENDERTARGET|D3DUSAGE_DEPTHSTENCIL)))objects.at(address).isAssetTex=1;
            if(address&&format!=original){objects.at(address).compressed.texture=std::make_shared<CompressedTexture>(original,args[1],args[2],texture->GetLevelCount(),1);static unsigned fallbacks=0;
                if(++fallbacks<=8||!(fallbacks&255))NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","CPU DXT fallback texture %ux%u format=%u (%u so far)",args[1],args[2],original,fallbacks);}
            write(args[7],address);return status;}
        case 25:{*argumentCount=8;if(args[7])throw std::runtime_error("Shared cube handle pending");if(!args[6])return D3DERR_INVALIDCALL;
            auto original=static_cast<D3DFORMAT>(args[4]),format=nativeTextureFormat(device,original,args[3],D3DRTYPE_CUBETEXTURE);IDirect3DCubeTexture9* texture=nullptr;
            HRESULT status=device->CreateCubeTexture(args[1],args[2],args[3],format,static_cast<D3DPOOL>(args[5]),&texture,nullptr);
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO,"NFSPS","D3D9 CreateCubeTexture edge=%u levels=%u usage=%08x format=%u nativeFormat=%u pool=%u status=%08x output=%08x",args[1],args[2],args[3],unsigned(original),unsigned(format),args[5],uint32_t(status),args[6]);
            uint32_t address=SUCCEEDED(status)?wrap(texture,Kind::Cube):0;
            if(address){if((args[3]&D3DUSAGE_RENDERTARGET)&&!g_cubeRT)g_cubeRT=address;else if(!(args[3]&D3DUSAGE_RENDERTARGET)&&!g_cubeStatic)g_cubeStatic=address;}
            if(address&&!(args[3]&(D3DUSAGE_RENDERTARGET|D3DUSAGE_DEPTHSTENCIL)))objects.at(address).isAssetTex=1;
            if(address&&format!=original)objects.at(address).compressed.texture=std::make_shared<CompressedTexture>(original,args[1],args[1],texture->GetLevelCount(),6,format==D3DFMT_A8B8G8R8);
            write(args[6],address);return status;}
#include "d3d9_device_methods.inc"
    }}
    if(kind==3){auto texture=static_cast<IDirect3DTexture9*>(object);
        if(method==17){*argumentCount=3;auto desc=static_cast<D3DSURFACE_DESC*>(pointer(args[2]));HRESULT status=texture->GetLevelDesc(args[1],desc);if(SUCCEEDED(status))describeOriginal(args[0],desc);return status;}
        if(method==18){*argumentCount=3;IDirect3DSurface9* surface=nullptr;HRESULT status=texture->GetSurfaceLevel(args[1],&surface);uint32_t address=SUCCEEDED(status)?wrap(surface,Kind::Surface):0;if(address){attachTextureSurface(args[0],address);auto view=compressionView(args[0]);view.level=args[1];objects.at(address).compressed=view;}write(args[2],address);return status;}
        if(method==19){*argumentCount=5;return lockTexture(args[0],args[1],args[2],static_cast<const RECT*>(pointer(args[3])),args[4]);}
        if(method==20){*argumentCount=2;copyLockBack(args[0],args[1]);HRESULT status=texture->UnlockRect(args[1]);releaseLock(args[0],args[1]);return status;}}
    if(kind==4){auto texture=static_cast<IDirect3DCubeTexture9*>(object);
        if(method==17){*argumentCount=3;auto desc=static_cast<D3DSURFACE_DESC*>(pointer(args[2]));HRESULT status=texture->GetLevelDesc(args[1],desc);if(SUCCEEDED(status))describeOriginal(args[0],desc);return status;}
        if(method==18){*argumentCount=4;IDirect3DSurface9* surface=nullptr;HRESULT status=texture->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(args[1]),args[2],&surface);uint32_t address=SUCCEEDED(status)?wrap(surface,Kind::Surface):0;if(address){if(args[0]==g_cubeRT&&args[1]<6u)g_cubeRTFace[args[1]]=address;attachTextureSurface(args[0],address);auto view=compressionView(args[0]);view.face=args[1];view.level=args[2];objects.at(address).compressed=view;}write(args[3],address);return status;}
        if(method==19){*argumentCount=6;return lockCube(args[0],args[1],args[2],args[3],static_cast<const RECT*>(pointer(args[4])),args[5]);}
        if(method==20){*argumentCount=3;uint32_t subresource=args[1]*32+args[2];copyLockBack(args[0],subresource);HRESULT status=texture->UnlockRect(static_cast<D3DCUBEMAP_FACES>(args[1]),args[2]);releaseLock(args[0],subresource);return status;}}
    if(kind==5){auto surface=static_cast<IDirect3DSurface9*>(object);
        if(method==12){*argumentCount=2;auto desc=static_cast<D3DSURFACE_DESC*>(pointer(args[1]));HRESULT status=surface->GetDesc(desc);if(SUCCEEDED(status))describeOriginal(args[0],desc);return status;}
        if(method==13){*argumentCount=4;return lockSurface(args[0],args[1],static_cast<const RECT*>(pointer(args[2])),args[3]);}
        if(method==14){*argumentCount=1;copyLockBack(args[0],0);HRESULT status=surface->UnlockRect();releaseLock(args[0],0);return status;}}
    if(kind==6||kind==7){
        if(method==11){*argumentCount=5;return kind==6?lockBuffer<IDirect3DVertexBuffer9,D3DVERTEXBUFFER_DESC>(args[0],args[1],args[2],args[3],args[4]):lockBuffer<IDirect3DIndexBuffer9,D3DINDEXBUFFER_DESC>(args[0],args[1],args[2],args[3],args[4]);}
        if(method==12){*argumentCount=1;copyLockBack(args[0],0);HRESULT status=kind==6?static_cast<IDirect3DVertexBuffer9*>(object)->Unlock():static_cast<IDirect3DIndexBuffer9*>(object)->Unlock();releaseLock(args[0],0);return status;}}
    if(kind==14){auto texture=static_cast<IDirect3DVolumeTexture9*>(object);
        if(method==18){*argumentCount=3;IDirect3DVolume9* volume=nullptr;HRESULT status=texture->GetVolumeLevel(args[1],&volume);uint32_t address=SUCCEEDED(status)?wrap(volume,Kind::Volume):0;if(address)attachTextureSurface(args[0],address);write(args[2],address);return status;}
        if(method==19){*argumentCount=5;return lockVolumeTexture(args[0],args[1],args[2],static_cast<const D3DBOX*>(pointer(args[3])),args[4]);}
        if(method==20){*argumentCount=2;copyLockBack(args[0],args[1]);HRESULT status=texture->UnlockBox(args[1]);releaseLock(args[0],args[1]);return status;}}
    if(kind==15){auto volume=static_cast<IDirect3DVolume9*>(object);
        if(method==7){*argumentCount=3;IUnknown* container=nullptr;HRESULT status=volume->GetContainer(*static_cast<const GUID*>(pointer(args[1])),reinterpret_cast<void**>(&container));
            if(SUCCEEDED(status)&&container){IDirect3DVolumeTexture9* vt=nullptr;if(SUCCEEDED(container->QueryInterface(IID_IDirect3DVolumeTexture9,reinterpret_cast<void**>(&vt)))){vt->Release();write(args[2],wrap(container,Kind::VolumeTexture));}else{container->Release();write(args[2],0);status=E_NOINTERFACE;}}else if(args[2])write(args[2],0);return status;}
        if(method==9){*argumentCount=4;return lockVolume(args[0],args[1],static_cast<const D3DBOX*>(pointer(args[2])),args[3]);}
        if(method==10){*argumentCount=1;copyLockBack(args[0],0);HRESULT status=volume->UnlockBox();releaseLock(args[0],0);return status;}}
#include "d3d9_resource_methods.inc"
    throw std::runtime_error("D3D9 guest method pending: kind="+std::to_string(kind)+" slot="+std::to_string(method));
}
