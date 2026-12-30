struct ResourceLock {void* native;uint32_t guest,size,pitch,rowBytes,rows,flags;CompressedView compressed{};RECT rectangle{};uint32_t nativePitch{};bool mirrored=false;uint32_t slicePitch=0;uint32_t depth=1;};
struct LockEntry {uint64_t key;ResourceLock val;};
std::vector<LockEntry> resourceLocks;
uint64_t lockKey(uint32_t object,uint32_t subresource){return (uint64_t(object)<<32)|subresource;}
inline LockEntry* findLock(uint64_t k){for(auto& e:resourceLocks)if(e.key==k)return &e;return nullptr;}
inline bool hasLock(uint64_t k){return findLock(k)!=nullptr;}
inline void putLock(uint64_t k,ResourceLock v){if(auto* e=findLock(k)){e->val=std::move(v);return;}resourceLocks.push_back(LockEntry{k,std::move(v)});}
inline void eraseLock(uint64_t k){for(size_t i=0;i<resourceLocks.size();++i)if(resourceLocks[i].key==k){if(i+1<resourceLocks.size())resourceLocks[i]=std::move(resourceLocks.back());resourceLocks.pop_back();return;}}
uint32_t rowBytes(D3DFORMAT format,uint32_t width){
    switch(format){
    case D3DFMT_DXT1:return ((width+3)/4)*8;
    case D3DFMT_DXT2:case D3DFMT_DXT3:case D3DFMT_DXT4:case D3DFMT_DXT5:return ((width+3)/4)*16;
    case D3DFMT_R8G8B8:return width*3;
    case D3DFMT_A8:case D3DFMT_L8:case D3DFMT_P8:return width;
    case D3DFMT_R5G6B5:case D3DFMT_X1R5G5B5:case D3DFMT_A1R5G5B5:case D3DFMT_A4R4G4B4:
    case D3DFMT_X4R4G4B4:case D3DFMT_A8L8:case D3DFMT_L16:case D3DFMT_R16F:case D3DFMT_V8U8:return width*2;
    case D3DFMT_A8R8G8B8:case D3DFMT_X8R8G8B8:case D3DFMT_A8B8G8R8:case D3DFMT_X8B8G8R8:
    case D3DFMT_A2R10G10B10:case D3DFMT_A2B10G10R10:case D3DFMT_G16R16:case D3DFMT_R32F:
    case D3DFMT_G16R16F:case D3DFMT_Q8W8V8U8:case D3DFMT_V16U16:return width*4;
    case D3DFMT_A16B16G16R16:case D3DFMT_A16B16G16R16F:case D3DFMT_G32R32F:return width*8;
    case D3DFMT_A32B32G32R32F:return width*16;
    default:throw std::runtime_error("D3D9 lock pixel format pending: "+std::to_string(format));
    }
}
bool blockCompressed(D3DFORMAT format){return format>=D3DFMT_DXT1&&format<=D3DFMT_DXT5;}
HRESULT lockPixels(uint32_t address,uint32_t subresource,const D3DSURFACE_DESC& desc,
                   const D3DLOCKED_RECT& native,const RECT* rect,uint32_t flags,uint32_t output){
    uint32_t width=rect?rect->right-rect->left:desc.Width,height=rect?rect->bottom-rect->top:desc.Height;
    auto view=compressionView(address);
    if(view.texture){
        if(subresource){view.level=subresource%32;view.face=subresource/32;}
        auto& texture=*view.texture;uint32_t fullWidth=texture.mipWidth(view.level),fullHeight=texture.mipHeight(view.level);
        RECT region=rect?*rect:RECT{0,0,static_cast<LONG>(fullWidth),static_cast<LONG>(fullHeight)};
        if(region.left<0||region.top<0||region.right>static_cast<LONG>(fullWidth)||region.bottom>static_cast<LONG>(fullHeight)||region.right<=region.left||region.bottom<=region.top)
            throw std::runtime_error("Invalid compressed lock rectangle");
        if((region.left%4)||(region.top%4)||(region.right%4&&region.right!=static_cast<LONG>(fullWidth))||(region.bottom%4&&region.bottom!=static_cast<LONG>(fullHeight)))
            throw std::runtime_error("Compressed lock rectangle must follow block boundaries");
        if(native.Pitch<=0||static_cast<uint32_t>(native.Pitch)<static_cast<uint32_t>(region.right-region.left)*texture.bytesPerPixel())throw std::runtime_error("Invalid decoded texture pitch");
        uint32_t pitch=texture.pitch(view.level),rows=(region.bottom-region.top+3)/4,bytes=((region.right-region.left+3)/4)*texture.blockBytes();
        uint32_t temporary=allocateGuest(pitch*rows),offset=(region.top/4)*pitch+(region.left/4)*texture.blockBytes();auto& raw=texture.bytes(view.face,view.level);
        if(!(flags&D3DLOCK_DISCARD))for(uint32_t row=0;row<rows;++row)std::memcpy(static_cast<uint8_t*>(pointer(temporary))+row*pitch,raw.data()+offset+row*pitch,bytes);
        putLock(lockKey(address,subresource),ResourceLock{native.pBits,temporary,pitch*rows,pitch,bytes,rows,flags,view,region,static_cast<uint32_t>(native.Pitch)});
        write(output,pitch);write(output+4,temporary);return D3D_OK;
    }
    uint32_t rows=blockCompressed(desc.Format)?(height+3)/4:height,bytes=rowBytes(desc.Format,width);
    if(native.Pitch<=0||static_cast<uint32_t>(native.Pitch)<bytes||!rows)throw std::runtime_error("Invalid D3D9 lock pitch");
    uint64_t size=uint64_t(native.Pitch)*rows;if(size>0x7fffffff)throw std::runtime_error("D3D9 lock allocation too large");
    uint32_t temporary=allocateGuest(size);
    if(!(flags&D3DLOCK_DISCARD))for(uint32_t row=0;row<rows;++row)std::memcpy(static_cast<uint8_t*>(pointer(temporary))+row*native.Pitch,static_cast<const uint8_t*>(native.pBits)+row*native.Pitch,bytes);
    putLock(lockKey(address,subresource),ResourceLock{native.pBits,temporary,static_cast<uint32_t>(size),static_cast<uint32_t>(native.Pitch),bytes,rows,flags});
    write(output,native.Pitch);write(output+4,temporary);return D3D_OK;
}
void copyLockBack(uint32_t address,uint32_t subresource){
    auto* lock=findLock(lockKey(address,subresource));if(!lock)throw std::runtime_error("D3D9 unlock without guest lock");
    auto& data=lock->val;if(!(data.flags&D3DLOCK_READONLY)&&!data.compressed.texture)for(uint32_t z=0;z<data.depth;++z)for(uint32_t row=0;row<data.rows;++row)
        std::memcpy(static_cast<uint8_t*>(data.native)+size_t(z)*data.slicePitch+size_t(row)*data.pitch,
                    static_cast<const uint8_t*>(pointer(data.guest))+size_t(z)*data.slicePitch+size_t(row)*data.pitch,data.rowBytes);
    if(data.compressed.texture&&!(data.flags&D3DLOCK_READONLY)){
        auto& texture=*data.compressed.texture;auto& raw=texture.bytes(data.compressed.face,data.compressed.level);
        uint32_t offset=(data.rectangle.top/4)*data.pitch+(data.rectangle.left/4)*texture.blockBytes();
        for(uint32_t row=0;row<data.rows;++row)std::memcpy(raw.data()+offset+row*data.pitch,static_cast<const uint8_t*>(pointer(data.guest))+row*data.pitch,data.rowBytes);
        uint32_t width=texture.mipWidth(data.compressed.level),height=texture.mipHeight(data.compressed.level);
        auto _dt0=std::chrono::steady_clock::now();
        if(texture.mode()==1&&!texture.rgba8)decodeDXT1Rect16(width,height,raw.data(),raw.size(),uint32_t(data.rectangle.left),uint32_t(data.rectangle.top),
                      uint32_t(data.rectangle.right),uint32_t(data.rectangle.bottom),static_cast<uint8_t*>(data.native),data.nativePitch);
        else decodeDXTRect(texture.mode(),width,height,raw.data(),raw.size(),uint32_t(data.rectangle.left),uint32_t(data.rectangle.top),
                      uint32_t(data.rectangle.right),uint32_t(data.rectangle.bottom),static_cast<uint8_t*>(data.native),data.nativePitch);
        g_dxtDecodeNs.fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-_dt0).count()));
        g_dxtDecodeCount.fetch_add(1);
    }
}
void releaseLock(uint32_t address,uint32_t subresource){uint64_t k=lockKey(address,subresource);if(auto* lock=findLock(k)){if(!lock->val.mirrored)freeGuest(lock->val.guest);eraseLock(k);}}
void releaseObjectLocks(uint32_t address){
    auto objIt=objects.find(address);
    uint32_t okind=objIt!=objects.end()?uint32_t(objIt->second.kind):0u;
    for(size_t i=0;i<resourceLocks.size();){
        if((resourceLocks[i].key>>32)==address){
            static int droppedLog=0;
            if(droppedLog++<32)NFS_RUNTIME_LOG(ANDROID_LOG_WARN,"NFSPS","D3D9 dropped stale lock on Release obj=%08x kind=%u sub=%u guest=%08x mirror=%d",address,okind,uint32_t(resourceLocks[i].key&0xffffffffu),resourceLocks[i].val.guest,resourceLocks[i].val.mirrored?1:0);
            if(!resourceLocks[i].val.mirrored)freeGuest(resourceLocks[i].val.guest);
            if(i+1<resourceLocks.size())resourceLocks[i]=std::move(resourceLocks.back());
            resourceLocks.pop_back();
        }else ++i;
    }
}
HRESULT lockTexture(uint32_t address,uint32_t level,uint32_t output,const RECT* rect,uint32_t flags){
    if(!output||hasLock(lockKey(address,level)))return D3DERR_INVALIDCALL;
    auto texture=nativeObject<IDirect3DTexture9>(address);D3DSURFACE_DESC desc{};HRESULT status=texture->GetLevelDesc(level,&desc);if(FAILED(status))return status;
    D3DLOCKED_RECT lock{};status=texture->LockRect(level,&lock,rect,flags);if(FAILED(status))return status;
    return lockPixels(address,level,desc,lock,rect,flags,output);
}
HRESULT lockCube(uint32_t address,uint32_t face,uint32_t level,uint32_t output,const RECT* rect,uint32_t flags){
    uint32_t subresource=face*32+level;if(!output||hasLock(lockKey(address,subresource)))return D3DERR_INVALIDCALL;
    auto texture=nativeObject<IDirect3DCubeTexture9>(address);D3DSURFACE_DESC desc{};HRESULT status=texture->GetLevelDesc(level,&desc);if(FAILED(status))return status;
    D3DLOCKED_RECT lock{};status=texture->LockRect(static_cast<D3DCUBEMAP_FACES>(face),level,&lock,rect,flags);if(FAILED(status))return status;
    return lockPixels(address,subresource,desc,lock,rect,flags,output);
}
HRESULT lockSurface(uint32_t address,uint32_t output,const RECT* rect,uint32_t flags){
    if(!output||hasLock(lockKey(address,0)))return D3DERR_INVALIDCALL;
    auto surface=nativeObject<IDirect3DSurface9>(address);D3DSURFACE_DESC desc{};HRESULT status=surface->GetDesc(&desc);if(FAILED(status))return status;
    D3DLOCKED_RECT lock{};status=surface->LockRect(&lock,rect,flags);if(FAILED(status))return status;return lockPixels(address,0,desc,lock,rect,flags,output);
}
HRESULT lockVolumePixels(uint32_t address,uint32_t level,const D3DVOLUME_DESC& desc,
                         const D3DLOCKED_BOX& native,const D3DBOX* box,uint32_t flags,uint32_t output){
    uint32_t width=box?box->Right-box->Left:desc.Width;
    uint32_t height=box?box->Bottom-box->Top:desc.Height;
    uint32_t depth=box?box->Back-box->Front:desc.Depth;
    uint32_t rows=blockCompressed(desc.Format)?(height+3)/4:height;
    uint32_t bytes=rowBytes(desc.Format,width);
    if(native.RowPitch<=0||native.SlicePitch<=0||!rows||!depth)throw std::runtime_error("Invalid D3D9 volume lock pitch");
    if(uint32_t(native.RowPitch)<bytes||uint64_t(native.SlicePitch)<uint64_t(native.RowPitch)*rows)throw std::runtime_error("Invalid D3D9 volume slice pitch");
    uint64_t size=uint64_t(native.SlicePitch)*depth;if(size>0x7fffffff)throw std::runtime_error("D3D9 volume lock allocation too large");
    uint32_t temporary=allocateGuest(uint32_t(size));
    if(!(flags&D3DLOCK_DISCARD))for(uint32_t z=0;z<depth;++z)for(uint32_t row=0;row<rows;++row)
        std::memcpy(static_cast<uint8_t*>(pointer(temporary))+size_t(z)*native.SlicePitch+size_t(row)*native.RowPitch,
                    static_cast<const uint8_t*>(native.pBits)+size_t(z)*native.SlicePitch+size_t(row)*native.RowPitch,bytes);
    putLock(lockKey(address,level),ResourceLock{native.pBits,temporary,uint32_t(size),uint32_t(native.RowPitch),bytes,rows,flags,{},{},0,false,uint32_t(native.SlicePitch),depth});
    write(output,uint32_t(native.RowPitch));write(output+4,uint32_t(native.SlicePitch));write(output+8,temporary);return D3D_OK;
}
HRESULT lockVolumeTexture(uint32_t address,uint32_t level,uint32_t output,const D3DBOX* box,uint32_t flags){
    if(!output||hasLock(lockKey(address,level)))return D3DERR_INVALIDCALL;
    auto texture=nativeObject<IDirect3DVolumeTexture9>(address);D3DVOLUME_DESC desc{};HRESULT status=texture->GetLevelDesc(level,&desc);if(FAILED(status))return status;
    D3DLOCKED_BOX lock{};status=texture->LockBox(level,&lock,box,flags);if(FAILED(status))return status;
    return lockVolumePixels(address,level,desc,lock,box,flags,output);
}
HRESULT lockVolume(uint32_t address,uint32_t output,const D3DBOX* box,uint32_t flags){
    if(!output||hasLock(lockKey(address,0)))return D3DERR_INVALIDCALL;
    auto volume=nativeObject<IDirect3DVolume9>(address);D3DVOLUME_DESC desc{};HRESULT status=volume->GetDesc(&desc);if(FAILED(status))return status;
    D3DLOCKED_BOX lock{};status=volume->LockBox(&lock,box,flags);if(FAILED(status))return status;
    return lockVolumePixels(address,0,desc,lock,box,flags,output);
}
template<class Buffer,class Desc>HRESULT lockBuffer(uint32_t address,uint32_t offset,uint32_t size,uint32_t output,uint32_t flags){
    if(!output||hasLock(lockKey(address,0)))return D3DERR_INVALIDCALL;
    auto buffer=nativeObject<Buffer>(address);Desc desc{};HRESULT status=buffer->GetDesc(&desc);if(FAILED(status))return status;
    if(offset>desc.Size||(size&&size>desc.Size-offset))return D3DERR_INVALIDCALL;
    // Dynamic write-only buffers (particles, HUD, skids: locked many times a
    // frame) keep one guest copy for their lifetime. Every write reaches the
    // native buffer through these locks, so the copy already holds what the
    // native one does: no allocation and, above all, no read back from the
    // mapped GPU memory (uncached on Android) before the game writes.
    constexpr DWORD streaming=D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY;
    Object* objPtr=findObjectCached(address);if(!objPtr)throw std::runtime_error("Invalid D3D9 buffer handle");
    auto& entry=*objPtr;
    bool wantMirror=((desc.Usage&streaming)==streaming)||((desc.Usage&D3DUSAGE_WRITEONLY)&&desc.Size<=2097152u);
    if(wantMirror&&!entry.mirror){
        entry.mirror=allocateGuest(desc.Size);std::memset(pointer(entry.mirror),0,desc.Size);
    }
    if(!size)size=desc.Size-offset;
    if((desc.Usage&D3DUSAGE_DYNAMIC)&&entry.bufSize!=desc.Size){entry.bufSize=desc.Size;entry.isDynVB=1u;}
    // Zero-stall DXVK buffer synchronization using a 64-chunk drawnMask:
    //  - If the requested range does not overlap any chunk drawn on the current
    //    DXVK slice, lock with D3DLOCK_NOOVERWRITE (copies only `size` bytes).
    //  - If it overlaps (or buffer is small / full update), lock with
    //    D3DLOCK_DISCARD (renames slice in DXVK, copies mirror, resets drawnMask).
    bool isDynMirrored=entry.mirror&&(desc.Usage&D3DUSAGE_DYNAMIC)&&size>0u;
    bool fullDiscard=isDynMirrored&&flags==0u&&(desc.Size<=65536u||(offset==0u&&size==desc.Size));
    bool explicitDiscard=isDynMirrored&&((flags&D3DLOCK_DISCARD)!=0u)&&!(flags&D3DLOCK_READONLY);
    uint64_t cMask=(isDynMirrored&&flags==0u&&!fullDiscard)?vbChunkMask(desc.Size,offset,uint64_t(offset)+size):0ull;
    bool chunkNoOw=isDynMirrored&&flags==0u&&!fullDiscard&&((entry.drawnMask&cMask)==0ull);
    bool chunkDiscard=isDynMirrored&&flags==0u&&!fullDiscard&&!chunkNoOw;
    bool doDiscard=fullDiscard||chunkDiscard||explicitDiscard;
    UINT lockOff=doDiscard?0u:offset;
    UINT lockSize=doDiscard?desc.Size:size;
    DWORD lockFlags=doDiscard?D3DLOCK_DISCARD:(chunkNoOw?D3DLOCK_NOOVERWRITE:flags);
    void* native=nullptr;status=buffer->Lock(lockOff,lockSize,&native,lockFlags);
    if(FAILED(status)&&(doDiscard||chunkNoOw)){
        doDiscard=false;chunkNoOw=false;lockOff=offset;lockSize=size;lockFlags=flags;
        status=buffer->Lock(lockOff,lockSize,&native,lockFlags);
    }
    if(FAILED(status))return status;
    if(lockFlags&D3DLOCK_DISCARD)entry.drawnMask=0ull;
    if(entry.mirror){
        uint32_t endOff=offset+size;
        if(endOff>entry.writtenHi)entry.writtenHi=endOff;
        uint32_t flushGuest=doDiscard?entry.mirror:(entry.mirror+offset);
        uint32_t flushSize=doDiscard?(entry.writtenHi<desc.Size?entry.writtenHi:desc.Size):size;
        putLock(lockKey(address,0),ResourceLock{native,flushGuest,flushSize,flushSize,flushSize,1,lockFlags,{},{},0,true});
        write(output,entry.mirror+offset);return D3D_OK;
    }
    uint32_t temporary=allocateGuest(size);
    if(!(flags&D3DLOCK_DISCARD))std::memcpy(pointer(temporary),native,size);
    putLock(lockKey(address,0),ResourceLock{native,temporary,size,size,size,1,flags});write(output,temporary);return D3D_OK;
}
