#include "ps_vk_d3d9_router.h"
#include "ps_vk_cmd_queue.h"
#include "ps_vk_device.h"
#include "ps_vk_overlay_spv.h"
#include "ps_vk_present_spv.h"
#include "ps_vk_staging.h"
#include "../../ps_online/android/touch_icons.h"

#include <android/log.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ps_vk {

static constexpr uint32_t kTokenBase   = 0x7E000000u;
static constexpr uint32_t kFxHMagic    = 0x48584644u; /* 'DFXH' */
static constexpr uint32_t kD3dOk       = 0u;
static constexpr uint32_t kD3dErrInvalid = 0x8876086Cu;

enum ComKind : uint32_t {
    CK_D3D9    = 1,
    CK_DEVICE  = 2,
    CK_TEX2D   = 3,
    CK_CUBE    = 4,
    CK_VB      = 5,
    CK_IB      = 6,
    CK_SURF    = 7,
    CK_VOL     = 8,
    CK_VDECL   = 9,
    CK_SHADER  = 10,
    CK_QUERY   = 11,
    CK_SB      = 12,
};

struct GpuBuffer {
    VkBuffer       buf = VK_NULL_HANDLE;
    Allocation     mem_alloc{};
    uint8_t*       mapped = nullptr;
    uint32_t       guest_shadow = 0;
    uint32_t       size = 0;
    uint32_t       fmt = 0; /* 101 = INDEX16, 102 = INDEX32 */
    uint32_t       usage = 0;
    uint32_t       ref_cnt = 1;
    bool           is_index = false;
    bool           coherent = true;
    bool           is_dynamic = false;
    bool           ever_drawn = false;
    uint32_t       lock_off = 0;
    uint32_t       lock_size = 0;
    uint32_t       lock_flags = 0;
    uint32_t       dirty_lo[3]{UINT32_MAX, UINT32_MAX, UINT32_MAX};
    uint32_t       dirty_hi[3]{0, 0, 0};
    bool           slot_need_full[3]{true, true, true};
    bool           slot_all_noow[3]{true, true, true};
    uint64_t       cpu_gen = 0;
    uint64_t       dyn_gen = 0;
    uint64_t       dyn_frame = UINT64_MAX;
    VkBuffer       dyn_buf = VK_NULL_HANDLE;
    VkDeviceSize   dyn_off = 0;
    /* Triple-buffered GPU backing for dynamic buffers (zero copy when cpu_gen unchanged). */
    VkBuffer       slot_buf[3]{};
    Allocation     slot_alloc[3]{};
    uint8_t*       slot_mapped[3]{};
    bool           slot_coherent[3]{true, true, true};
    uint64_t       slot_gen[3]{UINT64_MAX, UINT64_MAX, UINT64_MAX};
    uint64_t       slot_frame[3]{UINT64_MAX, UINT64_MAX, UINT64_MAX};
};

struct PendingLock {
    uint32_t guest_va = 0;
    uint32_t cap = 0;
    uint32_t pitch = 0;
    uint32_t size = 0;
    uint32_t level = 0;
    uint32_t face = 0;
    bool     readonly = false;
    bool     has_rect = false;
    uint32_t rx0 = 0, ry0 = 0, rx1 = 0, ry1 = 0;
};

struct GpuTexture {
    VkImage        image = VK_NULL_HANDLE;
    VkImageView    view = VK_NULL_HANDLE;
    Allocation     mem_alloc{};
    VkDeviceMemory raw_mem = VK_NULL_HANDLE; /* dedicated mem from StagingUploader::upload_dds_volume */
    VkFormat       vk_fmt = VK_FORMAT_B8G8R8A8_UNORM;
    uint32_t       d3d_fmt = 21;
    uint32_t       w = 1, h = 1, d = 1, levels = 1, layers = 1;
    uint32_t       usage = 0;
    uint32_t       ref_cnt = 1;
    uint32_t       bindless_slot = 0;
    uint32_t       bindless_binding = 0; /* 0=2d, 1=cube, 2=3d */
    bool           is_cube = false;
    bool           is_volume = false;
    bool           is_ds = false;
    bool           is_rt = false;
    bool           is_sw_dxt = false;
    bool           vp6_locked = false;
    VkImageLayout  layout = VK_IMAGE_LAYOUT_UNDEFINED;
    uint8_t        dbg_head[8]{};
    bool           dbg_has_head = false;
    std::vector<VkImageView> sub_views; /* face/mip RT or DS views */
    std::unordered_map<uint32_t, PendingLock> pending_locks;
};

struct GpuSurface {
    uint32_t tex_id = 0;   /* 0 for standalone RT/DS/backbuffer */
    uint32_t level = 0;
    uint32_t face = 0;
    uint32_t w = 1, h = 1;
    uint32_t d3d_fmt = 21;
    VkFormat vk_fmt = VK_FORMAT_B8G8R8A8_UNORM;
    VkImage  image = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    Allocation mem_alloc{};
    uint32_t ref_cnt = 1;
    bool     owns_image = false;
    bool     is_ds = false;
    bool     is_backbuffer = false;
    uint32_t bindless_slot = 0;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
};

struct RpKey {
    VkFormat c_fmt = VK_FORMAT_UNDEFINED;
    VkFormat c1_fmt = VK_FORMAT_UNDEFINED;
    VkFormat d_fmt = VK_FORMAT_UNDEFINED;
    uint8_t  load_c = 0;
    uint8_t  load_c1 = 0;
    uint8_t  load_d = 0;
    uint8_t  load_s = 0;
    uint8_t  store_c = 0;
    uint8_t  store_c1 = 0;
    uint8_t  store_d = 0;
    uint8_t  store_s = 0;
    uint8_t  samples = 1;
    bool operator==(const RpKey& o) const {
        return c_fmt == o.c_fmt && c1_fmt == o.c1_fmt && d_fmt == o.d_fmt &&
               load_c == o.load_c && load_c1 == o.load_c1 &&
               load_d == o.load_d && load_s == o.load_s &&
               store_c == o.store_c && store_c1 == o.store_c1 &&
               store_d == o.store_d && store_s == o.store_s &&
               samples == o.samples;
    }
};

struct RpKeyHash {
    size_t operator()(const RpKey& k) const {
        uint64_t h = uint64_t(k.c_fmt) ^ (uint64_t(k.c1_fmt) << 12) ^ (uint64_t(k.d_fmt) << 24);
        h *= 1099511628211ull;
        h ^= uint64_t(k.load_c) | (uint64_t(k.load_c1) << 4) |
             (uint64_t(k.load_d) << 8) | (uint64_t(k.load_s) << 12) |
             (uint64_t(k.store_c) << 16) | (uint64_t(k.store_c1) << 20) |
             (uint64_t(k.store_d) << 24) | (uint64_t(k.store_s) << 28) |
             (uint64_t(k.samples) << 32);
        return static_cast<size_t>(h * 1099511628211ull);
    }
};

struct FbKey {
    VkRenderPass rp = VK_NULL_HANDLE;
    VkImageView  c_view = VK_NULL_HANDLE;
    VkImageView  c_res_view = VK_NULL_HANDLE;
    VkImageView  c1_view = VK_NULL_HANDLE;
    VkImageView  d_view = VK_NULL_HANDLE;
    VkImageView  d_res_view = VK_NULL_HANDLE;
    uint32_t     w = 0, h = 0;
    bool operator==(const FbKey& o) const {
        return rp == o.rp && c_view == o.c_view && c_res_view == o.c_res_view &&
               c1_view == o.c1_view && d_view == o.d_view && d_res_view == o.d_res_view &&
               w == o.w && h == o.h;
    }
};

struct FbKeyHash {
    size_t operator()(const FbKey& k) const {
        uint64_t h = uint64_t(uintptr_t(k.rp)) ^ (uint64_t(uintptr_t(k.c_view)) << 13) ^
                     (uint64_t(uintptr_t(k.c_res_view)) << 17) ^
                     (uint64_t(uintptr_t(k.c1_view)) << 21) ^
                     (uint64_t(uintptr_t(k.d_view)) << 29) ^
                     (uint64_t(uintptr_t(k.d_res_view)) << 35) ^
                     (uint64_t(k.w) << 41) ^ uint64_t(k.h);
        return static_cast<size_t>(h * 1099511628211ull);
    }
};

struct StreamBind {
    uint32_t vb_id = 0;
    uint32_t offset = 0;
    uint32_t stride = 0;
};

struct StateBlockRec {
    uint32_t rs_val[256]{};
    uint64_t rs_mask[4]{};
    uint32_t tex_obj[8]{};
    uint8_t  tex_mask = 0;
    SamplerKey samp[8]{};
    uint8_t  samp_mask = 0;
    uint8_t  samp_is_shadow[8]{};
    uint32_t vs_obj = 0, ps_obj = 0;
    uint16_t vdecl_id = 0;
    bool     has_vs = false, has_ps = false, has_vdecl = false;
    bool     ps_null_explicit = false;
    bool     scissor_en = false, has_scissor_en = false;
};

struct VdeclDbgInfo {
    std::vector<D3D9VertexElement> elems;
};

struct OverlayGpu {
    bool ready = false;
    bool failed = false;
    VkFormat rp_fmt = VK_FORMAT_UNDEFINED;
    VkImage atlas_img = VK_NULL_HANDLE;
    VkDeviceMemory atlas_mem = VK_NULL_HANDLE;
    VkImageView atlas_view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
    VkDescriptorPool dpool = VK_NULL_HANDLE;
    VkDescriptorSet dset = VK_NULL_HANDLE;
    VkDescriptorSet bb_dset = VK_NULL_HANDLE;
    VkImageView bb_view_cached = VK_NULL_HANDLE;
    VkPipelineLayout pipe_layout = VK_NULL_HANDLE;
    VkPipelineLayout present_pipe_layout = VK_NULL_HANDLE;
    VkRenderPass rp = VK_NULL_HANDLE;
    VkPipeline pipe = VK_NULL_HANDLE;
    VkPipeline present_pipe = VK_NULL_HANDLE;
    struct FbSlot { VkImageView view = VK_NULL_HANDLE; VkFramebuffer fb = VK_NULL_HANDLE; uint32_t w = 0, h = 0; };
    FbSlot fbs[8]{};
};

struct RpTsRec {
    uint32_t w = 0, h = 0, d3d_fmt = 0, draws = 0;
    uint8_t  load_c = 0, load_d = 0;
    float    ms = 0.0f;
};

struct RouterState {
    static constexpr uint32_t kMaxRpTs = 64;
    std::recursive_mutex mu;
    PsVkConfig           cfg{};
    PsVkRouterEnv        env{};
    std::unique_ptr<Device> dev;
    ANativeWindow*       live_win = nullptr;
    bool                 active = false;
    bool                 in_rp = false;
    bool                 frame_open = false;

    uint32_t vtables[16]{};
    uint32_t d3d9_obj = 0;
    uint32_t dev_obj = 0;
    uint32_t disp_w = 2400, disp_h = 1080, disp_hz = 60;
    uint32_t msaa_samples = 1;
    uint8_t  active_rp_samples = 1;
    VkImage        msaa_c_img = VK_NULL_HANDLE;
    VkImageView    msaa_c_view = VK_NULL_HANDLE;
    VkDeviceMemory msaa_c_mem = VK_NULL_HANDLE;
    VkImage        msaa_d_img = VK_NULL_HANDLE;
    VkImageView    msaa_d_view = VK_NULL_HANDLE;
    VkDeviceMemory msaa_d_mem = VK_NULL_HANDLE;
    uint32_t msaa_w = 0, msaa_h = 0, msaa_s = 1;
    VkFormat msaa_cfmt = VK_FORMAT_UNDEFINED, msaa_dfmt = VK_FORMAT_UNDEFINED;
    uint64_t cur_frame_idx = 0;
    uint32_t backbuf_surf_id = 0;
    uint32_t backbuf_obj = 0;
    uint32_t cur_rt_surf_id[2]{};
    uint32_t cur_ds_surf_id = 0;
    uint32_t cur_rt_obj[2]{};
    uint32_t cur_ds_obj = 0;

    bool     pending_clear_c = false;
    bool     pending_clear_d = false;
    bool     pending_clear_s = false;
    uint32_t clear_color_argb = 0;
    float    clear_z = 1.0f;
    uint32_t clear_stencil = 0;

    uint32_t active_rp_w = 0, active_rp_h = 0;
    VkRenderPass active_rp = VK_NULL_HANDLE;
    VkFormat active_rp_c_fmt = VK_FORMAT_UNDEFINED;
    VkFormat active_rp_c1_fmt = VK_FORMAT_UNDEFINED;
    VkFormat active_rp_d_fmt = VK_FORMAT_UNDEFINED;
    uint8_t  active_rp_color_cnt = 1;
    uint32_t active_rt_surf[2]{};
    uint32_t active_ds_surf = 0;
    uint32_t dbg_mrt_draws = 0;

    VkViewport vp{0.f, 0.f, 2400.f, 1080.f, 0.f, 1.f};
    VkRect2D   scissor{{0, 0}, {2400, 1080}};
    bool       scissor_en = false;

    StreamBind streams[4]{};
    uint32_t   bound_ib_id = 0;
    uint16_t   bound_vdecl_id = 0;
    uint32_t   bound_vs_obj = 0;
    uint32_t   bound_ps_obj = 0;
    uint32_t   bound_tex_obj[8]{};
    SamplerKey bound_samp[8]{};

    std::unordered_map<uint32_t, GpuBuffer>  bufs;
    std::unordered_map<uint32_t, GpuTexture> texs;
    std::unordered_map<uint32_t, GpuSurface> surfs;
    std::vector<GpuBuffer*>  buf_tab;   /* dense O(1) lookup by resource id (pointer-stable via unordered_map) */
    std::vector<GpuTexture*> tex_tab;
    std::vector<GpuSurface*> surf_tab;
    static constexpr uint32_t kPsFlagsMax = 512;
    uint16_t                 ps_flags_cache[kPsFlagsMax]{};
    float                    hud_gpu_ms = 0.0f;
    float                    hud_cpu_ms = 0.0f;
    float                    hud_temp_c = 0.0f;
    std::unordered_map<uint64_t, uint32_t>   surf_cache; /* (tex_id<<16)|(face<<8)|lvl -> guest surf_obj */
    std::unordered_map<uint32_t, uint16_t>   vdecls;
    std::unordered_map<uint16_t, VdeclDbgInfo> vdecl_dbg;
    std::unordered_map<uint32_t, StateBlockRec> state_blocks;
    uint32_t   recording_sb_id = 0;
    uint32_t   rs_shadow[256]{};
    bool       rs_shadow_valid[256]{};
    std::unordered_map<uint32_t, uint16_t>   shaders; /* guest shader obj -> dense shader_id */
    std::vector<uint16_t>                    shader_tab; /* dense O(1) lookup by guest shader id */
    std::unordered_map<RpKey, VkRenderPass, RpKeyHash> rp_cache;
    std::unordered_map<FbKey, VkFramebuffer, FbKeyHash> fb_cache;
    std::unordered_map<std::string, uint32_t> str_intern;
    uint32_t next_id = 1;
    uint32_t draw_calls_frame = 0;
    uint32_t fps_est = 0;
    uint32_t dbg_tex_cr = 0;
    uint32_t dbg_tex_up = 0;
    uint32_t dbg_tex_fail = 0;
    uint32_t dbg_surf_lk = 0;
    uint32_t dbg_oneshot_up = 0;
    uint32_t dbg_draws_tex0 = 0;
    uint32_t dbg_draws_dummy0 = 0;
    uint32_t dbg_upd_tex = 0;
    uint32_t dbg_clear_rects = 0;
    uint32_t dbg_sb_cr = 0, dbg_sb_beg = 0, dbg_sb_end = 0, dbg_sb_cap = 0, dbg_sb_app = 0;
    uint32_t dbg_fxb_save = 0, dbg_fxb_nosave = 0;
    uint32_t dbg_rs_log = 0;
    uint32_t dbg_set_fvf = 0;
    uint32_t dbg_stretch_rect = 0;
    uint32_t dbg_stretch_ok = 0;
    uint32_t dbg_color_fill = 0;
    uint32_t dbg_rs27_0 = 0, dbg_rs27_1 = 0;
    uint32_t dbg_rs15_0 = 0, dbg_rs15_1 = 0;
    uint32_t dbg_get_rs = 0;
    uint32_t dbg_ubo_fail = 0;
    uint32_t dbg_ubo_reuse = 0;
    uint32_t dbg_d0_log = 0;

    /* Per-frame UBO & draw-state dedup caches */
    VkBuffer last_vs_ubo_buf = VK_NULL_HANDLE;
    uint32_t last_vs_ubo_off = 0, last_vs_ubo_sz = 0;
    VkBuffer last_ps_ubo_buf = VK_NULL_HANDLE;
    uint32_t last_ps_ubo_off = 0, last_ps_ubo_sz = 0;
    VkPipeline bound_pipe = VK_NULL_HANDLE;
    VkRenderPass last_pipe_rp = VK_NULL_HANDLE;
    PipelineKey  last_pipe_key{};
    VkPipeline   last_pipe = VK_NULL_HANDLE;
    bool         last_pipe_valid = false;
    VkViewport bound_vp{};
    VkRect2D   bound_sc{};
    uint32_t   bound_stref = 0;
    uint32_t   bound_bc_val = 0xFFFFFFFFu;
    float      bound_db_const = 0.0f, bound_db_slope = 0.0f;
    bool       bound_vp_valid = false, bound_sc_valid = false, bound_stref_valid = false, bound_bc_valid = false, bound_db_valid = false;
    VkBuffer   bound_vb_buf[4]{};
    VkDeviceSize bound_vb_off[4]{};
    VkBuffer   bound_ib_buf = VK_NULL_HANDLE;
    VkDeviceSize bound_ib_off = 0;
    VkIndexType bound_ib_type = VK_INDEX_TYPE_UINT16;
    SamplerKey last_sk[8]{};
    bool       last_sk_valid[8]{};
    VkSampler  last_samp[8]{};
    uint32_t   last_samp_slot[8]{};

    /* Per-RP 2-query GPU timestamp profiler & CPU timers */
    RpTsRec  ts_meta[3][kMaxRpTs]{};
    uint32_t ts_meta_cnt[3]{};
    int32_t  ts_active_idx = -1;
    uint32_t ts_active_slot = 0;
    float    ts_last_gpu_ms = 0.0f;
    uint32_t ts_last_rps = 0;
    uint32_t ts_last_top_n = 0;
    RpTsRec  ts_last_top[8]{};
    uint64_t cpu_draw_us = 0, cpu_rp_us = 0, cpu_pres_us = 0;
    uint64_t cpu_draw_last = 0, cpu_rp_last = 0, cpu_pres_last = 0;
    uint32_t ubo_reuse_frame = 0, ubo_reuse_last = 0;
    uint32_t ubo_uploads_frame = 0;
    uint32_t ubo_dedup_hits_frame = 0;
    struct UboDedupEntry {
        uint64_t       hash = 0;
        VkBuffer       buf = VK_NULL_HANDLE;
        const uint8_t* ptr = nullptr;
        uint32_t       off = 0;
        uint32_t       sz = 0;
        bool           valid = false;
    };
    static constexpr uint32_t kUboDedupSize = 1024;
    UboDedupEntry ubo_dedup_[kUboDedupSize]{};
    uint32_t rp_cnt_frame = 0, rp_cnt_last = 0;

    /* FrameGraph per-surface liveness & #07 prepass_opt */
    uint32_t main_ds_surf_id = 0;
    uint32_t prepass07_tex_id = 0;
    uint32_t fg_dc_frame = 0, fg_dc_last = 0;
    uint32_t sk07_frame = 0, sk07_last = 0;
    uint32_t dbg_vt_dump = 0;
    uint32_t dbg_selffb_log = 0;
    uint32_t dbg_r32_nosh_log = 0;
    bool     dbg_rp141_done = false;
    bool     cap_rp_ps_active = false;
    uint8_t  cap_rp_load_c = 0, cap_rp_load_d = 0;
    uint32_t cap_rp_draws = 0;
    uint16_t cap_rp_ps_id[16]{};
    uint32_t cap_rp_ps_cnt[16]{};
    uint32_t cap_rp_ps_n = 0;
    uint32_t dbg_unk_fmts[16]{};
    uint32_t dbg_unk_fmt_n = 0;
    /* 1-shot 7-RT PPM snapshot + writer trace for haze root-cause */
    static constexpr uint32_t kCapW = 300;
    static constexpr uint32_t kCapH = 135;
    static constexpr uint32_t kMaxCapSlots = 8;
    struct CapSlot {
        bool used = false;
        char name[40]{};
        uint32_t src_w = 0, src_h = 0, src_fmt = 0, src_tid = 0, src_sid = 0;
        VkImage img = VK_NULL_HANDLE;
        VkDeviceMemory imem = VK_NULL_HANDLE;
        VkBuffer buf = VK_NULL_HANDLE;
        VkDeviceMemory bmem = VK_NULL_HANDLE;
        void* mapped = nullptr;
    };
    CapSlot  caps[kMaxCapSlots]{};
    uint32_t cap_slot_done_mask = 0;
    bool     cap_frame_active = false;
    bool     cap_frame_done = false;
    uint32_t last_frame_draws = 0;
    /* vc148 1-shot post-fxann #00 R32F shadow map + backbuffer dump */
    bool     sh00_dump_done = false;
    uint32_t sh00_dump_sid = 0;
    uint32_t sh00_dump_tid = 0;
    struct CapWriterKey { uint32_t rt_s, rt_t; uint16_t ps_id; };
    CapWriterKey cap_wr[32]{};
    uint32_t cap_wr_cnt[32]{};
    uint32_t cap_wr_n = 0;
    uint32_t fg_ds_sampled_prev[16]{}, fg_ds_sampled_cur[16]{};
    uint32_t fg_ds_sampled_prev_n = 0, fg_ds_sampled_cur_n = 0;
    std::unordered_set<uint32_t> fg_ds_loaded_prev, fg_ds_loaded_cur;
    std::unordered_set<uint32_t> fg_ds_seen_cur;
    std::unordered_map<uint32_t, uint32_t> fg_ds_age;
    CmdPacketQueue cmd_q{};
    OverlayGpu ovl{};
};

static RouterState g_r;

static inline void reset_draw_cmd_cache() {
    g_r.bound_pipe = VK_NULL_HANDLE;
    g_r.last_pipe_valid = false;
    g_r.last_pipe = VK_NULL_HANDLE;
    g_r.last_pipe_rp = VK_NULL_HANDLE;
    g_r.bound_vp_valid = false;
    g_r.bound_sc_valid = false;
    g_r.bound_stref_valid = false;
    g_r.bound_bc_valid = false;
    g_r.bound_db_valid = false;
    for (int s = 0; s < 4; ++s) {
        g_r.bound_vb_buf[s] = VK_NULL_HANDLE;
        g_r.bound_vb_off[s] = 0;
    }
    g_r.bound_ib_buf = VK_NULL_HANDLE;
    g_r.bound_ib_off = 0;
    g_r.bound_ib_type = VK_INDEX_TYPE_UINT16;
    if (g_r.dev) g_r.dev->descriptors().reset_cmd_cache();
}

static inline void fg_ds_mark_sampled(uint32_t id) {
    for (uint32_t i = 0; i < g_r.fg_ds_sampled_cur_n; ++i) {
        if (g_r.fg_ds_sampled_cur[i] == id) return;
    }
    if (g_r.fg_ds_sampled_cur_n < 16u) g_r.fg_ds_sampled_cur[g_r.fg_ds_sampled_cur_n++] = id;
}
static inline bool fg_ds_was_sampled_prev(uint32_t id) {
    for (uint32_t i = 0; i < g_r.fg_ds_sampled_prev_n; ++i) {
        if (g_r.fg_ds_sampled_prev[i] == id) return true;
    }
    return false;
}

static inline bool is_prepass_07_rt(const GpuSurface& cs) {
    /* Shadow maps are square R32F (e.g. 1600x1600 or 2048x2048); #07 linear-depth prepass is screen-aspect. */
    return cs.d3d_fmt == 114u && cs.w >= 2000u && cs.w != cs.h;
}

static inline GpuBuffer* find_buf(uint32_t id) {
    return (id < g_r.buf_tab.size()) ? g_r.buf_tab[id] : nullptr;
}
static inline GpuTexture* find_tex(uint32_t id) {
    return (id < g_r.tex_tab.size()) ? g_r.tex_tab[id] : nullptr;
}
static inline GpuSurface* find_surf(uint32_t id) {
    return (id < g_r.surf_tab.size()) ? g_r.surf_tab[id] : nullptr;
}
static inline uint16_t find_shader(uint32_t id) {
    return (id < g_r.shader_tab.size()) ? g_r.shader_tab[id] : 0u;
}
static inline void reg_shader(uint32_t id, uint16_t sid) {
    if (id >= g_r.shader_tab.size()) g_r.shader_tab.resize(id + 64u, 0u);
    g_r.shader_tab[id] = sid;
}
static inline void reg_buf(uint32_t id, GpuBuffer* p) {
    if (id >= g_r.buf_tab.size()) g_r.buf_tab.resize(id + 64u, nullptr);
    g_r.buf_tab[id] = p;
}
static inline void reg_tex(uint32_t id, GpuTexture* p) {
    if (id >= g_r.tex_tab.size()) g_r.tex_tab.resize(id + 64u, nullptr);
    g_r.tex_tab[id] = p;
}
static inline void reg_surf(uint32_t id, GpuSurface* p) {
    if (id >= g_r.surf_tab.size()) g_r.surf_tab.resize(id + 64u, nullptr);
    g_r.surf_tab[id] = p;
}

enum PsFlagBits : uint16_t {
    PSF_VT_STD        = 1u << 0,
    PSF_VT_ENH        = 1u << 1,
    PSF_COMP_SMOKE    = 1u << 2,
    PSF_COMP_BLUR     = 1u << 3,
    PSF_SMOKE_P0      = 1u << 4,
    PSF_MB_T76        = 1u << 5,
    PSF_DEPTH_READER  = 1u << 6,
    PSF_COMPUTED      = 1u << 7,
    PSF_SHADOW_WRITER = 1u << 8,
};

static inline uint16_t get_ps_flags(uint16_t ps_id) {
    if (ps_id < RouterState::kPsFlagsMax && (g_r.ps_flags_cache[ps_id] & PSF_COMPUTED)) {
        return g_r.ps_flags_cache[ps_id];
    }
    uint16_t fl = PSF_COMPUTED;
    if (g_r.dev) {
        const auto* e = g_r.dev->resources().get_shader_entry(ps_id);
        if (e && e->file_stem[0]) {
            const char* s = e->file_stem;
            if (std::strcmp(s, "ps_b54bef3c69c5") == 0) fl |= PSF_VT_STD;
            else if (std::strcmp(s, "ps_2fb9ed824941") == 0) fl |= PSF_VT_ENH;
            else if (std::strcmp(s, "ps_541b211bc55b") == 0) fl |= PSF_COMP_SMOKE;
            else if (std::strcmp(s, "ps_a6be8efb4baf") == 0) fl |= PSF_COMP_BLUR;
            else if (std::strcmp(s, "ps_8b14613ddb01") == 0) fl |= PSF_SMOKE_P0;
            else if (std::strcmp(s, "ps_e2346fddfdd5") == 0) fl |= PSF_MB_T76;
            else if (std::strcmp(s, "ps_0b1c640ac80b") == 0 ||
                     std::strcmp(s, "ps_0685922a6064") == 0) fl |= PSF_DEPTH_READER;
            else if (std::strcmp(s, "ps_38790c3921ea") == 0 ||
                     std::strcmp(s, "ps_329bc7549c27") == 0 ||
                     std::strcmp(s, "ps_77fb55ba978a") == 0 ||
                     std::strcmp(s, "ps_49b1b5514ca2") == 0 ||
                     std::strcmp(s, "ps_3ce8f3613d6f") == 0 ||
                     std::strcmp(s, "ps_75f0fc104546") == 0 ||
                     std::strcmp(s, "ps_13edbec806bd") == 0 ||
                     std::strcmp(s, "ps_8712eb7072c1") == 0 ||
                     std::strcmp(s, "ps_c3e1faf83814") == 0) fl |= PSF_SHADOW_WRITER;
        }
    }
    if (ps_id < RouterState::kPsFlagsMax) g_r.ps_flags_cache[ps_id] = fl;
    return fl;
}

static inline void mark_c_dirty(uint64_t m[4], uint32_t start, uint32_t cnt) {
    if (cnt == 0u || start >= 256u) return;
    const uint32_t end = std::min(256u, start + cnt);
    for (uint32_t r = start; r < end; ++r) m[r >> 6] |= (1ull << (r & 63u));
}

static inline bool is_c_range_dirty(const uint64_t m[4], uint32_t regs) {
    uint32_t left = std::min(256u, regs);
    for (int w = 0; w < 4 && left > 0u; ++w) {
        const uint64_t mask = (left >= 64u) ? ~0ull : ((1ull << left) - 1ull);
        if (m[w] & mask) return true;
        left = (left >= 64u) ? (left - 64u) : 0u;
    }
    return false;
}

static inline void clear_c_range_dirty(uint64_t m[4], uint32_t regs) {
    uint32_t left = std::min(256u, regs);
    for (int w = 0; w < 4 && left > 0u; ++w) {
        const uint64_t mask = (left >= 64u) ? ~0ull : ((1ull << left) - 1ull);
        m[w] &= ~mask;
        left = (left >= 64u) ? (left - 64u) : 0u;
    }
}

static inline uint32_t& mr32(uint32_t va) {
    return *reinterpret_cast<uint32_t*>(g_r.env.guest_mem + va);
}
static inline uint16_t& mr16(uint32_t va) {
    return *reinterpret_cast<uint16_t*>(g_r.env.guest_mem + va);
}
static inline bool mem_ok(uint32_t va) {
    return va && g_r.env.guest_mem && g_r.env.mem_committed && g_r.env.mem_committed(va);
}

static uint32_t make_vtable(uint32_t kind, uint32_t count) {
    if (g_r.vtables[kind]) return g_r.vtables[kind];
    uint32_t vt = g_r.env.gh_alloc(count * 4u, 1, 16);
    if (!vt) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        mr32(vt + i * 4u) = kTokenBase + kind * 4096u + i * 16u;
    }
    g_r.vtables[kind] = vt;
    return vt;
}

static uint32_t make_guest_obj(uint32_t kind, uint32_t method_cnt, uint32_t handle_id) {
    uint32_t obj = g_r.env.gh_alloc(32u, 1, 16);
    if (!obj) return 0;
    mr32(obj + 0) = make_vtable(kind, method_cnt);
    mr32(obj + 4) = handle_id;
    mr32(obj + 8) = kind;
    return obj;
}

static uint32_t find_mem(const VkFuncs& vk, VkPhysicalDevice phys,
                         uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp{};
    vk.get_phys_mem_props(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    }
    return UINT32_MAX;
}

static VkFormat d3dfmt_to_vk(uint32_t d3d, const DeviceCaps& caps, bool& out_is_ds, bool& out_sw_dxt) {
    out_is_ds = false;
    out_sw_dxt = false;
    switch (d3d) {
    case 21: /* A8R8G8B8 */
    case 22: /* X8R8G8B8 */ return VK_FORMAT_B8G8R8A8_UNORM;
    case 23: /* R5G6B5 */   return VK_FORMAT_R5G6B5_UNORM_PACK16;
    case 25: /* A1R5G5B5 */ return caps.fmts.a1r5g5b5 ? VK_FORMAT_A1R5G5B5_UNORM_PACK16 : VK_FORMAT_B8G8R8A8_UNORM;
    case 26: /* A4R4G4B4 */ return caps.fmts.a4r4g4b4 ? VK_FORMAT_A4R4G4B4_UNORM_PACK16 : VK_FORMAT_B8G8R8A8_UNORM;
    case 28: /* A8 */
    case 50: /* L8 */       return VK_FORMAT_R8_UNORM;
    case 51: /* A8L8 */     return VK_FORMAT_R8G8_UNORM;
    case 75: /* D24S8 */    out_is_ds = true; return caps.fmts.preferred_ds;
    case 77: /* D24X8 */    out_is_ds = true; return caps.fmts.preferred_ds;
    case 80: /* D16 */      out_is_ds = true; return VK_FORMAT_D16_UNORM;
    case 114: /* R32F */    return VK_FORMAT_R32_SFLOAT;
    case 0x31545844u: /* DXT1 */
        if (caps.use_bc_textures) return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
        out_sw_dxt = true; return VK_FORMAT_R8G8B8A8_UNORM;
    case 0x32545844u: /* DXT2 */
    case 0x33545844u: /* DXT3 */
        if (caps.use_bc_textures) return VK_FORMAT_BC2_UNORM_BLOCK;
        out_sw_dxt = true; return VK_FORMAT_R8G8B8A8_UNORM;
    case 0x34545844u: /* DXT4 */
    case 0x35545844u: /* DXT5 */
        if (caps.use_bc_textures) return VK_FORMAT_BC3_UNORM_BLOCK;
        out_sw_dxt = true; return VK_FORMAT_R8G8B8A8_UNORM;
    default:
        if (g_r.env.log_fn && g_r.dbg_unk_fmt_n < 16u) {
            bool seen = false;
            for (uint32_t i = 0; i < g_r.dbg_unk_fmt_n; ++i) {
                if (g_r.dbg_unk_fmts[i] == d3d) { seen = true; break; }
            }
            if (!seen) {
                g_r.dbg_unk_fmts[g_r.dbg_unk_fmt_n++] = d3d;
                char fb[96];
                std::snprintf(fb, sizeof(fb), "ps_vk_unkfmt: d3d=%u(0x%x) -> BGRA8", d3d, d3d);
                g_r.env.log_fn(fb);
            }
        }
        return VK_FORMAT_B8G8R8A8_UNORM;
    }
}

static VkComponentMapping d3dfmt_swizzle(uint32_t d3d) {
    switch (d3d) {
    case 22: /* X8R8G8B8 */
        return {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_ONE};
    case 28: /* A8 -> (0, 0, 0, A) */
        return {VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_ZERO,
                VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_R};
    case 50: /* L8 -> (L, L, L, 1) */
        return {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
    case 51: /* A8L8 -> (L, L, L, A) */
        return {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G};
    default:
        return {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
    }
}

static uint32_t d3dfmt_bpp(uint32_t d3d) {
    switch (d3d) {
    case 28: case 50: return 1;
    case 23: case 25: case 26: case 51: case 80: case 101: return 2;
    case 20: return 3;
    case 0x31545844u: case 0x32545844u: case 0x33545844u:
    case 0x34545844u: case 0x35545844u: return 0;
    default: return 4;
    }
}

static uint32_t calc_pitch(uint32_t d3d, uint32_t w, bool sw_dxt) {
    if (sw_dxt) return w * 4u;
    uint32_t bpp = d3dfmt_bpp(d3d);
    if (bpp > 0) return w * bpp;
    uint32_t bb = (d3d == 0x31545844u) ? 8u : 16u;
    return ((w + 3u) / 4u) * bb;
}

static inline bool fmt_has_stencil(VkFormat f) {
    return f == VK_FORMAT_D24_UNORM_S8_UINT || f == VK_FORMAT_D32_SFLOAT_S8_UINT;
}

static void purge_fb_for_view(VkImageView view, uint64_t serial) {
    if (!view || !g_r.dev) return;
    for (auto it = g_r.fb_cache.begin(); it != g_r.fb_cache.end(); ) {
        if (it->first.c_view == view || it->first.c1_view == view || it->first.d_view == view) {
            g_r.dev->alloc().defer_destroy_framebuffer(it->second, serial);
            it = g_r.fb_cache.erase(it);
        } else {
            ++it;
        }
    }
}

static bool is_surf_pinned(uint32_t sid, const GpuSurface& s) {
    if (s.is_backbuffer) return true;
    return sid == g_r.cur_rt_surf_id[0] || sid == g_r.cur_rt_surf_id[1] ||
           sid == g_r.cur_ds_surf_id ||
           sid == g_r.active_rt_surf[0] || sid == g_r.active_rt_surf[1] ||
           sid == g_r.active_ds_surf ||
           (g_r.cfg.prepass_opt != 0 && sid == g_r.main_ds_surf_id);
}

static bool is_tex_pinned(uint32_t tid) {
    if (tid == 0) return true;
    if (g_r.cfg.prepass_opt != 0 && tid == g_r.prepass07_tex_id) return true;
    for (uint32_t i = 0; i < 8u; ++i) {
        const uint32_t o = g_r.bound_tex_obj[i];
        if (o && mem_ok(o + 4u) && mr32(o + 4u) == tid) return true;
    }
    for (const auto& kv : g_r.surfs) {
        if (kv.second.tex_id == tid && (kv.second.ref_cnt > 0u || is_surf_pinned(kv.first, kv.second))) {
            return true;
        }
    }
    return false;
}

static bool is_buf_pinned(uint32_t bid) {
    if (bid == 0) return true;
    if (bid == g_r.bound_ib_id) return true;
    for (uint32_t i = 0; i < 4u; ++i) {
        if (g_r.streams[i].vb_id == bid) return true;
    }
    return false;
}

static void try_free_texture(uint32_t tid) {
    auto it = g_r.texs.find(tid);
    if (it == g_r.texs.end() || it->second.ref_cnt > 0u || is_tex_pinned(tid)) return;
    if (!g_r.dev || !g_r.dev->device()) return;
    const uint64_t serial = g_r.dev->active_frame_serial();
    auto& gt = it->second;
    auto& al = g_r.dev->alloc();
    if (g_r.dev->caps().use_bindless && gt.bindless_slot > 0u) {
        VkImageView dv = (gt.bindless_binding == 1u) ? g_r.dev->resources().dummy_cube().view
                       : (gt.bindless_binding == 2u) ? g_r.dev->resources().dummy_volume().view
                                                     : g_r.dev->resources().dummy_2d().view;
        g_r.dev->descriptors().set_bindless_image_slot(g_r.dev->vk(), g_r.dev->device(),
                                                       gt.bindless_binding, gt.bindless_slot, dv);
        g_r.dev->descriptors().release_bindless_image(gt.bindless_binding, gt.bindless_slot, serial);
    }
    for (auto sit = g_r.surfs.begin(); sit != g_r.surfs.end(); ) {
        if (sit->second.tex_id == tid) {
            const uint32_t sid = sit->first;
            purge_fb_for_view(sit->second.view, serial);
            const uint64_t sc_key = (uint64_t(tid) << 16) |
                                    (uint64_t(sit->second.face & 0xFFu) << 8) |
                                    uint64_t(sit->second.level & 0xFFu);
            g_r.surf_cache.erase(sc_key);
            if (sid < g_r.surf_tab.size()) g_r.surf_tab[sid] = nullptr;
            sit = g_r.surfs.erase(sit);
        } else {
            ++sit;
        }
    }
    for (VkImageView sv : gt.sub_views) al.defer_destroy_image_view(sv, serial);
    gt.sub_views.clear();
    if (gt.view) {
        purge_fb_for_view(gt.view, serial);
        al.defer_destroy_image_view(gt.view, serial);
    }
    if (gt.image) {
        g_r.dev->layouts().unregister_image(gt.image);
        al.defer_destroy_image(gt.image, gt.mem_alloc, gt.raw_mem, serial);
    }
    for (auto& pl : gt.pending_locks) {
        if (pl.second.guest_va) al.defer_free_guest_va(pl.second.guest_va, serial);
    }
    gt.pending_locks.clear();
    if (tid < g_r.tex_tab.size()) g_r.tex_tab[tid] = nullptr;
    g_r.texs.erase(it);
}

static void try_free_surface(uint32_t sid) {
    auto it = g_r.surfs.find(sid);
    if (it == g_r.surfs.end() || it->second.ref_cnt > 0u) return;
    if (it->second.tex_id != 0u) {
        const uint32_t tid = it->second.tex_id;
        auto tit = g_r.texs.find(tid);
        if (tit != g_r.texs.end() && tit->second.ref_cnt == 0u) try_free_texture(tid);
        return;
    }
    if (is_surf_pinned(sid, it->second) || !g_r.dev || !g_r.dev->device()) return;
    const uint64_t serial = g_r.dev->active_frame_serial();
    auto& s = it->second;
    auto& al = g_r.dev->alloc();
    if (s.view) {
        purge_fb_for_view(s.view, serial);
        al.defer_destroy_image_view(s.view, serial);
    }
    if (s.is_ds && g_r.dev->caps().use_bindless && s.bindless_slot > 0u) {
        g_r.dev->descriptors().set_bindless_image_slot(g_r.dev->vk(), g_r.dev->device(),
                                                       0u, s.bindless_slot,
                                                       g_r.dev->resources().dummy_2d().view);
        g_r.dev->descriptors().release_bindless_image(0u, s.bindless_slot, serial);
    }
    if (s.owns_image && s.image) {
        g_r.dev->layouts().unregister_image(s.image);
        al.defer_destroy_image(s.image, s.mem_alloc, VK_NULL_HANDLE, serial);
    }
    if (sid < g_r.surf_tab.size()) g_r.surf_tab[sid] = nullptr;
    g_r.surfs.erase(it);
}

static void try_free_buffer(uint32_t bid) {
    auto it = g_r.bufs.find(bid);
    if (it == g_r.bufs.end() || it->second.ref_cnt > 0u || is_buf_pinned(bid)) return;
    if (!g_r.dev || !g_r.dev->device()) return;
    const uint64_t serial = g_r.dev->active_frame_serial();
    auto& b = it->second;
    auto& al = g_r.dev->alloc();
    for (int i = 0; i < 3; ++i) {
        if (i > 0 && b.slot_buf[i] == b.slot_buf[0]) continue;
        if (b.slot_buf[i]) {
            for (int s = 0; s < 4; ++s) {
                if (g_r.bound_vb_buf[s] == b.slot_buf[i]) {
                    g_r.bound_vb_buf[s] = VK_NULL_HANDLE;
                    g_r.bound_vb_off[s] = 0;
                }
            }
            if (g_r.bound_ib_buf == b.slot_buf[i]) {
                g_r.bound_ib_buf = VK_NULL_HANDLE;
                g_r.bound_ib_off = 0;
            }
        }
        if (b.slot_buf[i] || b.slot_alloc[i].valid()) {
            al.defer_destroy_buffer(b.slot_buf[i], b.slot_alloc[i], serial);
        }
    }
    if (b.guest_shadow) al.defer_free_guest_va(b.guest_shadow, serial);
    if (bid < g_r.buf_tab.size()) g_r.buf_tab[bid] = nullptr;
    g_r.bufs.erase(it);
}

static inline void sync_cmd_q() {
    if (g_r.cmd_q.is_running()) g_r.cmd_q.flush_and_wait();
}

static void enqueue_img_barrier_cb(VkImage img, VkImageAspectFlags aspect,
                                   VkImageLayout old_layout, VkImageLayout new_layout,
                                   uint32_t base_mip, uint32_t mip_count,
                                   uint32_t base_layer, uint32_t layer_count,
                                   void* /*user*/) {
    CmdImageBarrierPayload bp{};
    bp.image = uint64_t(uintptr_t(img));
    bp.aspect = uint32_t(aspect);
    bp.old_layout = uint32_t(old_layout);
    bp.new_layout = uint32_t(new_layout);
    bp.base_mip = base_mip;
    bp.mip_count = mip_count;
    bp.base_layer = base_layer;
    bp.layer_count = layer_count;
    g_r.cmd_q.enqueue(CmdType::ImageBarrier, bp);
}

static inline void tr_layout(VkImage img, VkImageAspectFlags aspect, VkImageLayout new_layout,
                             uint32_t base_mip, uint32_t mip_count,
                             uint32_t base_layer, uint32_t layer_count) {
    if (g_r.cmd_q.is_running()) {
        g_r.dev->layouts().transition_range_emit(img, aspect, new_layout,
                                                 base_mip, mip_count, base_layer, layer_count,
                                                 enqueue_img_barrier_cb, nullptr);
    } else {
        g_r.dev->layouts().transition_range(g_r.dev->vk(), g_r.dev->active_cmd(), img, aspect,
                                            new_layout, base_mip, mip_count, base_layer, layer_count);
    }
}

static void replay_cmd_packet(const CmdHeader& hdr, const void* payload, void* /*user*/) {
    if (!g_r.dev) return;
    const auto& vk = g_r.dev->vk();
    VkCommandBuffer cmd = g_r.dev->active_cmd();
    if (!cmd) return;
    switch (static_cast<CmdType>(hdr.type)) {
    case CmdType::BindPipeline: {
        const auto* p = static_cast<const CmdBindPipePayload*>(payload);
        vk.cmd_bind_pipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, VkPipeline(uintptr_t(p->pipeline)));
        break;
    }
    case CmdType::SetViewport: {
        const auto* p = static_cast<const CmdViewportPayload*>(payload);
        const VkViewport vp{p->x, p->y, p->w, p->h, p->min_d, p->max_d};
        vk.cmd_set_viewport(cmd, 0, 1, &vp);
        break;
    }
    case CmdType::SetScissor: {
        const auto* p = static_cast<const CmdScissorPayload*>(payload);
        const VkRect2D sc{{p->x, p->y}, {p->w, p->h}};
        vk.cmd_set_scissor(cmd, 0, 1, &sc);
        break;
    }
    case CmdType::SetStencilRef: {
        const auto* p = static_cast<const CmdU32Payload*>(payload);
        vk.cmd_set_stencil_ref(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, p->val);
        break;
    }
    case CmdType::SetBlendConstants: {
        const auto* p = static_cast<const CmdBlendConstPayload*>(payload);
        if (vk.cmd_set_blend_constants) vk.cmd_set_blend_constants(cmd, p->rgba);
        break;
    }
    case CmdType::SetDepthBias: {
        const auto* p = static_cast<const CmdDepthBiasPayload*>(payload);
        if (vk.cmd_set_depth_bias) vk.cmd_set_depth_bias(cmd, p->constant_factor, p->clamp, p->slope_factor);
        break;
    }
    case CmdType::BindVertexBuffer: {
        const auto* p = static_cast<const CmdBindVbPayload*>(payload);
        const VkBuffer vb = VkBuffer(uintptr_t(p->buffer));
        const VkDeviceSize off = VkDeviceSize(p->offset);
        vk.cmd_bind_vertex_buffers(cmd, p->slot, 1, &vb, &off);
        break;
    }
    case CmdType::BindIndexBuffer: {
        const auto* p = static_cast<const CmdBindIbPayload*>(payload);
        vk.cmd_bind_index_buffer(cmd, VkBuffer(uintptr_t(p->buffer)), VkDeviceSize(p->offset),
                                 static_cast<VkIndexType>(p->index_type));
        break;
    }
    case CmdType::BindDescUbo: {
        const auto* p = static_cast<const CmdBindDescUboPayload*>(payload);
        const VkDescriptorSet s0 = VkDescriptorSet(uintptr_t(p->buffer));
        const uint32_t dyn_offs[2] = {p->vs_off, p->ps_off};
        vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                              g_r.dev->descriptors().pipeline_layout(), 0, 1, &s0, 2, dyn_offs);
        break;
    }
    case CmdType::BindDescSet1: {
        const auto* p = static_cast<const CmdBindDescSet1Payload*>(payload);
        const VkDescriptorSet ds = VkDescriptorSet(uintptr_t(p->desc_set));
        vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                              g_r.dev->descriptors().pipeline_layout(), 1, 1, &ds, 0, nullptr);
        break;
    }
    case CmdType::PushConstants: {
        const auto* ph = static_cast<const CmdPushConstPayload*>(payload);
        const void* raw = static_cast<const uint8_t*>(payload) + sizeof(CmdPushConstPayload);
        vk.cmd_push_constants(cmd, g_r.dev->descriptors().pipeline_layout(),
                              VkShaderStageFlags(ph->stages), ph->offset, ph->size, raw);
        break;
    }
    case CmdType::Draw: {
        const auto* p = static_cast<const CmdDrawPayload*>(payload);
        vk.cmd_draw(cmd, p->vertex_count, p->instance_count, p->first_vertex, p->first_instance);
        break;
    }
    case CmdType::DrawIndexed: {
        const auto* p = static_cast<const CmdDrawIndexedPayload*>(payload);
        vk.cmd_draw_indexed(cmd, p->index_count, p->instance_count, p->first_index,
                            p->vertex_offset, p->first_instance);
        break;
    }
    case CmdType::BeginRenderPass: {
        const auto* p = static_cast<const CmdBeginRpPayload*>(payload);
        VkClearValue cvs[5]{};
        const uint32_t nc = std::min<uint32_t>(p->clear_count, 5u);
        for (uint32_t i = 0; i < nc; ++i) {
            std::memcpy(&cvs[i], p->clear_bits[i], sizeof(cvs[i]));
        }
        VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        bi.renderPass = VkRenderPass(uintptr_t(p->render_pass));
        bi.framebuffer = VkFramebuffer(uintptr_t(p->framebuffer));
        bi.renderArea = {{p->x, p->y}, {p->w, p->h}};
        bi.clearValueCount = nc;
        bi.pClearValues = nc ? cvs : nullptr;
        vk.cmd_begin_render_pass(cmd, &bi, VK_SUBPASS_CONTENTS_INLINE);
        break;
    }
    case CmdType::EndRenderPass: {
        vk.cmd_end_render_pass(cmd);
        break;
    }
    case CmdType::ImageBarrier: {
        const auto* p = static_cast<const CmdImageBarrierPayload*>(payload);
        VkImageMemoryBarrier bar{};
        VkPipelineStageFlags ss = 0, ds = 0;
        StagingUploader::fill_layout_barrier(bar, ss, ds,
                                             VkImage(uintptr_t(p->image)),
                                             VkImageAspectFlags(p->aspect),
                                             static_cast<VkImageLayout>(p->old_layout),
                                             static_cast<VkImageLayout>(p->new_layout),
                                             p->base_mip, p->mip_count,
                                             p->base_layer, p->layer_count);
        vk.cmd_pipeline_barrier(cmd, ss, ds, 0, 0, nullptr, 0, nullptr, 1, &bar);
        break;
    }
    case CmdType::WriteTimestamp: {
        const auto* p = static_cast<const CmdTimestampPayload*>(payload);
        if (g_r.dev->ts_pool() && vk.cmd_write_timestamp) {
            vk.cmd_write_timestamp(cmd, static_cast<VkPipelineStageFlagBits>(p->stage),
                                   g_r.dev->ts_pool(), p->query);
        }
        break;
    }
    default:
        break;
    }
}

static void end_active_rp() {
    if (!g_r.in_rp || !g_r.dev) return;
    const auto& vk = g_r.dev->vk();
    if (g_r.cmd_q.is_running()) {
        uint32_t dummy = 0u;
        g_r.cmd_q.enqueue(CmdType::EndRenderPass, dummy);
        if (g_r.ts_active_idx >= 0 && g_r.dev->ts_pool() && vk.cmd_write_timestamp) {
            const uint32_t q = g_r.ts_active_slot * (RouterState::kMaxRpTs * 2u) +
                               uint32_t(g_r.ts_active_idx) * 2u + 1u;
            g_r.cmd_q.enqueue(CmdType::WriteTimestamp,
                              CmdTimestampPayload{q, uint32_t(VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT)});
            g_r.ts_active_idx = -1;
        }
        g_r.cmd_q.commit();
    } else {
        VkCommandBuffer cmd = g_r.dev->active_cmd();
        vk.cmd_end_render_pass(cmd);
        if (g_r.ts_active_idx >= 0 && g_r.dev->ts_pool() && vk.cmd_write_timestamp) {
            const uint32_t q = g_r.ts_active_slot * (RouterState::kMaxRpTs * 2u) +
                               uint32_t(g_r.ts_active_idx) * 2u + 1u;
            vk.cmd_write_timestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, g_r.dev->ts_pool(), q);
            g_r.ts_active_idx = -1;
        }
    }
    for (int ci = 0; ci < 2; ++ci) {
        if (!g_r.active_rt_surf[ci]) continue;
        auto cit = g_r.surfs.find(g_r.active_rt_surf[ci]);
        if (cit != g_r.surfs.end()) {
            g_r.dev->layouts().set_range(cit->second.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                         cit->second.level, 1, cit->second.face, 1);
            cit->second.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }
    }
    auto dit = g_r.surfs.find(g_r.active_ds_surf);
    if (dit != g_r.surfs.end()) {
        g_r.dev->layouts().set_range(dit->second.image, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                                     dit->second.level, 1, dit->second.face, 1);
        dit->second.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    }
    if (g_r.cap_rp_ps_active && !g_r.dbg_rp141_done && g_r.active_rp_w >= 2000u &&
        g_r.cap_rp_load_c == 1u && g_r.cap_rp_load_d == 0u && g_r.cap_rp_draws >= 16u && g_r.env.log_fn) {
        g_r.dbg_rp141_done = true;
        PsVkStats st{};
        g_r.dev->fill_stats(&st);
        uint32_t ord[16];
        for (uint32_t i = 0; i < g_r.cap_rp_ps_n; ++i) ord[i] = i;
        std::sort(ord, ord + g_r.cap_rp_ps_n, [&](uint32_t a, uint32_t b) {
            return g_r.cap_rp_ps_cnt[a] > g_r.cap_rp_ps_cnt[b];
        });
        char rb[512];
        int off = std::snprintf(rb, sizeof(rb), "ps_vk_rp141: f=%llu %ux%u dr=%u l=1/0 top=",
                                (unsigned long long)st.frame_index, g_r.active_rp_w, g_r.active_rp_h,
                                g_r.cap_rp_draws);
        for (uint32_t i = 0; i < g_r.cap_rp_ps_n && i < 6u && off < int(sizeof(rb)) - 48; ++i) {
            const uint32_t idx = ord[i];
            const auto* e = g_r.dev->resources().get_shader_entry(g_r.cap_rp_ps_id[idx]);
            off += std::snprintf(rb + off, sizeof(rb) - size_t(off), " [%s:%u]",
                                 e ? e->file_stem : "?", g_r.cap_rp_ps_cnt[idx]);
        }
        g_r.env.log_fn(rb);
    }
    g_r.cap_rp_ps_active = false;
    g_r.in_rp = false;
    g_r.active_rp = VK_NULL_HANDLE;
    reset_draw_cmd_cache();
}

static void ensure_frame_open() {
    if (g_r.frame_open || !g_r.dev || !g_r.dev->is_initialized() || g_r.dev->is_device_lost()) return;
    if (g_r.dev->begin_frame()) {
        g_r.frame_open = true;
        {
            PsVkStats st_f{};
            g_r.dev->fill_stats(&st_f);
            g_r.cur_frame_idx = st_f.frame_index;
        }
        g_r.last_frame_draws = g_r.draw_calls_frame;
        g_r.cpu_draw_last = g_r.cpu_draw_us;
        g_r.cpu_rp_last = g_r.cpu_rp_us;
        g_r.ubo_reuse_last = g_r.ubo_reuse_frame;
        g_r.rp_cnt_last = g_r.rp_cnt_frame;
        g_r.draw_calls_frame = 0;
        if (!g_r.cap_frame_done && !g_r.cap_frame_active && g_r.cfg.pp_dump_at > 0) {
            PsVkStats st{};
            g_r.dev->fill_stats(&st);
            if (st.frame_index >= uint64_t(g_r.cfg.pp_dump_at)) {
                g_r.cap_frame_active = true;
                g_r.cap_slot_done_mask = 0;
                g_r.cap_wr_n = 0;
                if (g_r.env.log_fn) {
                    char cb[128];
                    std::snprintf(cb, sizeof(cb), "ps_vk_cap: armed f=%llu prev_draws=%u pp_dbg=0x%x",
                                  (unsigned long long)st.frame_index, g_r.last_frame_draws, g_r.cfg.pp_dbg);
                    g_r.env.log_fn(cb);
                }
            }
        }
        g_r.cpu_draw_us = 0;
        g_r.cpu_rp_us = 0;
        g_r.cpu_pres_us = 0;
        g_r.ubo_reuse_frame = 0;
        g_r.ubo_uploads_frame = 0;
        g_r.ubo_dedup_hits_frame = 0;
        for (uint32_t i = 0; i < RouterState::kUboDedupSize; ++i) g_r.ubo_dedup_[i].valid = false;
        g_r.rp_cnt_frame = 0;
        g_r.fg_dc_last = g_r.fg_dc_frame;
        g_r.sk07_last = g_r.sk07_frame;
        g_r.fg_dc_frame = 0;
        g_r.sk07_frame = 0;
        for (uint32_t i = 0; i < g_r.fg_ds_sampled_cur_n; ++i) g_r.fg_ds_sampled_prev[i] = g_r.fg_ds_sampled_cur[i];
        g_r.fg_ds_sampled_prev_n = g_r.fg_ds_sampled_cur_n;
        g_r.fg_ds_sampled_cur_n = 0;
        g_r.fg_ds_loaded_prev.swap(g_r.fg_ds_loaded_cur);
        g_r.fg_ds_loaded_cur.clear();
        for (uint32_t sid : g_r.fg_ds_seen_cur) ++g_r.fg_ds_age[sid];
        g_r.fg_ds_seen_cur.clear();
        g_r.last_vs_ubo_buf = VK_NULL_HANDLE;
        g_r.last_vs_ubo_sz = 0;
        g_r.last_ps_ubo_buf = VK_NULL_HANDLE;
        g_r.last_ps_ubo_sz = 0;
        g_r.ts_active_idx = -1;
        reset_draw_cmd_cache();

        VkQueryPool tp = g_r.dev->ts_pool();
        const auto& vk = g_r.dev->vk();
        const uint32_t slot = g_r.dev->frame_slot();
        if (tp && slot < 3u) {
            const uint32_t cnt = g_r.ts_meta_cnt[slot];
            if (cnt > 0u && vk.get_query_pool_results) {
                uint64_t vals[RouterState::kMaxRpTs * 2u]{};
                if (vk.get_query_pool_results(g_r.dev->device(), tp,
                                              slot * (RouterState::kMaxRpTs * 2u), cnt * 2u,
                                              size_t(cnt) * 2u * sizeof(uint64_t), vals,
                                              sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
                    const double scale = double(g_r.dev->caps().timestamp_period_ns) * 1e-6;
                    RpTsRec sorted[RouterState::kMaxRpTs];
                    float sum_ms = 0.0f;
                    for (uint32_t i = 0; i < cnt; ++i) {
                        sorted[i] = g_r.ts_meta[slot][i];
                        const uint64_t t0 = vals[i * 2u], t1 = vals[i * 2u + 1u];
                        sorted[i].ms = (t1 > t0) ? float(double(t1 - t0) * scale) : 0.0f;
                        sum_ms += sorted[i].ms;
                    }
                    std::sort(sorted, sorted + cnt, [](const RpTsRec& a, const RpTsRec& b) { return a.ms > b.ms; });
                    g_r.ts_last_gpu_ms = sum_ms;
                    g_r.ts_last_rps = cnt;
                    g_r.ts_last_top_n = std::min<uint32_t>(cnt, 8u);
                    for (uint32_t i = 0; i < g_r.ts_last_top_n; ++i) g_r.ts_last_top[i] = sorted[i];
                }
            }
            g_r.ts_meta_cnt[slot] = 0u;
            if (vk.cmd_reset_query_pool) {
                sync_cmd_q();
                vk.cmd_reset_query_pool(g_r.dev->active_cmd(), tp,
                                        slot * (RouterState::kMaxRpTs * 2u),
                                        RouterState::kMaxRpTs * 2u);
            }
        }
    }
}

static VkRenderPass get_or_create_rp(const RpKey& key) {
    auto it = g_r.rp_cache.find(key);
    if (it != g_r.rp_cache.end()) return it->second;

    const VkSampleCountFlagBits sc = static_cast<VkSampleCountFlagBits>(key.samples > 1 ? key.samples : 1u);
    const bool use_resolve = (key.samples > 1 && key.c_fmt != VK_FORMAT_UNDEFINED && key.c1_fmt == VK_FORMAT_UNDEFINED);
    const bool has_c0 = (key.c_fmt != VK_FORMAT_UNDEFINED);
    const bool has_c1 = (key.c1_fmt != VK_FORMAT_UNDEFINED);
    const bool has_d  = (key.d_fmt != VK_FORMAT_UNDEFINED);
    const bool use_d_resolve = (use_resolve && has_d && g_r.dev->vk().create_render_pass2 != nullptr);

    if (use_d_resolve) {
        /* Vulkan 1.2 / VK_KHR_depth_stencil_resolve: resolves BOTH color AND depth/stencil
         * on-tile into 1x targets so MSAA 2x/4x works cleanly across subsequent LOAD passes. */
        const bool has_s = fmt_has_stencil(key.d_fmt);
        VkAttachmentDescription2 atts[4]{};
        for (int i = 0; i < 4; ++i) atts[i].sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2;
        uint32_t na = 0;

        atts[na].format = key.c_fmt;
        atts[na].samples = sc;
        atts[na].loadOp = static_cast<VkAttachmentLoadOp>(key.load_c);
        atts[na].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[na].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[na].initialLayout = (atts[na].loadOp == VK_ATTACHMENT_LOAD_OP_LOAD)
                                     ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                     : VK_IMAGE_LAYOUT_UNDEFINED;
        atts[na].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAttachmentReference2 c_ref{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2, nullptr, na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT};
        ++na;

        atts[na].format = key.c_fmt;
        atts[na].samples = VK_SAMPLE_COUNT_1_BIT;
        atts[na].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        atts[na].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[na].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        atts[na].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAttachmentReference2 c_res_ref{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2, nullptr, na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT};
        ++na;

        atts[na].format = key.d_fmt;
        atts[na].samples = sc;
        atts[na].loadOp = static_cast<VkAttachmentLoadOp>(key.load_d);
        atts[na].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[na].stencilLoadOp = has_s ? static_cast<VkAttachmentLoadOp>(key.load_s) : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        const bool any_load = (atts[na].loadOp == VK_ATTACHMENT_LOAD_OP_LOAD) ||
                              (has_s && atts[na].stencilLoadOp == VK_ATTACHMENT_LOAD_OP_LOAD);
        atts[na].initialLayout = any_load
                                     ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
                                     : VK_IMAGE_LAYOUT_UNDEFINED;
        atts[na].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        const VkImageAspectFlags d_asp = has_s
            ? VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
            : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT);
        VkAttachmentReference2 d_ref{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2, nullptr, na, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, d_asp};
        ++na;

        atts[na].format = key.d_fmt;
        atts[na].samples = VK_SAMPLE_COUNT_1_BIT;
        atts[na].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        atts[na].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[na].stencilStoreOp = has_s ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[na].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        atts[na].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        VkAttachmentReference2 d_res_ref{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2, nullptr, na, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, d_asp};
        ++na;

        VkSubpassDescriptionDepthStencilResolve ds_res{VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_DEPTH_STENCIL_RESOLVE};
        ds_res.depthResolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
        ds_res.stencilResolveMode = has_s ? VK_RESOLVE_MODE_SAMPLE_ZERO_BIT : VK_RESOLVE_MODE_NONE;
        ds_res.pDepthStencilResolveAttachment = &d_res_ref;

        VkSubpassDescription2 sp2{VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2};
        sp2.pNext = &ds_res;
        sp2.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sp2.colorAttachmentCount = 1;
        sp2.pColorAttachments = &c_ref;
        sp2.pResolveAttachments = &c_res_ref;
        sp2.pDepthStencilAttachment = &d_ref;

        VkSubpassDependency2 dep2{VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2};
        dep2.srcSubpass = VK_SUBPASS_EXTERNAL;
        dep2.dstSubpass = 0;
        dep2.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT |
                            VK_PIPELINE_STAGE_TRANSFER_BIT |
                            VK_PIPELINE_STAGE_VERTEX_SHADER_BIT |
                            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dep2.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dep2.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_TRANSFER_WRITE_BIT;
        dep2.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        VkRenderPassCreateInfo2 rpci2{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2};
        rpci2.attachmentCount = na;
        rpci2.pAttachments = atts;
        rpci2.subpassCount = 1;
        rpci2.pSubpasses = &sp2;
        rpci2.dependencyCount = 1;
        rpci2.pDependencies = &dep2;

        VkRenderPass rp2 = VK_NULL_HANDLE;
        if (g_r.dev->vk().create_render_pass2(g_r.dev->device(), &rpci2, nullptr, &rp2) == VK_SUCCESS && rp2) {
            g_r.rp_cache.emplace(key, rp2);
            return rp2;
        }
    }

    VkAttachmentDescription atts[4]{};
    VkAttachmentReference c_refs[2]{};
    VkAttachmentReference res_ref{};
    VkAttachmentReference d_ref{};
    uint32_t na = 0, nc = 0;

    if (has_c0) {
        auto& a = atts[na];
        a.format = key.c_fmt;
        a.samples = use_resolve ? sc : VK_SAMPLE_COUNT_1_BIT;
        a.loadOp = static_cast<VkAttachmentLoadOp>(key.load_c);
        a.storeOp = use_resolve ? VK_ATTACHMENT_STORE_OP_DONT_CARE : static_cast<VkAttachmentStoreOp>(key.store_c);
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout = (a.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD)
                              ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                              : VK_IMAGE_LAYOUT_UNDEFINED;
        a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        c_refs[nc++] = {na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        ++na;
    }
    if (use_resolve) {
        auto& r = atts[na];
        r.format = key.c_fmt;
        r.samples = VK_SAMPLE_COUNT_1_BIT;
        r.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        r.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        r.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        r.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        r.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        r.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        res_ref = {na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        ++na;
    }
    if (has_c1) {
        auto& a = atts[na];
        a.format = key.c1_fmt;
        a.samples = VK_SAMPLE_COUNT_1_BIT;
        a.loadOp = static_cast<VkAttachmentLoadOp>(key.load_c1);
        a.storeOp = static_cast<VkAttachmentStoreOp>(key.store_c1);
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout = (a.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD)
                              ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                              : VK_IMAGE_LAYOUT_UNDEFINED;
        a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        c_refs[nc++] = {na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        ++na;
    }
    if (has_d) {
        auto& a = atts[na];
        a.format = key.d_fmt;
        a.samples = use_resolve ? sc : VK_SAMPLE_COUNT_1_BIT;
        a.loadOp = static_cast<VkAttachmentLoadOp>(key.load_d);
        a.storeOp = use_resolve ? VK_ATTACHMENT_STORE_OP_DONT_CARE : static_cast<VkAttachmentStoreOp>(key.store_d);
        const bool has_s = fmt_has_stencil(key.d_fmt);
        a.stencilLoadOp = has_s ? static_cast<VkAttachmentLoadOp>(key.load_s) : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp = (has_s && !use_resolve) ? static_cast<VkAttachmentStoreOp>(key.store_s) : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        const bool any_load = (a.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD) ||
                              (has_s && a.stencilLoadOp == VK_ATTACHMENT_LOAD_OP_LOAD);
        a.initialLayout = any_load
                              ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
                              : VK_IMAGE_LAYOUT_UNDEFINED;
        a.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        d_ref = {na, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        ++na;
    }
    VkSubpassDescription sp{};
    sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sp.colorAttachmentCount = nc;
    sp.pColorAttachments = nc ? c_refs : nullptr;
    sp.pResolveAttachments = use_resolve ? &res_ref : nullptr;
    sp.pDepthStencilAttachment = has_d ? &d_ref : nullptr;

    /* Narrow external dependency covering prior RT/DS writes, Transfer (StretchRect/upload),
     * and Vertex/Fragment reads (WAR). No 0->0 self-dep, no ALL_COMMANDS_BIT. */
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                       VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                       VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT |
                       VK_PIPELINE_STAGE_TRANSFER_BIT |
                       VK_PIPELINE_STAGE_VERTEX_SHADER_BIT |
                       VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                       VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                       VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    dep.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
                        VK_ACCESS_TRANSFER_WRITE_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rpci.attachmentCount = na;
    rpci.pAttachments = atts;
    rpci.subpassCount = 1;
    rpci.pSubpasses = &sp;
    rpci.dependencyCount = 1;
    rpci.pDependencies = &dep;

    VkRenderPass rp = VK_NULL_HANDLE;
    g_r.dev->vk().create_render_pass(g_r.dev->device(), &rpci, nullptr, &rp);
    if (rp) g_r.rp_cache.emplace(key, rp);
    return rp;
}

static VkFramebuffer get_or_create_fb(const FbKey& key) {
    auto it = g_r.fb_cache.find(key);
    if (it != g_r.fb_cache.end()) return it->second;
    VkImageView views[5]{};
    uint32_t nv = 0;
    if (key.c_view) views[nv++] = key.c_view;
    if (key.c_res_view) views[nv++] = key.c_res_view;
    if (key.c1_view) views[nv++] = key.c1_view;
    if (key.d_view) views[nv++] = key.d_view;
    if (key.d_res_view) views[nv++] = key.d_res_view;
    VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fci.renderPass = key.rp;
    fci.attachmentCount = nv;
    fci.pAttachments = views;
    fci.width = key.w;
    fci.height = key.h;
    fci.layers = 1;
    VkFramebuffer fb = VK_NULL_HANDLE;
    g_r.dev->vk().create_framebuffer(g_r.dev->device(), &fci, nullptr, &fb);
    if (fb) g_r.fb_cache.emplace(key, fb);
    return fb;
}

static bool ensure_active_rp() {
    ensure_frame_open();
    if (!g_r.frame_open) return false;
    auto cit = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
    GpuSurface* cs = (cit != g_r.surfs.end()) ? &cit->second : nullptr;
    GpuSurface* c1s = nullptr;
    if (g_r.cur_rt_surf_id[1]) {
        auto c1it = g_r.surfs.find(g_r.cur_rt_surf_id[1]);
        if (c1it != g_r.surfs.end()) c1s = &c1it->second;
    }
    if (cs && c1s && (c1s->w != cs->w || c1s->h != cs->h)) c1s = nullptr;
    auto dit = g_r.surfs.find(g_r.cur_ds_surf_id);
    GpuSurface* ds = (dit != g_r.surfs.end()) ? &dit->second : nullptr;
    if (!cs && !c1s && !ds) return false;

    const uint32_t rp_w = cs ? cs->w : (c1s ? c1s->w : ds->w);
    const uint32_t rp_h = cs ? cs->h : (c1s ? c1s->h : ds->h);

    if (g_r.in_rp && g_r.active_rt_surf[0] == g_r.cur_rt_surf_id[0] &&
        g_r.active_rt_surf[1] == (c1s ? g_r.cur_rt_surf_id[1] : 0u) &&
        g_r.active_ds_surf == g_r.cur_ds_surf_id &&
        !g_r.pending_clear_c && !g_r.pending_clear_d && !g_r.pending_clear_s) {
        return true;
    }
    const auto rp_t0 = std::chrono::steady_clock::now();
    end_active_rp();

    RpKey rpk{};
    rpk.c_fmt = cs ? cs->vk_fmt : VK_FORMAT_UNDEFINED;
    rpk.c1_fmt = c1s ? c1s->vk_fmt : VK_FORMAT_UNDEFINED;
    rpk.d_fmt = ds ? ds->vk_fmt : VK_FORMAT_UNDEFINED;
    rpk.load_c = cs ? (g_r.pending_clear_c ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD)
                    : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    rpk.load_c1 = c1s ? (g_r.pending_clear_c ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD)
                      : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    rpk.load_d = ds ? (g_r.pending_clear_d ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD)
                    : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    const bool ds_has_s = ds && fmt_has_stencil(ds->vk_fmt);
    rpk.load_s = ds_has_s ? (g_r.pending_clear_s ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD)
                          : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    /* 1-time UNDEFINED -> CLEAR invariant: never LOAD uninitialized VRAM on first use. */
    bool forced_clear_c = false, forced_clear_c1 = false, forced_clear_d = false;
    if (cs && rpk.load_c == VK_ATTACHMENT_LOAD_OP_LOAD &&
        g_r.dev->layouts().get(cs->image, cs->level, cs->face) == VK_IMAGE_LAYOUT_UNDEFINED) {
        rpk.load_c = VK_ATTACHMENT_LOAD_OP_CLEAR;
        forced_clear_c = true;
    }
    if (c1s && rpk.load_c1 == VK_ATTACHMENT_LOAD_OP_LOAD &&
        g_r.dev->layouts().get(c1s->image, c1s->level, c1s->face) == VK_IMAGE_LAYOUT_UNDEFINED) {
        rpk.load_c1 = VK_ATTACHMENT_LOAD_OP_CLEAR;
        forced_clear_c1 = true;
    }
    if (ds && g_r.dev->layouts().get(ds->image, ds->level, ds->face) == VK_IMAGE_LAYOUT_UNDEFINED) {
        if (rpk.load_d == VK_ATTACHMENT_LOAD_OP_LOAD) { rpk.load_d = VK_ATTACHMENT_LOAD_OP_CLEAR; forced_clear_d = true; }
        if (ds_has_s && rpk.load_s == VK_ATTACHMENT_LOAD_OP_LOAD) { rpk.load_s = VK_ATTACHMENT_LOAD_OP_CLEAR; forced_clear_d = true; }
    }
    rpk.store_c = cs ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
    rpk.store_c1 = c1s ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
    if (ds) {
        if (cs && cs->d3d_fmt == 21u && cs->w >= 2000u) g_r.main_ds_surf_id = g_r.cur_ds_surf_id;
        g_r.fg_ds_seen_cur.insert(g_r.cur_ds_surf_id);
        if (rpk.load_d == VK_ATTACHMENT_LOAD_OP_LOAD || (ds_has_s && rpk.load_s == VK_ATTACHMENT_LOAD_OP_LOAD)) {
            g_r.fg_ds_loaded_cur.insert(g_r.cur_ds_surf_id);
        }
        const bool ds_pin = (g_r.cfg.prepass_opt != 0) && (g_r.cur_ds_surf_id == g_r.main_ds_surf_id);
        const bool ds_live = ds_pin ||
                             fg_ds_was_sampled_prev(g_r.cur_ds_surf_id) ||
                             (g_r.fg_ds_loaded_prev.count(g_r.cur_ds_surf_id) != 0);
        const uint32_t age = g_r.fg_ds_age[g_r.cur_ds_surf_id];
        if (g_r.cfg.fg_liveness && !ds_live && age >= 4u) {
            rpk.store_d = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            rpk.store_s = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            ++g_r.fg_dc_frame;
        } else {
            rpk.store_d = VK_ATTACHMENT_STORE_OP_STORE;
            rpk.store_s = ds_has_s ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }
    } else {
        rpk.store_d = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        rpk.store_s = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }

    if (cs && rpk.load_c == VK_ATTACHMENT_LOAD_OP_LOAD) {
        tr_layout(cs->image, VK_IMAGE_ASPECT_COLOR_BIT,
                  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                  cs->level, 1, cs->face, 1);
        cs->layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }
    if (c1s && rpk.load_c1 == VK_ATTACHMENT_LOAD_OP_LOAD) {
        tr_layout(c1s->image, VK_IMAGE_ASPECT_COLOR_BIT,
                  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                  c1s->level, 1, c1s->face, 1);
        c1s->layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }
    if (ds && (rpk.load_d == VK_ATTACHMENT_LOAD_OP_LOAD || (ds_has_s && rpk.load_s == VK_ATTACHMENT_LOAD_OP_LOAD))) {
        tr_layout(ds->image,
                  ds_has_s ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) : VK_IMAGE_ASPECT_DEPTH_BIT,
                  VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                  ds->level, 1, ds->face, 1);
        ds->layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    }

    const bool is_main_scene_rt = cs && cs->d3d_fmt == 21u && cs->w == g_r.disp_w && cs->h == g_r.disp_h;
    const bool can_ds_resolve = (g_r.dev->vk().create_render_pass2 != nullptr);
    /* With vkCreateRenderPass2 + depth_stencil_resolve we resolve BOTH color AND depth on-tile.
     * Otherwise only allow MSAA when depth/stencil is DONT_CARE. */
    const bool try_msaa = (g_r.msaa_samples > 1u && is_main_scene_rt && !c1s &&
                           rpk.load_c == VK_ATTACHMENT_LOAD_OP_CLEAR &&
                           (!ds || (rpk.load_d == VK_ATTACHMENT_LOAD_OP_CLEAR &&
                                    (can_ds_resolve || (rpk.store_d == VK_ATTACHMENT_STORE_OP_DONT_CARE &&
                                                        rpk.store_s == VK_ATTACHMENT_STORE_OP_DONT_CARE)))));
    bool use_msaa = false;
    if (try_msaa) {
        const auto& vk = g_r.dev->vk();
        VkDevice dev = g_r.dev->device();
        const VkFormat need_dfmt = ds ? ds->vk_fmt : VK_FORMAT_UNDEFINED;
        const bool need_c = (g_r.msaa_w != rp_w || g_r.msaa_h != rp_h || g_r.msaa_s != g_r.msaa_samples ||
                             g_r.msaa_cfmt != cs->vk_fmt || !g_r.msaa_c_view);
        const bool need_d = (ds != nullptr) && (need_c || g_r.msaa_dfmt != need_dfmt || !g_r.msaa_d_view);
        if (need_c || need_d) {
            sync_cmd_q();
            vk.device_wait_idle(dev);
            for (auto& kv : g_r.fb_cache) { if (kv.second) vk.destroy_framebuffer(dev, kv.second, nullptr); }
            g_r.fb_cache.clear();
            if (need_c) {
                if (g_r.msaa_c_view) { vk.destroy_image_view(dev, g_r.msaa_c_view, nullptr); g_r.msaa_c_view = VK_NULL_HANDLE; }
                if (g_r.msaa_c_img)  { g_r.dev->layouts().unregister_image(g_r.msaa_c_img); vk.destroy_image(dev, g_r.msaa_c_img, nullptr); g_r.msaa_c_img = VK_NULL_HANDLE; }
                if (g_r.msaa_c_mem)  { vk.free_memory(dev, g_r.msaa_c_mem, nullptr); g_r.msaa_c_mem = VK_NULL_HANDLE; }
            }
            if (need_d) {
                if (g_r.msaa_d_view) { vk.destroy_image_view(dev, g_r.msaa_d_view, nullptr); g_r.msaa_d_view = VK_NULL_HANDLE; }
                if (g_r.msaa_d_img)  { g_r.dev->layouts().unregister_image(g_r.msaa_d_img); vk.destroy_image(dev, g_r.msaa_d_img, nullptr); g_r.msaa_d_img = VK_NULL_HANDLE; }
                if (g_r.msaa_d_mem)  { vk.free_memory(dev, g_r.msaa_d_mem, nullptr); g_r.msaa_d_mem = VK_NULL_HANDLE; }
            }

            bool used_lazy_c = false, used_lazy_d = false;
            auto alloc_transient = [&](VkFormat fmt, VkImageUsageFlags usage, VkImageAspectFlags aspect,
                                       VkImage& out_img, VkDeviceMemory& out_mem, VkImageView& out_view,
                                       bool& out_lazy) -> bool {
                VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
                ici.imageType = VK_IMAGE_TYPE_2D;
                ici.format = fmt;
                ici.extent = {rp_w, rp_h, 1u};
                ici.mipLevels = 1; ici.arrayLayers = 1;
                ici.samples = static_cast<VkSampleCountFlagBits>(g_r.msaa_samples);
                ici.tiling = VK_IMAGE_TILING_OPTIMAL;
                ici.usage = usage | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
                ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                if (vk.create_image(dev, &ici, nullptr, &out_img) != VK_SUCCESS) return false;
                VkMemoryRequirements mr{};
                vk.get_image_mem_reqs(dev, out_img, &mr);
                uint32_t mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits,
                                       VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT);
                if (mt != UINT32_MAX) {
                    out_lazy = true;
                } else {
                    out_lazy = false;
                    mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
                }
                if (mt == UINT32_MAX) return false;
                VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
                mai.allocationSize = mr.size; mai.memoryTypeIndex = mt;
                if (vk.alloc_memory(dev, &mai, nullptr, &out_mem) != VK_SUCCESS) return false;
                if (vk.bind_image_mem(dev, out_img, out_mem, 0) != VK_SUCCESS) return false;
                VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
                vci.image = out_img; vci.viewType = VK_IMAGE_VIEW_TYPE_2D; vci.format = fmt;
                vci.subresourceRange = {aspect, 0, 1, 0, 1};
                return vk.create_image_view(dev, &vci, nullptr, &out_view) == VK_SUCCESS;
            };
            bool ok = true;
            if (need_c) {
                ok = alloc_transient(cs->vk_fmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
                                     g_r.msaa_c_img, g_r.msaa_c_mem, g_r.msaa_c_view, used_lazy_c);
                if (ok) {
                    g_r.msaa_w = rp_w; g_r.msaa_h = rp_h; g_r.msaa_s = g_r.msaa_samples;
                    g_r.msaa_cfmt = cs->vk_fmt;
                }
            }
            if (ok && need_d) {
                const VkImageAspectFlags d_asp = fmt_has_stencil(ds->vk_fmt)
                    ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                    : VK_IMAGE_ASPECT_DEPTH_BIT;
                ok = alloc_transient(ds->vk_fmt, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, d_asp,
                                     g_r.msaa_d_img, g_r.msaa_d_mem, g_r.msaa_d_view, used_lazy_d);
                if (ok) g_r.msaa_dfmt = need_dfmt;
            }
            if (ok && g_r.env.log_fn) {
                char mb[160];
                std::snprintf(mb, sizeof(mb), "ps_vk_msaa: active %ux%u samples=%ux surf=%u bb=%d lazy=%d/%d (c=%d d=%d)",
                              rp_w, rp_h, g_r.msaa_samples, g_r.cur_rt_surf_id[0],
                              int(cs->is_backbuffer), int(used_lazy_c), int(used_lazy_d), int(need_c), int(need_d));
                g_r.env.log_fn(mb);
            }
        }
        use_msaa = (g_r.msaa_c_view != VK_NULL_HANDLE && (!ds || g_r.msaa_d_view != VK_NULL_HANDLE));
    }
    if (use_msaa) {
        rpk.samples = static_cast<uint8_t>(g_r.msaa_samples);
        rpk.store_c = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        rpk.store_d = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        rpk.store_s = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }

    VkRenderPass rp = get_or_create_rp(rpk);
    if (!rp) return false;
    const bool use_d_resolve = (use_msaa && ds && can_ds_resolve);
    VkFramebuffer fb = get_or_create_fb({rp,
                                         use_msaa ? g_r.msaa_c_view : (cs ? cs->view : VK_NULL_HANDLE),
                                         use_msaa ? cs->view : VK_NULL_HANDLE,
                                         c1s ? c1s->view : VK_NULL_HANDLE,
                                         use_msaa ? (ds ? g_r.msaa_d_view : VK_NULL_HANDLE) : (ds ? ds->view : VK_NULL_HANDLE),
                                         use_d_resolve ? ds->view : VK_NULL_HANDLE,
                                         rp_w, rp_h});
    if (!fb) return false;

    VkClearValue cv[5]{};
    uint32_t n_cv = 0;
    const float ca = float((g_r.clear_color_argb >> 24) & 0xFFu) / 255.f;
    const float cr = float((g_r.clear_color_argb >> 16) & 0xFFu) / 255.f;
    const float cg = float((g_r.clear_color_argb >> 8) & 0xFFu) / 255.f;
    const float cb = float(g_r.clear_color_argb & 0xFFu) / 255.f;
    if (cs) {
        if (forced_clear_c) cv[n_cv++].color = {{0.f, 0.f, 0.f, 0.f}};
        else                cv[n_cv++].color = {{cr, cg, cb, ca}};
    }
    if (use_msaa) {
        cv[n_cv++].color = {{0.f, 0.f, 0.f, 0.f}}; /* resolve attachment slot (DONT_CARE) */
    }
    if (c1s) {
        if (forced_clear_c1) cv[n_cv++].color = {{0.f, 0.f, 0.f, 0.f}};
        else                 cv[n_cv++].color = {{cr, cg, cb, ca}};
    }
    if (ds) {
        cv[n_cv++].depthStencil = {
            (forced_clear_d && !g_r.pending_clear_d) ? 1.0f : g_r.clear_z,
            (forced_clear_d && !g_r.pending_clear_s) ? 0u : g_r.clear_stencil
        };
    }
    if (use_d_resolve) {
        cv[n_cv++].depthStencil = {1.0f, 0u}; /* depth resolve attachment slot (DONT_CARE) */
    }

    VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    bi.renderPass = rp;
    bi.framebuffer = fb;
    bi.renderArea = {{0, 0}, {rp_w, rp_h}};
    bi.clearValueCount = n_cv;
    bi.pClearValues = n_cv ? cv : nullptr;

    if (g_r.cmd_q.is_running()) {
        if (g_r.dev->ts_pool() && g_r.dev->vk().cmd_write_timestamp) {
            const uint32_t slot = g_r.dev->frame_slot();
            if (slot < 3u && g_r.ts_meta_cnt[slot] < RouterState::kMaxRpTs) {
                const uint32_t idx = g_r.ts_meta_cnt[slot]++;
                g_r.ts_meta[slot][idx] = {rp_w, rp_h, cs ? cs->d3d_fmt : (c1s ? c1s->d3d_fmt : ds->d3d_fmt), 0u, uint8_t(rpk.load_c), uint8_t(rpk.load_d), 0.0f};
                g_r.ts_active_slot = slot;
                g_r.ts_active_idx = int32_t(idx);
                g_r.cmd_q.enqueue(CmdType::WriteTimestamp,
                                  CmdTimestampPayload{slot * (RouterState::kMaxRpTs * 2u) + idx * 2u,
                                                      uint32_t(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT)});
            } else {
                g_r.ts_active_idx = -1;
            }
        }
        CmdBeginRpPayload bp{};
        bp.render_pass = uint64_t(uintptr_t(rp));
        bp.framebuffer = uint64_t(uintptr_t(fb));
        bp.x = 0; bp.y = 0; bp.w = rp_w; bp.h = rp_h;
        bp.clear_count = n_cv;
        bp.load_c = uint8_t(rpk.load_c);
        bp.load_d = uint8_t(rpk.load_d);
        bp.store_c = uint8_t(rpk.store_c);
        bp.store_d = uint8_t(rpk.store_d);
        for (uint32_t i = 0; i < n_cv && i < 5u; ++i) {
            std::memcpy(bp.clear_bits[i], &cv[i], sizeof(cv[i]));
        }
        g_r.cmd_q.enqueue(CmdType::BeginRenderPass, bp);
    } else {
        if (g_r.dev->ts_pool() && g_r.dev->vk().cmd_write_timestamp) {
            const uint32_t slot = g_r.dev->frame_slot();
            if (slot < 3u && g_r.ts_meta_cnt[slot] < RouterState::kMaxRpTs) {
                const uint32_t idx = g_r.ts_meta_cnt[slot]++;
                g_r.ts_meta[slot][idx] = {rp_w, rp_h, cs ? cs->d3d_fmt : (c1s ? c1s->d3d_fmt : ds->d3d_fmt), 0u, uint8_t(rpk.load_c), uint8_t(rpk.load_d), 0.0f};
                g_r.ts_active_slot = slot;
                g_r.ts_active_idx = int32_t(idx);
                g_r.dev->vk().cmd_write_timestamp(g_r.dev->active_cmd(), VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                                  g_r.dev->ts_pool(), slot * (RouterState::kMaxRpTs * 2u) + idx * 2u);
            } else {
                g_r.ts_active_idx = -1;
            }
        }
        g_r.dev->vk().cmd_begin_render_pass(g_r.dev->active_cmd(), &bi, VK_SUBPASS_CONTENTS_INLINE);
    }
    g_r.in_rp = true;
    g_r.active_rp = rp;
    g_r.active_rp_c_fmt = rpk.c_fmt;
    g_r.active_rp_c1_fmt = rpk.c1_fmt;
    g_r.active_rp_d_fmt = rpk.d_fmt;
    g_r.active_rp_color_cnt = uint8_t((cs ? 1 : 0) + (c1s ? 1 : 0));
    g_r.active_rp_samples = rpk.samples;
    g_r.active_rp_w = rp_w;
    g_r.active_rp_h = rp_h;
    g_r.active_rt_surf[0] = g_r.cur_rt_surf_id[0];
    g_r.active_rt_surf[1] = c1s ? g_r.cur_rt_surf_id[1] : 0u;
    g_r.active_ds_surf = g_r.cur_ds_surf_id;
    g_r.pending_clear_c = false;
    g_r.pending_clear_d = false;
    g_r.pending_clear_s = false;
    if (!g_r.dbg_rp141_done && g_r.dev->is_initialized()) {
        PsVkStats st{};
        g_r.dev->fill_stats(&st);
        if (st.frame_index >= 2300u && cs && cs->w >= 2000u && rpk.load_c == 1u && rpk.load_d == 0u) {
            g_r.cap_rp_ps_active = true;
            g_r.cap_rp_load_c = uint8_t(rpk.load_c);
            g_r.cap_rp_load_d = uint8_t(rpk.load_d);
            g_r.cap_rp_draws = 0u;
            g_r.cap_rp_ps_n = 0u;
        }
    }
    ++g_r.rp_cnt_frame;
    reset_draw_cmd_cache();
    g_r.cpu_rp_us += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - rp_t0).count());
    return true;
}

static bool create_gpu_buffer(uint32_t size, bool is_index, uint32_t d3d_fmt, uint32_t usage, uint32_t* out_obj) {
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    GpuBuffer gb{};
    gb.size = std::max(16u, size);
    gb.is_index = is_index;
    gb.fmt = d3d_fmt;
    gb.usage = usage;
    gb.is_dynamic = (usage & 0x200u) != 0u; /* D3DUSAGE_DYNAMIC */

    const VkBufferUsageFlags b_use = is_index ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (!g_r.dev->alloc().alloc_buffer(vk, dev, gb.size, b_use,
                                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
                                       gb.buf, gb.mem_alloc)) {
        return false;
    }
    gb.coherent = gb.mem_alloc.coherent;
    gb.mapped = gb.mem_alloc.mapped;
    gb.guest_shadow = g_r.env.gh_alloc(gb.size, 0, 16);
    gb.slot_buf[0] = gb.buf;
    gb.slot_alloc[0] = gb.mem_alloc;
    gb.slot_mapped[0] = gb.mapped;
    gb.slot_coherent[0] = gb.coherent;
    gb.slot_gen[0] = 0;

    const uint32_t id = g_r.next_id++;
    auto emp = g_r.bufs.emplace(id, gb);
    reg_buf(id, &emp.first->second);
    *out_obj = make_guest_obj(is_index ? CK_IB : CK_VB, 14, id);
    return *out_obj != 0;
}

static bool create_gpu_surface_standalone(uint32_t w, uint32_t h, uint32_t d3d_fmt, bool is_ds, bool is_bb, uint32_t* out_id, uint32_t* out_obj) {
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    bool fmt_ds = false, sw_dxt = false;
    VkFormat vfmt = d3dfmt_to_vk(d3d_fmt, g_r.dev->caps(), fmt_ds, sw_dxt);
    if (is_ds) fmt_ds = true;

    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = vfmt;
    ici.extent = {std::max(1u, w), std::max(1u, h), 1u};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = fmt_ds
                    ? (VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                       VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                    : (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                       VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    GpuSurface s{};
    s.w = ici.extent.width; s.h = ici.extent.height;
    s.d3d_fmt = d3d_fmt; s.vk_fmt = vfmt;
    s.owns_image = true; s.is_ds = fmt_ds; s.is_backbuffer = is_bb;

    if (!g_r.dev->alloc().alloc_image(vk, dev, ici, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                      s.image, s.mem_alloc)) {
        return false;
    }

    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image = s.image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = vfmt;
    vci.components = d3dfmt_swizzle(d3d_fmt);
    vci.subresourceRange = {
        fmt_ds ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT,
        0, 1, 0, 1
    };
    if (vk.create_image_view(dev, &vci, nullptr, &s.view) != VK_SUCCESS) {
        g_r.dev->alloc().free_image(vk, dev, s.image, s.mem_alloc);
        return false;
    }
    if (fmt_ds) s.bindless_slot = g_r.dev->descriptors().register_bindless_image(vk, dev, 0u, s.view);

    const VkImageAspectFlags s_asp = fmt_ds
        ? (fmt_has_stencil(vfmt) ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) : VK_IMAGE_ASPECT_DEPTH_BIT)
        : VK_IMAGE_ASPECT_COLOR_BIT;
    g_r.dev->layouts().register_image(s.image, s_asp, 1, 1, VK_IMAGE_LAYOUT_UNDEFINED);

    const uint32_t id = g_r.next_id++;
    auto emp = g_r.surfs.emplace(id, s);
    reg_surf(id, &emp.first->second);
    if (out_id) *out_id = id;
    if (out_obj) *out_obj = make_guest_obj(CK_SURF, 17, id);
    return true;
}

static bool create_gpu_texture(uint32_t w, uint32_t h, uint32_t d, uint32_t levels,
                               uint32_t usage, uint32_t d3d_fmt, bool is_cube, bool is_vol,
                               uint32_t* out_obj) {
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    bool is_ds = false, sw_dxt = false;
    VkFormat vfmt = d3dfmt_to_vk(d3d_fmt, g_r.dev->caps(), is_ds, sw_dxt);
    const uint32_t max_dim = std::max({w, h, d, 1u});
    uint32_t mips = levels;
    if (mips == 0) {
        mips = 1;
        for (uint32_t t = max_dim; t > 1; t >>= 1) ++mips;
    }
    const bool is_rt = (usage & 1u) != 0;
    const bool is_depth_use = (usage & 2u) != 0 || is_ds;
    const uint32_t layers = is_cube ? 6u : 1u;

    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = is_vol ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
    ici.format = vfmt;
    ici.extent = {std::max(1u, w), std::max(1u, h), is_vol ? std::max(1u, d) : 1u};
    ici.mipLevels = mips;
    ici.arrayLayers = layers;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (is_rt) ici.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (is_depth_use) ici.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    if (is_cube) ici.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    GpuTexture gt{};
    gt.vk_fmt = vfmt; gt.d3d_fmt = d3d_fmt;
    gt.w = ici.extent.width; gt.h = ici.extent.height; gt.d = ici.extent.depth;
    gt.levels = mips; gt.layers = layers; gt.usage = usage;
    gt.is_cube = is_cube; gt.is_volume = is_vol;
    gt.is_ds = is_depth_use; gt.is_rt = is_rt; gt.is_sw_dxt = sw_dxt;
    gt.bindless_binding = is_cube ? 1u : (is_vol ? 2u : 0u);

    if (!g_r.dev->alloc().alloc_image(vk, dev, ici, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                      gt.image, gt.mem_alloc)) {
        return false;
    }

    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image = gt.image;
    vci.viewType = is_cube ? VK_IMAGE_VIEW_TYPE_CUBE : (is_vol ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D);
    vci.format = vfmt;
    vci.components = d3dfmt_swizzle(d3d_fmt);
    vci.subresourceRange = {
        is_depth_use ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT,
        0, mips, 0, layers
    };
    if (vk.create_image_view(dev, &vci, nullptr, &gt.view) != VK_SUCCESS) {
        g_r.dev->alloc().free_image(vk, dev, gt.image, gt.mem_alloc);
        return false;
    }
    gt.bindless_slot = g_r.dev->descriptors().register_bindless_image(vk, dev, gt.bindless_binding, gt.view);

    const VkImageAspectFlags t_asp = is_depth_use
        ? (fmt_has_stencil(vfmt) ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT) : VK_IMAGE_ASPECT_DEPTH_BIT)
        : VK_IMAGE_ASPECT_COLOR_BIT;
    g_r.dev->layouts().register_image(gt.image, t_asp, mips, layers, VK_IMAGE_LAYOUT_UNDEFINED);

    const uint32_t id = g_r.next_id++;
    auto emp = g_r.texs.emplace(id, std::move(gt));
    reg_tex(id, &emp.first->second);
    if (d3d_fmt == 114u && w >= 2000u && is_rt) {
        g_r.prepass07_tex_id = id;
    }
    ++g_r.dbg_tex_cr;
    *out_obj = make_guest_obj(is_cube ? CK_CUBE : (is_vol ? CK_VOL : CK_TEX2D), 22, id);
    return *out_obj != 0;
}

static bool flush_tex_upload(GpuTexture& gt, uint32_t face, uint32_t level,
                             const uint8_t* bytes, size_t len,
                             const PendingLock* pl = nullptr) {
    if (!bytes || len == 0) return true;
    const uint32_t mw = std::max(1u, gt.w >> level);
    const uint32_t mh = std::max(1u, gt.h >> level);
    std::vector<uint8_t> decoded;
    const uint8_t* src = bytes;
    size_t src_len = len;
    uint32_t off_x = 0, off_y = 0, ext_w = mw, ext_h = mh;
    bool pack_rect = false;
    uint32_t full_pitch = 0, row_bytes = 0, n_rows = 0, col_byte_off = 0, start_row = 0;

    if (gt.is_sw_dxt) {
        decoded.resize(size_t(mw) * mh * 4u);
        if (!StagingUploader::decode_dxt_rgba8(gt.d3d_fmt, mw, mh, bytes, len, decoded.data(), size_t(mw) * 4u)) {
            ++g_r.dbg_tex_fail;
            return false;
        }
        src = decoded.data();
        src_len = decoded.size();
    } else if (pl && pl->has_rect && pl->rx1 > pl->rx0 && pl->ry1 > pl->ry0 &&
               pl->rx1 <= mw && pl->ry1 <= mh) {
        const uint32_t bpp = d3dfmt_bpp(gt.d3d_fmt);
        if (bpp > 0u) {
            off_x = pl->rx0; off_y = pl->ry0;
            ext_w = pl->rx1 - pl->rx0; ext_h = pl->ry1 - pl->ry0;
            full_pitch = pl->pitch;
            row_bytes = ext_w * bpp;
            n_rows = ext_h;
            col_byte_off = off_x * bpp;
            start_row = off_y;
            src_len = size_t(row_bytes) * n_rows;
            pack_rect = true;
        } else if ((pl->rx0 % 4u) == 0u && (pl->ry0 % 4u) == 0u &&
                   (pl->rx1 % 4u) == 0u && (pl->ry1 % 4u) == 0u) {
            const uint32_t bb = (gt.d3d_fmt == 0x31545844u) ? 8u : 16u;
            off_x = pl->rx0; off_y = pl->ry0;
            ext_w = pl->rx1 - pl->rx0; ext_h = pl->ry1 - pl->ry0;
            full_pitch = pl->pitch;
            row_bytes = (ext_w / 4u) * bb;
            n_rows = ext_h / 4u;
            col_byte_off = (off_x / 4u) * bb;
            start_row = off_y / 4u;
            src_len = size_t(row_bytes) * n_rows;
            pack_rect = true;
        }
    }

    if (level == 0 && face == 0 && !pack_rect && src_len >= 4) {
        std::memset(gt.dbg_head, 0, 8);
        std::memcpy(gt.dbg_head, src, std::min<size_t>(src_len, 8));
        gt.dbg_has_head = true;
    }
    ensure_frame_open();
    if (!g_r.frame_open) { ++g_r.dbg_tex_fail; return false; }
    end_active_rp();
    sync_cmd_q();
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    VkCommandBuffer cmd = g_r.dev->active_cmd();
    auto& lt = g_r.dev->layouts();

    /* Allocate staging BEFORE any layout transition in active_cmd (fixes oldLayout-01197!). */
    VkBuffer stage_buf = VK_NULL_HANDLE;
    VkDeviceSize stage_off = 0;
    uint8_t* stage_ptr = nullptr;
    auto r_alloc = g_r.dev->ring().alloc_vb_ib(static_cast<uint32_t>(src_len), 16);
    if (r_alloc.ptr) {
        stage_buf = r_alloc.buffer;
        stage_off = r_alloc.offset;
        stage_ptr = static_cast<uint8_t*>(r_alloc.ptr);
    } else {
        Allocation sa{};
        if (!g_r.dev->alloc().alloc_buffer(vk, dev, src_len, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
                                           stage_buf, sa)) {
            ++g_r.dbg_tex_fail;
            return false;
        }
        stage_ptr = sa.mapped;
        stage_off = 0;
        if (pack_rect) {
            for (uint32_t r = 0; r < n_rows; ++r) {
                std::memcpy(stage_ptr + size_t(r) * row_bytes,
                            src + size_t(start_row + r) * full_pitch + col_byte_off, row_bytes);
            }
        } else {
            std::memcpy(stage_ptr, src, src_len);
        }
        g_r.dev->alloc().flush_range(vk, dev, sa, 0, src_len);
        g_r.dev->alloc().defer_destroy_buffer(stage_buf, sa, g_r.dev->active_frame_serial());
        ++g_r.dbg_oneshot_up;
        stage_ptr = nullptr; /* already copied */
    }
    if (stage_ptr) {
        if (pack_rect) {
            for (uint32_t r = 0; r < n_rows; ++r) {
                std::memcpy(stage_ptr + size_t(r) * row_bytes,
                            src + size_t(start_row + r) * full_pitch + col_byte_off, row_bytes);
            }
        } else {
            std::memcpy(stage_ptr, src, src_len);
        }
    }

    if (lt.has_uniform_layout(gt.image, VK_IMAGE_LAYOUT_UNDEFINED)) {
        /* Transition all mips/layers cleanly so un-uploaded mips are never UNDEFINED. */
        lt.transition_range(vk, cmd, gt.image, VK_IMAGE_ASPECT_COLOR_BIT,
                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                            0, gt.levels, 0, gt.layers);
        gt.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
    lt.transition_range(vk, cmd, gt.image, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        level, 1, face, 1);
    VkBufferImageCopy r{};
    r.bufferOffset = stage_off;
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, face, 1};
    r.imageOffset = {int32_t(off_x), int32_t(off_y), 0};
    r.imageExtent = {ext_w, ext_h, 1};
    vk.cmd_copy_buffer_to_image(cmd, stage_buf, gt.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    lt.transition_range(vk, cmd, gt.image, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        level, 1, face, 1);
    gt.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    ++g_r.dbg_tex_up;
    return true;
}

static bool record_rt_cap(uint32_t slot, const char* name, VkImage src_img, VkImageLayout cur_layout,
                          uint32_t sw, uint32_t sh, uint32_t d3d_fmt, uint32_t tid, uint32_t sid,
                          bool is_ds = false) {
    if (!g_r.cap_frame_active || is_ds || !src_img || slot >= RouterState::kMaxCapSlots) return false;
    if (g_r.cap_slot_done_mask & (1u << slot)) return false;
    const auto& vk = g_r.dev->vk();
    if (!vk.cmd_copy_image_to_buffer || !vk.cmd_blit_image) return false;
    VkDevice dev = g_r.dev->device();
    auto& cs = g_r.caps[slot];
    const uint32_t cw = RouterState::kCapW, ch = RouterState::kCapH;
    const size_t bsz = size_t(cw) * ch * 4u;

    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_B8G8R8A8_UNORM;
    ici.extent = {cw, ch, 1};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vk.create_image(dev, &ici, nullptr, &cs.img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr{};
    vk.get_image_mem_reqs(dev, cs.img, &mr);
    uint32_t mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) { vk.destroy_image(dev, cs.img, nullptr); cs.img = VK_NULL_HANDLE; return false; }
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size; ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &cs.imem) != VK_SUCCESS) {
        vk.destroy_image(dev, cs.img, nullptr); cs.img = VK_NULL_HANDLE; return false;
    }
    vk.bind_image_mem(dev, cs.img, cs.imem, 0);

    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = bsz;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vk.create_buffer(dev, &bci, nullptr, &cs.buf) != VK_SUCCESS) {
        vk.destroy_image(dev, cs.img, nullptr); vk.free_memory(dev, cs.imem, nullptr);
        cs.img = VK_NULL_HANDLE; cs.imem = VK_NULL_HANDLE; return false;
    }
    vk.get_buffer_mem_reqs(dev, cs.buf, &mr);
    mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (mt == UINT32_MAX) {
        vk.destroy_buffer(dev, cs.buf, nullptr); vk.destroy_image(dev, cs.img, nullptr); vk.free_memory(dev, cs.imem, nullptr);
        cs.buf = VK_NULL_HANDLE; cs.img = VK_NULL_HANDLE; cs.imem = VK_NULL_HANDLE; return false;
    }
    ai.allocationSize = mr.size; ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &cs.bmem) != VK_SUCCESS) {
        vk.destroy_buffer(dev, cs.buf, nullptr); vk.destroy_image(dev, cs.img, nullptr); vk.free_memory(dev, cs.imem, nullptr);
        cs.buf = VK_NULL_HANDLE; cs.img = VK_NULL_HANDLE; cs.imem = VK_NULL_HANDLE; return false;
    }
    vk.bind_buffer_mem(dev, cs.buf, cs.bmem, 0);
    if (vk.map_memory(dev, cs.bmem, 0, bsz, 0, &cs.mapped) != VK_SUCCESS) {
        vk.destroy_buffer(dev, cs.buf, nullptr); vk.free_memory(dev, cs.bmem, nullptr);
        vk.destroy_image(dev, cs.img, nullptr); vk.free_memory(dev, cs.imem, nullptr);
        cs = {}; return false;
    }

    std::snprintf(cs.name, sizeof(cs.name), "%s", name);
    cs.src_w = sw; cs.src_h = sh; cs.src_fmt = d3d_fmt; cs.src_tid = tid; cs.src_sid = sid;
    cs.used = true;
    g_r.cap_slot_done_mask |= (1u << slot);

    sync_cmd_q();
    VkCommandBuffer cmd = g_r.dev->active_cmd();
    auto& lt = g_r.dev->layouts();
    const VkImageLayout tracked = lt.get(src_img, 0, 0);
    const VkImageLayout src_cur = (tracked != VK_IMAGE_LAYOUT_UNDEFINED) ? tracked : cur_layout;
    const VkImageLayout orig = (src_cur == VK_IMAGE_LAYOUT_UNDEFINED) ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : src_cur;
    lt.transition_range(vk, cmd, src_img, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
    StagingUploader::transition_image(vk, cmd, cs.img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 1, 0, 1);
    VkImageBlit bl{};
    bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    bl.srcOffsets[1] = {int32_t(std::max(1u, sw)), int32_t(std::max(1u, sh)), 1};
    bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    bl.dstOffsets[1] = {int32_t(cw), int32_t(ch), 1};
    vk.cmd_blit_image(cmd, src_img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      cs.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_LINEAR);
    StagingUploader::transition_image(vk, cmd, cs.img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
    VkBufferImageCopy bic{};
    bic.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    bic.imageExtent = {cw, ch, 1};
    vk.cmd_copy_image_to_buffer(cmd, cs.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, cs.buf, 1, &bic);
    lt.transition_range(vk, cmd, src_img, VK_IMAGE_ASPECT_COLOR_BIT,
                        orig, 0, 1, 0, 1);
    return true;
}

static void flush_rt_caps() {
    if (!g_r.cap_frame_active || !g_r.dev) return;
    sync_cmd_q();
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    vk.device_wait_idle(dev);

    const uint32_t cw = RouterState::kCapW, ch = RouterState::kCapH;
    const uint32_t npix = cw * ch;
    std::vector<uint8_t> rgb(size_t(npix) * 3u);
    std::vector<uint8_t> hist_r(256), hist_g(256), hist_b(256);

    for (uint32_t s = 0; s < RouterState::kMaxCapSlots; ++s) {
        auto& cs = g_r.caps[s];
        if (!cs.used || !cs.mapped) continue;
        const uint8_t* bgra = static_cast<const uint8_t*>(cs.mapped);
        uint32_t hr[256]{}, hg[256]{}, hb[256]{};
        uint64_t sr = 0, sg = 0, sb = 0, sa = 0;
        uint32_t minr = 255, ming = 255, minb = 255, mina = 255;
        uint32_t maxr = 0, maxg = 0, maxb = 0, maxa = 0;
        for (uint32_t i = 0; i < npix; ++i) {
            const uint8_t B = bgra[i * 4u + 0], G = bgra[i * 4u + 1], R = bgra[i * 4u + 2], A = bgra[i * 4u + 3];
            rgb[i * 3u + 0] = R; rgb[i * 3u + 1] = G; rgb[i * 3u + 2] = B;
            ++hr[R]; ++hg[G]; ++hb[B];
            sr += R; sg += G; sb += B; sa += A;
            if (R < minr) minr = R; if (G < ming) ming = G; if (B < minb) minb = B; if (A < mina) mina = A;
            if (R > maxr) maxr = R; if (G > maxg) maxg = G; if (B > maxb) maxb = B; if (A > maxa) maxa = A;
        }
        auto pct = [&](const uint32_t h[256], uint32_t num) -> uint32_t {
            uint64_t target = (uint64_t(npix) * num) / 100u, acc = 0;
            for (uint32_t v = 0; v < 256u; ++v) { acc += h[v]; if (acc >= target) return v; }
            return 255u;
        };
        char fpath[128];
        std::snprintf(fpath, sizeof(fpath), "/sdcard/nfsps/dbg_%s.ppm", cs.name);
        if (FILE* fp = std::fopen(fpath, "wb")) {
            std::fprintf(fp, "P6\n%u %u\n255\n", cw, ch);
            std::fwrite(rgb.data(), 1, rgb.size(), fp);
            std::fclose(fp);
        }
        if (g_r.env.log_fn) {
            char lb[320];
            std::snprintf(lb, sizeof(lb),
                          "ps_vk_cap[%u] %s s=%u t=%u %ux%u f=%u rgb_min=%u/%u/%u p5=%u/%u/%u avg=%.1f/%.1f/%.1f p95=%u/%u/%u max=%u/%u/%u a=%u/%.1f/%u",
                          s, cs.name, cs.src_sid, cs.src_tid, cs.src_w, cs.src_h, cs.src_fmt,
                          minr, ming, minb, pct(hr, 5), pct(hg, 5), pct(hb, 5),
                          double(sr) / npix, double(sg) / npix, double(sb) / npix,
                          pct(hr, 95), pct(hg, 95), pct(hb, 95), maxr, maxg, maxb,
                          mina, double(sa) / npix, maxa);
            g_r.env.log_fn(lb);
        }
        vk.unmap_memory(dev, cs.bmem);
        vk.destroy_buffer(dev, cs.buf, nullptr);
        vk.free_memory(dev, cs.bmem, nullptr);
        vk.destroy_image(dev, cs.img, nullptr);
        vk.free_memory(dev, cs.imem, nullptr);
        cs = {};
    }
    if (g_r.env.log_fn && g_r.cap_wr_n > 0u) {
        char wb[640];
        int off = std::snprintf(wb, sizeof(wb), "ps_vk_cap_wr:");
        for (uint32_t i = 0; i < g_r.cap_wr_n && off < int(sizeof(wb)) - 48; ++i) {
            const auto* e = g_r.dev->resources().get_shader_entry(g_r.cap_wr[i].ps_id);
            off += std::snprintf(wb + off, sizeof(wb) - size_t(off), " [s=%u,t=%u:%s:%u]",
                                 g_r.cap_wr[i].rt_s, g_r.cap_wr[i].rt_t,
                                 e ? e->file_stem : "?", g_r.cap_wr_cnt[i]);
        }
        g_r.env.log_fn(wb);
    }
    g_r.cap_frame_active = false;
    g_r.cap_frame_done = true;
}

static bool issue_draw(uint32_t prim_type, bool indexed, uint32_t start_or_base, uint32_t min_or_count,
                       uint32_t start_idx, uint32_t prim_cnt,
                       const void* up_verts = nullptr, uint32_t up_stride = 0,
                       const void* up_inds = nullptr, bool up_idx32 = false) {
    const auto dr_t0 = (g_r.cfg.pass_ts != 0)
        ? std::chrono::steady_clock::now()
        : std::chrono::steady_clock::time_point{};
    auto& ds = g_r.dev->draw_state();
    const bool depth_only = (ds.ps_id == 0 && ds.ps_null_explicit);
    if (ds.vs_id == 0 || (ds.ps_id == 0 && !depth_only)) return true; /* Skip FVF-only stub cleanly until FVF shaders added */
    const uint16_t ps_fl = depth_only ? 0u : get_ps_flags(ds.ps_id);
    const bool is_vt_std     = (ps_fl & PSF_VT_STD) != 0u;
    const bool is_vt_enh     = (ps_fl & PSF_VT_ENH) != 0u;
    const bool is_comp_smoke = (ps_fl & PSF_COMP_SMOKE) != 0u;
    const bool is_comp_blur  = (ps_fl & PSF_COMP_BLUR) != 0u;
    const bool is_smoke_p0   = (ps_fl & PSF_SMOKE_P0) != 0u;
    const bool is_mb_t76     = (ps_fl & PSF_MB_T76) != 0u;
    if ((g_r.cfg.pp_dbg & 8) && is_comp_smoke) return true;
    if ((g_r.cfg.pp_dbg & 16) && is_comp_blur) return true;
    if ((g_r.cfg.pp_dbg & 32) && is_smoke_p0) return true;

    GpuSurface* cur_rt = find_surf(g_r.cur_rt_surf_id[0]);
    if (!g_r.sh00_dump_done && cur_rt && cur_rt->d3d_fmt == 114u && cur_rt->w >= 1000u && cur_rt->w <= 2048u) {
        g_r.sh00_dump_sid = g_r.cur_rt_surf_id[0];
        g_r.sh00_dump_tid = cur_rt->tex_id;
    }
    /* Skip #07 2400x1080 R32F linear-depth prepass when prepass_opt=1 (smoke/motionblur reuse #08 D24S8) */
    if (g_r.cfg.prepass_opt != 0 && cur_rt && is_prepass_07_rt(*cur_rt)) {
        if (cur_rt->tex_id) g_r.prepass07_tex_id = cur_rt->tex_id;
        ++g_r.sk07_frame;
        return true;
    }

    /* 1-shot guard telemetry for #00 R32F shadow map (no skip in vc145: expects 0 non-shadow draws). */
    if (!depth_only && cur_rt && cur_rt->d3d_fmt == 114u && cur_rt->w >= 1000u && cur_rt->w <= 2048u &&
        (ps_fl & PSF_SHADOW_WRITER) == 0u) {
        static uint32_t s_bad_sh_seen[16]{};
        static uint32_t s_bad_sh_n = 0;
        bool seen = false;
        for (uint32_t i = 0; i < s_bad_sh_n; ++i) {
            if (s_bad_sh_seen[i] == ds.ps_id) { seen = true; break; }
        }
        if (!seen && s_bad_sh_n < 16u) {
            s_bad_sh_seen[s_bad_sh_n++] = ds.ps_id;
            if (g_r.env.log_fn) {
                const auto* pe = g_r.dev->resources().get_shader_entry(ds.ps_id);
                uint32_t ac10ac = mem_ok(0xac10acu) ? mr32(0xac10acu) : 0u;
                uint32_t ac10b0 = mem_ok(0xac10b0u) ? mr32(0xac10b0u) : 0u;
                uint32_t ac10c0 = mem_ok(0xac10c0u) ? uint32_t(g_r.env.guest_mem[0xac10c0u]) : 0u;
                char sb[160];
                std::snprintf(sb, sizeof(sb), "sh00_bad_ps: ps=%s ac10ac=0x%x ac10b0=0x%x ac10c0=%u",
                              pe ? pe->file_stem : "?", ac10ac, ac10b0, ac10c0);
                g_r.env.log_fn(sb);
            }
        }
    }

    /* Ensure any sampled RT/DS/texture is in SHADER_READ_ONLY_OPTIMAL before opening the RP. */
    const bool redir_d_ps = (g_r.cfg.prepass_opt != 0) && g_r.prepass07_tex_id &&
                            g_r.main_ds_surf_id && ((ps_fl & PSF_DEPTH_READER) != 0u);
    GpuSurface* cur_rt1 = g_r.cur_rt_surf_id[1] ? find_surf(g_r.cur_rt_surf_id[1]) : nullptr;
    GpuSurface* cur_ds = find_surf(g_r.cur_ds_surf_id);
    const uint32_t cur_rt_tex = cur_rt ? cur_rt->tex_id : 0u;
    const uint32_t cur_rt1_tex = cur_rt1 ? cur_rt1->tex_id : 0u;
    const uint32_t cur_ds_tex = cur_ds ? cur_ds->tex_id : 0u;
    GpuSurface* main_ds = redir_d_ps ? find_surf(g_r.main_ds_surf_id) : nullptr;
    GpuTexture* resolved_tex[8]{};
    bool resolved_is_main_ds[8]{};
    uint8_t selffb_mask = 0;
    auto& lt = g_r.dev->layouts();
    for (uint32_t i = 0; i < 8; ++i) {
        if ((ds.samp_used_mask & (1u << i)) == 0) continue;
        uint32_t tobj = g_r.bound_tex_obj[i];
        if (!tobj || !mem_ok(tobj + 4)) continue;
        uint32_t tid = mr32(tobj + 4);
        if (redir_d_ps && tid == g_r.prepass07_tex_id && main_ds && main_ds->image) {
            if (g_r.main_ds_surf_id != g_r.cur_ds_surf_id) {
                resolved_is_main_ds[i] = true;
                fg_ds_mark_sampled(g_r.main_ds_surf_id);
                if (lt.get(main_ds->image, main_ds->level, main_ds->face) != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
                    ensure_frame_open();
                    if (!g_r.frame_open) return false;
                    end_active_rp();
                    tr_layout(main_ds->image,
                              fmt_has_stencil(main_ds->vk_fmt)
                                  ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                                  : VK_IMAGE_ASPECT_DEPTH_BIT,
                              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                              main_ds->level, 1, main_ds->face, 1);
                    main_ds->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                }
                continue;
            }
            /* main_ds is bound as active DS attachment -> fall through to selffb dummy! */
            selffb_mask |= uint8_t(1u << i);
            if (g_r.env.log_fn && g_r.dbg_selffb_log < 8u) {
                ++g_r.dbg_selffb_log;
                const auto* pse = g_r.dev->resources().get_shader_entry(ds.ps_id);
                char sb[160];
                std::snprintf(sb, sizeof(sb), "ps_vk_selffb#%u ps=%s s%u main_ds==cur_ds=%u (dummy)",
                              g_r.dbg_selffb_log, pse ? pse->file_stem : "?", i, g_r.cur_ds_surf_id);
                g_r.env.log_fn(sb);
            }
            continue;
        }
        if ((cur_rt_tex && tid == cur_rt_tex) || (cur_rt1_tex && tid == cur_rt1_tex) || (cur_ds_tex && tid == cur_ds_tex)) {
            selffb_mask |= uint8_t(1u << i);
            if (g_r.env.log_fn && g_r.dbg_selffb_log < 8u) {
                ++g_r.dbg_selffb_log;
                const auto* pse = g_r.dev->resources().get_shader_entry(ds.ps_id);
                char sb[160];
                std::snprintf(sb, sizeof(sb), "ps_vk_selffb#%u ps=%s s%u tid=%u cur_rt=%u cur_ds=%u (dummy)",
                              g_r.dbg_selffb_log, pse ? pse->file_stem : "?", i, tid, cur_rt_tex, cur_ds_tex);
                g_r.env.log_fn(sb);
            }
            continue;
        }
        GpuTexture* tx = find_tex(tid);
        resolved_tex[i] = tx;
        if (tx) {
            const bool fast_sro = (!tx->is_rt && !tx->is_ds &&
                                   tx->layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            const bool need_tr = fast_sro
                ? false
                : !lt.has_uniform_layout(tx->image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            if (need_tr) {
                ensure_frame_open();
                if (!g_r.frame_open) return false;
                end_active_rp();
                VkImageAspectFlags asp = tx->is_ds
                    ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                    : VK_IMAGE_ASPECT_COLOR_BIT;
                tr_layout(tx->image,
                          asp, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                          0, tx->levels, 0, tx->layers);
                tx->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            }
        }
    }

    if ((g_r.cfg.pp_dbg & 1) && (is_vt_std || is_vt_enh)) {
        uint32_t tobj0 = g_r.bound_tex_obj[0];
        auto crt = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
        if (tobj0 && mem_ok(tobj0 + 4) && crt != g_r.surfs.end() && crt->second.image) {
            auto tit0 = g_r.texs.find(mr32(tobj0 + 4));
            if (tit0 != g_r.texs.end() && tit0->second.image) {
                ensure_frame_open();
                if (g_r.frame_open) {
                    end_active_rp();
                    sync_cmd_q();
                    const auto& vk = g_r.dev->vk();
                    VkCommandBuffer cmd = g_r.dev->active_cmd();
                    lt.transition_range(vk, cmd, tit0->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
                    lt.transition_range(vk, cmd, crt->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, crt->second.level, 1, crt->second.face, 1);
                    VkImageBlit bl{};
                    bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                    bl.srcOffsets[1] = {int32_t(tit0->second.w), int32_t(tit0->second.h), 1};
                    bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, crt->second.level, crt->second.face, 1};
                    bl.dstOffsets[1] = {int32_t(crt->second.w), int32_t(crt->second.h), 1};
                    vk.cmd_blit_image(cmd, tit0->second.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                      crt->second.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_LINEAR);
                    lt.transition_range(vk, cmd, tit0->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 1, 0, 1);
                    lt.transition_range(vk, cmd, crt->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, crt->second.level, 1, crt->second.face, 1);
                    tit0->second.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                    crt->second.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                    return true;
                }
            }
        }
    }

    if (g_r.cap_frame_active) {
        if (is_comp_smoke) {
            ensure_frame_open();
            if (g_r.frame_open) {
                end_active_rp();
                auto crt = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
                if (crt != g_r.surfs.end()) {
                    VkImageLayout cl = crt->second.layout;
                    if (crt->second.tex_id) { auto t = g_r.texs.find(crt->second.tex_id); if (t != g_r.texs.end()) cl = t->second.layout; }
                    record_rt_cap(0, "00_scene_pre_smoke", crt->second.image, cl,
                                  crt->second.w, crt->second.h, crt->second.d3d_fmt, crt->second.tex_id, g_r.cur_rt_surf_id[0], crt->second.is_ds);
                }
                if (g_r.bound_tex_obj[1] && mem_ok(g_r.bound_tex_obj[1] + 4)) {
                    uint32_t t1 = mr32(g_r.bound_tex_obj[1] + 4);
                    auto ti = g_r.texs.find(t1);
                    if (ti != g_r.texs.end()) {
                        record_rt_cap(1, "01_smoke_s1", ti->second.image, ti->second.layout,
                                      ti->second.w, ti->second.h, ti->second.d3d_fmt, t1, 0, ti->second.is_ds);
                    }
                }
            }
        } else if (is_vt_std || is_vt_enh) {
            ensure_frame_open();
            if (g_r.frame_open) {
                end_active_rp();
                for (uint32_t si = 0; si < 2u; ++si) {
                    if (g_r.bound_tex_obj[si] && mem_ok(g_r.bound_tex_obj[si] + 4)) {
                        uint32_t t = mr32(g_r.bound_tex_obj[si] + 4);
                        auto ti = g_r.texs.find(t);
                        if (ti != g_r.texs.end()) {
                            record_rt_cap(si == 0 ? 2u : 4u, si == 0 ? "02_vt_s0_scene" : "04_vt_s1_bloom",
                                          ti->second.image, ti->second.layout,
                                          ti->second.w, ti->second.h, ti->second.d3d_fmt, t, 0, ti->second.is_ds);
                        }
                    }
                }
            }
        } else if (is_mb_t76) {
            ensure_frame_open();
            if (g_r.frame_open) {
                end_active_rp();
                if (g_r.bound_tex_obj[0] && mem_ok(g_r.bound_tex_obj[0] + 4)) {
                    uint32_t t = mr32(g_r.bound_tex_obj[0] + 4);
                    auto ti = g_r.texs.find(t);
                    if (ti != g_r.texs.end()) {
                        record_rt_cap(3, "03_mb_s0_t76", ti->second.image, ti->second.layout,
                                      ti->second.w, ti->second.h, ti->second.d3d_fmt, t, 0, ti->second.is_ds);
                    }
                }
            }
        }
    }

    if (!ensure_active_rp()) return false;

    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    VkCommandBuffer cmd = g_r.dev->active_cmd();

    const bool want_at = !depth_only && (g_r.cfg.vk_alpha_test != 0) && (ds.alpha_test_enable != 0);
    VkShaderModule vs_mod = g_r.dev->resources().get_or_load_shader_by_id(vk, dev, ds.vs_id, false);
    VkShaderModule ps_mod = depth_only
        ? VK_NULL_HANDLE
        : g_r.dev->resources().get_or_load_shader_by_id(vk, dev, ds.ps_id, !want_at);
    if (!vs_mod || (!depth_only && !ps_mod)) return false;

    ds.pipe_key.render_pass_id = PipelineCache::make_rp_compat_id(g_r.active_rp_c_fmt, g_r.active_rp_d_fmt, g_r.active_rp_c1_fmt);
    ds.pipe_key.subpass = 0;
    ds.pipe_key.color_att_cnt = g_r.active_rp_color_cnt;
    if (g_r.active_rp_color_cnt >= 2u) ++g_r.dbg_mrt_draws;
    ds.pipe_key.vtx_layout_id = g_r.bound_vdecl_id;
    ds.pipe_key.stride0 = uint16_t(up_verts ? up_stride : g_r.streams[0].stride);
    ds.pipe_key.prim_topology = uint8_t(prim_type);
    ds.pipe_key.alpha_test_en = want_at ? 1u : 0u;
    ds.pipe_key.sample_count = g_r.active_rp_samples;
    if (depth_only) ds.pipe_key.ps_id = 0u;

    VkPipeline pipe = VK_NULL_HANDLE;
    if (g_r.last_pipe_valid && g_r.last_pipe_rp == g_r.active_rp && g_r.last_pipe_key == ds.pipe_key) {
        pipe = g_r.last_pipe;
    } else {
        pipe = g_r.dev->pipelines().get_or_create(
            vk, dev, g_r.dev->descriptors().pipeline_layout(), g_r.active_rp, vs_mod, ps_mod, ds.pipe_key);
        if (!pipe) return false;
        g_r.last_pipe_rp = g_r.active_rp;
        g_r.last_pipe_key = ds.pipe_key;
        g_r.last_pipe = pipe;
        g_r.last_pipe_valid = true;
    }

    const bool use_q = g_r.cmd_q.is_running();
    if (pipe != g_r.bound_pipe) {
        if (use_q) g_r.cmd_q.enqueue(CmdType::BindPipeline, CmdBindPipePayload{uint64_t(uintptr_t(pipe))});
        else vk.cmd_bind_pipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        g_r.bound_pipe = pipe;
    }
    if (!g_r.bound_vp_valid || std::memcmp(&g_r.bound_vp, &g_r.vp, sizeof(VkViewport)) != 0) {
        if (use_q) g_r.cmd_q.enqueue(CmdType::SetViewport, CmdViewportPayload{g_r.vp.x, g_r.vp.y, g_r.vp.width, g_r.vp.height, g_r.vp.minDepth, g_r.vp.maxDepth});
        else vk.cmd_set_viewport(cmd, 0, 1, &g_r.vp);
        g_r.bound_vp = g_r.vp;
        g_r.bound_vp_valid = true;
    }
    VkRect2D sc = g_r.scissor_en ? g_r.scissor : VkRect2D{{0, 0}, {g_r.active_rp_w, g_r.active_rp_h}};
    if (!g_r.bound_sc_valid || std::memcmp(&g_r.bound_sc, &sc, sizeof(VkRect2D)) != 0) {
        if (use_q) g_r.cmd_q.enqueue(CmdType::SetScissor, CmdScissorPayload{sc.offset.x, sc.offset.y, sc.extent.width, sc.extent.height});
        else vk.cmd_set_scissor(cmd, 0, 1, &sc);
        g_r.bound_sc = sc;
        g_r.bound_sc_valid = true;
    }
    if (!g_r.bound_stref_valid || g_r.bound_stref != ds.stencil_ref) {
        if (use_q) g_r.cmd_q.enqueue(CmdType::SetStencilRef, CmdU32Payload{ds.stencil_ref});
        else vk.cmd_set_stencil_ref(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, ds.stencil_ref);
        g_r.bound_stref = ds.stencil_ref;
        g_r.bound_stref_valid = true;
    }
    if ((!g_r.bound_bc_valid || g_r.bound_bc_val != ds.blend_factor_argb) && vk.cmd_set_blend_constants) {
        const uint32_t bf = ds.blend_factor_argb;
        const float bc[4] = {
            float((bf >> 16) & 0xFFu) / 255.f,
            float((bf >> 8) & 0xFFu) / 255.f,
            float(bf & 0xFFu) / 255.f,
            float((bf >> 24) & 0xFFu) / 255.f,
        };
        if (use_q) g_r.cmd_q.enqueue(CmdType::SetBlendConstants, CmdBlendConstPayload{{bc[0], bc[1], bc[2], bc[3]}});
        else vk.cmd_set_blend_constants(cmd, bc);
        g_r.bound_bc_val = bf;
        g_r.bound_bc_valid = true;
    }
    if (g_r.cfg.vk_dyn_db != 0 && vk.cmd_set_depth_bias) {
        const float db_scale = (g_r.active_rp_d_fmt == VK_FORMAT_D24_UNORM_S8_UINT) ? 16777215.0f : 1.0f;
        const float db_const = ds.depth_bias * db_scale;
        const float db_slope = ds.slope_scale_depth_bias;
        if (!g_r.bound_db_valid || g_r.bound_db_const != db_const || g_r.bound_db_slope != db_slope) {
            if (use_q) g_r.cmd_q.enqueue(CmdType::SetDepthBias, CmdDepthBiasPayload{db_const, 0.0f, db_slope});
            else vk.cmd_set_depth_bias(cmd, db_const, 0.0f, db_slope);
            g_r.bound_db_const = db_const;
            g_r.bound_db_slope = db_slope;
            g_r.bound_db_valid = true;
        }
    }

    /* Exact SPIR-V std140 UBO size from ShaderIndexEntry::c_regs + dirty-range reuse */
    const auto* vs_e = g_r.dev->resources().get_shader_entry(ds.vs_id);
    const auto* ps_e = g_r.dev->resources().get_shader_entry(ds.ps_id);
    const uint32_t vs_regs = vs_e ? std::clamp<uint32_t>(vs_e->c_regs, 1u, 256u) : 256u;
    const uint32_t ps_regs = ps_e ? std::clamp<uint32_t>(ps_e->c_regs, 1u, 256u) : 256u;
    const uint32_t vs_sz = vs_regs * 16u;
    const uint32_t ps_sz = ps_regs * 16u;

    auto ubo_hash_fn = [](const void* data, uint32_t sz) -> uint64_t {
        uint64_t h = 14695981039346656037ull ^ sz;
        const uint64_t* q = static_cast<const uint64_t*>(data);
        const uint32_t nq = sz >> 3u;
        for (uint32_t i = 0; i < nq; ++i) { h ^= q[i]; h *= 1099511628211ull; }
        return h;
    };
    auto ubo_get_or_upload = [&](const void* src, uint32_t sz, VkBuffer& out_buf, uint32_t& out_off) -> bool {
        const uint64_t h = ubo_hash_fn(src, sz);
        auto& e = g_r.ubo_dedup_[h & (RouterState::kUboDedupSize - 1u)];
        if (e.valid && e.hash == h && e.sz == sz && e.ptr && std::memcmp(e.ptr, src, sz) == 0) {
            out_buf = e.buf;
            out_off = e.off;
            ++g_r.ubo_reuse_frame;
            ++g_r.ubo_dedup_hits_frame;
            ++g_r.dbg_ubo_reuse;
            return true;
        }
        auto alloc = g_r.dev->ring().alloc_ubo(sz);
        if (!alloc.ptr) { ++g_r.dbg_ubo_fail; return false; }
        std::memcpy(alloc.ptr, src, sz);
        ++g_r.ubo_uploads_frame;
        out_buf = alloc.buffer;
        out_off = uint32_t(alloc.offset);
        e.hash = h;
        e.buf = alloc.buffer;
        e.ptr = static_cast<const uint8_t*>(alloc.ptr);
        e.off = out_off;
        e.sz = sz;
        e.valid = true;
        return true;
    };

    VkBuffer ubo_buf = VK_NULL_HANDLE;
    uint32_t vs_ubo_off = 0, ps_ubo_off = 0;
    if (g_r.last_vs_ubo_buf && vs_sz <= g_r.last_vs_ubo_sz && !is_c_range_dirty(ds.vs_dirty_mask, vs_regs)) {
        ubo_buf = g_r.last_vs_ubo_buf;
        vs_ubo_off = g_r.last_vs_ubo_off;
        ++g_r.ubo_reuse_frame;
        ++g_r.dbg_ubo_reuse;
    } else {
        if (!ubo_get_or_upload(ds.vs_const, vs_sz, ubo_buf, vs_ubo_off)) return false;
        clear_c_range_dirty(ds.vs_dirty_mask, vs_regs);
        g_r.last_vs_ubo_buf = ubo_buf;
        g_r.last_vs_ubo_off = vs_ubo_off;
        g_r.last_vs_ubo_sz = vs_sz;
    }
    const bool patch_vt_c = !depth_only && ((g_r.cfg.pp_dbg & 6) != 0) && (is_vt_std || is_vt_enh);
    if (depth_only) {
        ps_ubo_off = vs_ubo_off;
    } else if (!patch_vt_c && g_r.last_ps_ubo_buf && ps_sz <= g_r.last_ps_ubo_sz && !is_c_range_dirty(ds.ps_dirty_mask, ps_regs)) {
        ps_ubo_off = g_r.last_ps_ubo_off;
        ++g_r.ubo_reuse_frame;
        ++g_r.dbg_ubo_reuse;
    } else if (patch_vt_c) {
        auto ubo_ps = g_r.dev->ring().alloc_ubo(ps_sz);
        if (!ubo_ps.ptr) { ++g_r.dbg_ubo_fail; return false; }
        ++g_r.ubo_uploads_frame;
        float tmp_c[16 * 4]{};
        const uint32_t ncpy = std::min<uint32_t>(ps_sz, sizeof(tmp_c));
        std::memcpy(tmp_c, ds.ps_const, ncpy);
        if (g_r.cfg.pp_dbg & 2) {
            const uint32_t bi = is_vt_enh ? 7u : 6u;
            if (bi < ps_regs) tmp_c[bi * 4u + 0u] = 0.0f;
        }
        if (g_r.cfg.pp_dbg & 4) {
            if (4u < ps_regs) tmp_c[4u * 4u + 3u] = 0.0f;
        }
        std::memcpy(ubo_ps.ptr, tmp_c, ncpy);
        if (ps_sz > ncpy) std::memcpy(static_cast<uint8_t*>(ubo_ps.ptr) + ncpy,
                                      reinterpret_cast<const uint8_t*>(ds.ps_const) + ncpy, ps_sz - ncpy);
        ubo_buf = ubo_ps.buffer;
        ps_ubo_off = uint32_t(ubo_ps.offset);
        g_r.last_ps_ubo_buf = VK_NULL_HANDLE;
        g_r.last_ps_ubo_sz = 0;
    } else {
        if (!ubo_get_or_upload(ds.ps_const, ps_sz, ubo_buf, ps_ubo_off)) return false;
        clear_c_range_dirty(ds.ps_dirty_mask, ps_regs);
        g_r.last_ps_ubo_buf = ubo_buf;
        g_r.last_ps_ubo_off = ps_ubo_off;
        g_r.last_ps_ubo_sz = ps_sz;
    }

    uint32_t tex_slots[8]{};
    uint32_t samp_slots[8]{};
    VkImageView tex_views[8]{};
    VkSampler samplers[8]{};
    const VkImageView d2_view = g_r.dev->resources().dummy_2d().view;
    const VkSampler d_samp = g_r.dev->resources().shadow_sampler();
    for (uint32_t i = 0; i < 8; ++i) {
        if ((ds.samp_used_mask & (1u << i)) == 0) continue;
        tex_views[i] = d2_view;
        samplers[i] = d_samp;
        bool has_tex_obj = false;
        if (resolved_is_main_ds[i] && main_ds && main_ds->view) {
            tex_slots[i] = main_ds->bindless_slot;
            tex_views[i] = main_ds->view;
            has_tex_obj = true;
        } else if (!(selffb_mask & (1u << i))) {
            GpuTexture* tx = resolved_tex[i];
            if (tx) {
                const uint32_t exp_b = ps_e ? ((uint32_t(ps_e->sampler_types) >> (i * 2u)) & 3u) : 0u;
                const uint32_t max_slot = (exp_b == 1u) ? DescriptorSystem::kMaxTexCube
                                        : (exp_b == 2u) ? DescriptorSystem::kMaxTex3d
                                                        : DescriptorSystem::kMaxTex2d;
                if (tx->bindless_binding == exp_b && tx->bindless_slot < max_slot) {
                    tex_slots[i] = tx->bindless_slot;
                    tex_views[i] = tx->view ? tx->view : d2_view;
                    has_tex_obj = true;
                } else {
                    tex_slots[i] = 0u;
                    tex_views[i] = (exp_b == 1u) ? g_r.dev->resources().dummy_cube().view
                                 : (exp_b == 2u) ? g_r.dev->resources().dummy_volume().view
                                                 : d2_view;
                }
                if (__builtin_expect(tx->is_ds, 0) && cur_ds && cur_ds->tex_id == mr32(g_r.bound_tex_obj[i] + 4)) {
                    fg_ds_mark_sampled(g_r.cur_ds_surf_id);
                }
                if (tx->d3d_fmt == 114u && !ds.samp_is_shadow[i] &&
                    g_r.env.log_fn && g_r.dbg_r32_nosh_log < 4u) {
                    ++g_r.dbg_r32_nosh_log;
                    char r32b[160];
                    std::snprintf(r32b, sizeof(r32b), "ps_vk_r32_nosh#%u ps=%s s%u tid=%u %ux%u",
                                  g_r.dbg_r32_nosh_log, ps_e ? ps_e->file_stem : "?", i,
                                  mr32(g_r.bound_tex_obj[i] + 4), tx->w, tx->h);
                    g_r.env.log_fn(r32b);
                }
            }
        }
        if (i == 0) {
            if (has_tex_obj) ++g_r.dbg_draws_tex0;
            else {
                ++g_r.dbg_draws_dummy0;
                if (g_r.dbg_d0_log < 4u && g_r.env.log_fn) {
                    ++g_r.dbg_d0_log;
                    char d0b[160];
                    std::snprintf(d0b, sizeof(d0b), "ps_vk_d0#%u vs=%u ps=%u bt=0x%x mask=%x idx_mask=%x",
                                  g_r.dbg_d0_log, ds.vs_id, ds.ps_id,
                                  g_r.bound_tex_obj[0], ds.samp_used_mask,
                                  ps_e ? ps_e->sampler_mask : 0u);
                    g_r.env.log_fn(d0b);
                }
            }
        }
        SamplerKey sk = g_r.bound_samp[i];
        sk.is_shadow = ds.samp_is_shadow[i];
        if (g_r.last_sk_valid[i] && g_r.last_sk[i] == sk) {
            samp_slots[i] = g_r.last_samp_slot[i];
            samplers[i] = g_r.last_samp[i];
        } else {
            samp_slots[i] = g_r.dev->descriptors().get_or_create_sampler(vk, dev, sk, &samplers[i]);
            if (!samplers[i]) samplers[i] = d_samp;
            g_r.last_sk[i] = sk;
            g_r.last_samp[i] = samplers[i];
            g_r.last_samp_slot[i] = samp_slots[i];
            g_r.last_sk_valid[i] = true;
        }
    }

    const uint32_t alpha_cfg = g_r.cfg.vk_alpha_test
        ? ((ds.alpha_test_enable ? 1u : 0u) |
           ((uint32_t(ds.alpha_func) & 15u) << 1u) |
           (uint32_t(ds.alpha_ref) << 8u))
        : 0u;
    if (!g_r.dev->descriptors().bind_for_draw(
            vk, dev, cmd, g_r.dev->frame_slot(),
            ubo_buf, vs_ubo_off, vs_sz,
            ps_ubo_off, ps_sz,
            tex_slots, samp_slots, tex_views, samplers, ds.samp_used_mask, alpha_cfg,
            use_q ? &g_r.cmd_q : nullptr)) {
        return false;
    }

    uint32_t vcnt = prim_cnt * 3u;
    if (prim_type == 5 || prim_type == 6) vcnt = prim_cnt + 2u; /* TRIANGLESTRIP / TRIANGLEFAN */
    else if (prim_type == 3) vcnt = prim_cnt + 1u; /* LINESTRIP */
    else if (prim_type == 2) vcnt = prim_cnt * 2u; /* LINELIST */
    else if (prim_type == 1) vcnt = prim_cnt; /* POINTLIST */

    if (up_verts && up_stride > 0) {
        const uint32_t vbytes = std::max(1u, min_or_count) * up_stride;
        auto va = g_r.dev->ring().alloc_vb_ib(vbytes, 16);
        if (!va.ptr) return false;
        std::memcpy(va.ptr, up_verts, vbytes);
        if (use_q) g_r.cmd_q.enqueue(CmdType::BindVertexBuffer, CmdBindVbPayload{0u, 0u, uint64_t(uintptr_t(va.buffer)), uint64_t(va.offset)});
        else vk.cmd_bind_vertex_buffers(cmd, 0, 1, &va.buffer, &va.offset);
        g_r.bound_vb_buf[0] = va.buffer;
        g_r.bound_vb_off[0] = va.offset;
        if (indexed && up_inds) {
            const uint32_t ibytes = vcnt * (up_idx32 ? 4u : 2u);
            auto ia = g_r.dev->ring().alloc_vb_ib(ibytes, 16);
            if (!ia.ptr) return false;
            std::memcpy(ia.ptr, up_inds, ibytes);
            const VkIndexType it = up_idx32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
            if (use_q) g_r.cmd_q.enqueue(CmdType::BindIndexBuffer, CmdBindIbPayload{uint64_t(uintptr_t(ia.buffer)), uint64_t(ia.offset), uint32_t(it), 0u});
            else vk.cmd_bind_index_buffer(cmd, ia.buffer, ia.offset, it);
            g_r.bound_ib_buf = ia.buffer;
            g_r.bound_ib_off = ia.offset;
            g_r.bound_ib_type = it;
            if (use_q) g_r.cmd_q.enqueue(CmdType::DrawIndexed, CmdDrawIndexedPayload{vcnt, 1u, 0u, 0, 0u, 0u});
            else vk.cmd_draw_indexed(cmd, vcnt, 1, 0, 0, 0);
        } else {
            if (use_q) g_r.cmd_q.enqueue(CmdType::Draw, CmdDrawPayload{vcnt, 1u, 0u, 0u});
            else vk.cmd_draw(cmd, vcnt, 1, 0, 0);
        }
    } else {
        auto ensure_slot_buf = [&](GpuBuffer* b, uint32_t slot) -> bool {
            if (b->slot_buf[slot] && b->slot_mapped[slot]) return true;
            const VkBufferUsageFlags b_use = b->is_index ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
            if (!g_r.dev->alloc().alloc_buffer(vk, dev, b->size, b_use,
                                               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
                                               b->slot_buf[slot], b->slot_alloc[slot])) {
                return false;
            }
            b->slot_mapped[slot] = b->slot_alloc[slot].mapped;
            b->slot_coherent[slot] = b->slot_alloc[slot].coherent;
            return b->slot_mapped[slot] != nullptr;
        };

        auto resolve_buf = [&](GpuBuffer* b, VkBuffer& out_buf, VkDeviceSize& out_off) {
            if (b->is_dynamic && b->guest_shadow) {
                const uint64_t cur_f = g_r.cur_frame_idx;
                const uint32_t slot = g_r.dev->frame_slot() % 3u;
                /* If already updated & drawn earlier in THIS exact frame, allocate a fresh slice
                 * so we don't overwrite vertices used by earlier draws in the same command buffer. */
                if (b->dyn_frame == cur_f && b->dyn_gen == b->cpu_gen && b->dyn_buf) {
                    out_buf = b->dyn_buf;
                    out_off = b->dyn_off;
                    b->ever_drawn = true;
                    return;
                }
                const bool noow_in_place = b->slot_all_noow[slot] &&
                                           !b->slot_need_full[slot] &&
                                           b->dirty_hi[slot] > b->dirty_lo[slot] &&
                                           b->dirty_hi[slot] <= b->size;
                if (!noow_in_place && b->slot_frame[slot] == cur_f && b->slot_gen[slot] != b->cpu_gen) {
                    /* Safe ring-slice path: never mutate a GPU buffer in-place while earlier
                     * draws in the same command buffer reference it. */
                    if (b->size <= (4u * 1024u * 1024u)) {
                        auto ra = g_r.dev->ring().alloc_vb_ib(b->size, 16);
                        if (ra.ptr) {
                            std::memcpy(ra.ptr, g_r.env.guest_mem + b->guest_shadow, b->size);
                            b->dyn_buf = ra.buffer;
                            b->dyn_off = ra.offset;
                            b->dyn_frame = cur_f;
                            b->dyn_gen = b->cpu_gen;
                            b->slot_need_full[slot] = true;
                            b->dirty_lo[slot] = UINT32_MAX;
                            b->dirty_hi[slot] = 0;
                            b->slot_all_noow[slot] = true;
                            out_buf = b->dyn_buf;
                            out_off = b->dyn_off;
                            b->ever_drawn = true;
                            return;
                        }
                    }
                    /* > 4 MB (or ring exhausted): transient buffer deferred until frame fence signals. */
                    const VkBufferUsageFlags b_use = b->is_index ? VK_BUFFER_USAGE_INDEX_BUFFER_BIT : VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
                    VkBuffer tb = VK_NULL_HANDLE;
                    Allocation ta{};
                    if (g_r.dev->alloc().alloc_buffer(vk, dev, b->size, b_use,
                                                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, tb, ta)) {
                        std::memcpy(ta.mapped, g_r.env.guest_mem + b->guest_shadow, b->size);
                        g_r.dev->alloc().flush_range(vk, dev, ta, 0, b->size);
                        g_r.dev->alloc().defer_destroy_buffer(tb, ta, g_r.dev->active_frame_serial());
                        b->dyn_buf = tb;
                        b->dyn_off = 0;
                        b->dyn_frame = cur_f;
                        b->dyn_gen = b->cpu_gen;
                        b->slot_need_full[slot] = true;
                        b->dirty_lo[slot] = UINT32_MAX;
                        b->dirty_hi[slot] = 0;
                        b->slot_all_noow[slot] = true;
                        out_buf = tb;
                        out_off = 0;
                        b->ever_drawn = true;
                        return;
                    }
                }
                /* Normal path: copy ONLY THIS SLOT's accumulated dirty range (or full if needed). */
                if (ensure_slot_buf(b, slot)) {
                    if (b->slot_gen[slot] != b->cpu_gen) {
                        const bool partial = (b->slot_gen[slot] != UINT64_MAX &&
                                              !b->slot_need_full[slot] &&
                                              b->dirty_hi[slot] > b->dirty_lo[slot] &&
                                              b->dirty_hi[slot] <= b->size);
                        const uint32_t dlo = partial ? b->dirty_lo[slot] : 0u;
                        const uint32_t dsz = partial ? (b->dirty_hi[slot] - dlo) : b->size;
                        std::memcpy(b->slot_mapped[slot] + dlo, g_r.env.guest_mem + b->guest_shadow + dlo, dsz);
                        g_r.dev->alloc().flush_range(vk, dev, b->slot_alloc[slot], dlo, dsz);
                        b->slot_gen[slot] = b->cpu_gen;
                        b->slot_frame[slot] = cur_f;
                        b->dirty_lo[slot] = UINT32_MAX;
                        b->dirty_hi[slot] = 0;
                        b->slot_need_full[slot] = false;
                        b->slot_all_noow[slot] = true;
                    }
                    b->dyn_buf = VK_NULL_HANDLE;
                    out_buf = b->slot_buf[slot];
                    out_off = 0;
                    b->ever_drawn = true;
                    return;
                }
            }
            out_buf = b->buf;
            out_off = 0;
            b->ever_drawn = true;
        };

        const VertexLayoutInfo* vl = g_r.dev->pipelines().get_vertex_layout(g_r.bound_vdecl_id);
        uint32_t stream_mask = 1u;
        if (vl && !vl->bindings.empty()) {
            stream_mask = 0u;
            for (const auto& bd : vl->bindings) {
                if (bd.binding < 4u) stream_mask |= (1u << bd.binding);
            }
            if (stream_mask == 0u) stream_mask = 1u;
        }
        for (uint32_t s = 0; s < 4u; ++s) {
            if ((stream_mask & (1u << s)) == 0u) continue;
            GpuBuffer* vb = find_buf(g_r.streams[s].vb_id);
            if (!vb) return false;
            VkBuffer vb_vk = VK_NULL_HANDLE;
            VkDeviceSize vb_base = 0;
            resolve_buf(vb, vb_vk, vb_base);
            const VkDeviceSize off = vb_base + g_r.streams[s].offset;
            if (vb_vk != g_r.bound_vb_buf[s] || off != g_r.bound_vb_off[s]) {
                if (use_q) g_r.cmd_q.enqueue(CmdType::BindVertexBuffer, CmdBindVbPayload{s, 0u, uint64_t(uintptr_t(vb_vk)), uint64_t(off)});
                else vk.cmd_bind_vertex_buffers(cmd, s, 1, &vb_vk, &off);
                g_r.bound_vb_buf[s] = vb_vk;
                g_r.bound_vb_off[s] = off;
            }
        }
        if (indexed) {
            GpuBuffer* ib = find_buf(g_r.bound_ib_id);
            if (!ib) return false;
            VkBuffer ib_vk = VK_NULL_HANDLE;
            VkDeviceSize ib_off = 0;
            resolve_buf(ib, ib_vk, ib_off);
            const VkIndexType it = (ib->fmt == 102u) ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
            if (ib_vk != g_r.bound_ib_buf || ib_off != g_r.bound_ib_off || it != g_r.bound_ib_type) {
                if (use_q) g_r.cmd_q.enqueue(CmdType::BindIndexBuffer, CmdBindIbPayload{uint64_t(uintptr_t(ib_vk)), uint64_t(ib_off), uint32_t(it), 0u});
                else vk.cmd_bind_index_buffer(cmd, ib_vk, ib_off, it);
                g_r.bound_ib_buf = ib_vk;
                g_r.bound_ib_off = ib_off;
                g_r.bound_ib_type = it;
            }
            if (use_q) g_r.cmd_q.enqueue(CmdType::DrawIndexed, CmdDrawIndexedPayload{vcnt, 1u, start_idx, int32_t(start_or_base), 0u, 0u});
            else vk.cmd_draw_indexed(cmd, vcnt, 1, start_idx, int32_t(start_or_base), 0);
        } else {
            if (use_q) g_r.cmd_q.enqueue(CmdType::Draw, CmdDrawPayload{vcnt, 1u, start_or_base, 0u});
            else vk.cmd_draw(cmd, vcnt, 1, start_or_base, 0);
        }
    }
    ++g_r.draw_calls_frame;
    if (use_q && (g_r.draw_calls_frame & 63u) == 0u) {
        g_r.cmd_q.commit();
    }
    if (g_r.cap_frame_active) {
        if (cur_rt_tex == 78u || cur_rt_tex == 76u || cur_rt_tex == 25u || cur_rt_tex == 7u ||
            g_r.cur_rt_surf_id[0] == 1u || g_r.cur_rt_surf_id[0] == 3u) {
            bool found = false;
            for (uint32_t k = 0; k < g_r.cap_wr_n; ++k) {
                if (g_r.cap_wr[k].rt_s == g_r.cur_rt_surf_id[0] && g_r.cap_wr[k].rt_t == cur_rt_tex &&
                    g_r.cap_wr[k].ps_id == ds.ps_id) {
                    ++g_r.cap_wr_cnt[k];
                    found = true;
                    break;
                }
            }
            if (!found && g_r.cap_wr_n < 32u) {
                g_r.cap_wr[g_r.cap_wr_n] = {g_r.cur_rt_surf_id[0], cur_rt_tex, ds.ps_id};
                g_r.cap_wr_cnt[g_r.cap_wr_n] = 1u;
                ++g_r.cap_wr_n;
            }
        }
        if (is_vt_std || is_vt_enh) {
            end_active_rp();
            auto crt = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
            if (crt != g_r.surfs.end()) {
                record_rt_cap(5, "05_backbuf_post_vt", crt->second.image, crt->second.layout,
                              crt->second.w, crt->second.h, crt->second.d3d_fmt, crt->second.tex_id, g_r.cur_rt_surf_id[0], crt->second.is_ds);
            }
        }
    }
    if (g_r.cap_rp_ps_active) {
        ++g_r.cap_rp_draws;
        bool found = false;
        for (uint32_t k = 0; k < g_r.cap_rp_ps_n; ++k) {
            if (g_r.cap_rp_ps_id[k] == ds.ps_id) { ++g_r.cap_rp_ps_cnt[k]; found = true; break; }
        }
        if (!found && g_r.cap_rp_ps_n < 16u) {
            g_r.cap_rp_ps_id[g_r.cap_rp_ps_n] = ds.ps_id;
            g_r.cap_rp_ps_cnt[g_r.cap_rp_ps_n] = 1u;
            ++g_r.cap_rp_ps_n;
        }
    }
    if (g_r.ts_active_idx >= 0) ++g_r.ts_meta[g_r.ts_active_slot][g_r.ts_active_idx].draws;
    if (g_r.cfg.pass_ts != 0) {
        g_r.cpu_draw_us += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - dr_t0).count());
    }
    return true;
}

static void destroy_overlay_gpu() {
    if (!g_r.dev) { g_r.ovl = {}; return; }
    const auto& vk = g_r.dev->vk();
    VkDevice d = g_r.dev->device();
    if (!d) { g_r.ovl = {}; return; }
    for (auto& s : g_r.ovl.fbs) {
        if (s.fb) vk.destroy_framebuffer(d, s.fb, nullptr);
    }
    if (g_r.ovl.present_pipe) vk.destroy_pipeline(d, g_r.ovl.present_pipe, nullptr);
    if (g_r.ovl.pipe) vk.destroy_pipeline(d, g_r.ovl.pipe, nullptr);
    if (g_r.ovl.rp) vk.destroy_render_pass(d, g_r.ovl.rp, nullptr);
    if (g_r.ovl.present_pipe_layout) vk.destroy_pipeline_layout(d, g_r.ovl.present_pipe_layout, nullptr);
    if (g_r.ovl.pipe_layout) vk.destroy_pipeline_layout(d, g_r.ovl.pipe_layout, nullptr);
    if (g_r.ovl.dpool) vk.destroy_desc_pool(d, g_r.ovl.dpool, nullptr);
    if (g_r.ovl.dsl) vk.destroy_desc_set_layout(d, g_r.ovl.dsl, nullptr);
    if (g_r.ovl.sampler) vk.destroy_sampler(d, g_r.ovl.sampler, nullptr);
    if (g_r.ovl.atlas_view) vk.destroy_image_view(d, g_r.ovl.atlas_view, nullptr);
    if (g_r.ovl.atlas_img) {
        g_r.dev->layouts().unregister_image(g_r.ovl.atlas_img);
        vk.destroy_image(d, g_r.ovl.atlas_img, nullptr);
    }
    if (g_r.ovl.atlas_mem) vk.free_memory(d, g_r.ovl.atlas_mem, nullptr);
    g_r.ovl = {};
}

static void destroy_overlay_swap_fbs() {
    if (!g_r.dev) return;
    const auto& vk = g_r.dev->vk();
    VkDevice d = g_r.dev->device();
    if (!d) return;
    for (auto& s : g_r.ovl.fbs) {
        if (s.fb) vk.destroy_framebuffer(d, s.fb, nullptr);
        s = {};
    }
}

static bool ensure_overlay_gpu() {
    const VkFormat sw_fmt = g_r.dev->swap_format();
    if (g_r.ovl.ready && g_r.ovl.rp_fmt == sw_fmt) return true;
    if (g_r.ovl.failed) return false;
    if (g_r.ovl.ready && g_r.ovl.rp_fmt != sw_fmt) destroy_overlay_gpu();

    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    auto& o = g_r.ovl;
    constexpr uint32_t kAW = TOUCH_ICON_SIZE * TOUCH_ICON_COUNT; /* 128 * 17 = 2176 */
    constexpr uint32_t kAH = TOUCH_ICON_SIZE * 2 + 4;            /* 260 (+4 white rows for FPS quads) */

    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_B8G8R8A8_UNORM;
    ici.extent = {kAW, kAH, 1};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vk.create_image(dev, &ici, nullptr, &o.atlas_img) != VK_SUCCESS) { o.failed = true; return false; }
    g_r.dev->layouts().register_image(o.atlas_img, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1, VK_IMAGE_LAYOUT_UNDEFINED);

    VkMemoryRequirements mr{};
    vk.get_image_mem_reqs(dev, o.atlas_img, &mr);
    uint32_t mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) { destroy_overlay_gpu(); o.failed = true; return false; }
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &o.atlas_mem) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }
    vk.bind_image_mem(dev, o.atlas_img, o.atlas_mem, 0);

    std::vector<uint32_t> px(size_t(kAW) * kAH, 0xFFFFFFFFu);
    for (int st = 0; st < 2; ++st) {
        for (int y = 0; y < TOUCH_ICON_SIZE; ++y) {
            uint32_t* dst = px.data() + size_t(st * TOUCH_ICON_SIZE + y) * kAW;
            for (int i = 0; i < TOUCH_ICON_COUNT; ++i) {
                for (int x = 0; x < TOUCH_ICON_SIZE; ++x) {
                    uint32_t p = g_touch_icon_argb[i][st][y * TOUCH_ICON_SIZE + x];
                    if (st == 0) {
                        uint32_t a = (p >> 24) & 0xFFu;
                        if (a > 0u) { a = std::min<uint32_t>(255u, a * 2u); p = (p & 0x00FFFFFFu) | (a << 24); }
                    }
                    dst[i * TOUCH_ICON_SIZE + x] = p;
                }
            }
        }
    }
    const size_t nbytes = px.size() * sizeof(uint32_t);
    auto stg = g_r.dev->ring().alloc_vb_ib(static_cast<uint32_t>(nbytes), 16);
    if (!stg.ptr) { destroy_overlay_gpu(); o.failed = true; return false; }
    std::memcpy(stg.ptr, px.data(), nbytes);
    sync_cmd_q();
    VkCommandBuffer cmd = g_r.dev->active_cmd();
    StagingUploader::transition_image(vk, cmd, o.atlas_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 1, 0, 1);
    VkBufferImageCopy reg{};
    reg.bufferOffset = stg.offset;
    reg.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    reg.imageExtent = {kAW, kAH, 1};
    vk.cmd_copy_buffer_to_image(cmd, stg.buffer, o.atlas_img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);
    StagingUploader::transition_image(vk, cmd, o.atlas_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 1, 0, 1);

    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image = o.atlas_img; vci.viewType = VK_IMAGE_VIEW_TYPE_2D; vci.format = VK_FORMAT_B8G8R8A8_UNORM;
    vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (vk.create_image_view(dev, &vci, nullptr, &o.atlas_view) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sci.magFilter = VK_FILTER_LINEAR; sci.minFilter = VK_FILTER_LINEAR;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (vk.create_sampler(dev, &sci, nullptr, &o.sampler) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkDescriptorSetLayoutBinding b{};
    b.binding = 0; b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    b.descriptorCount = 1; b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dlci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dlci.bindingCount = 1; dlci.pBindings = &b;
    if (vk.create_desc_set_layout(dev, &dlci, nullptr, &o.dsl) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2};
    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpci.maxSets = 2; dpci.poolSizeCount = 1; dpci.pPoolSizes = &ps;
    if (vk.create_desc_pool(dev, &dpci, nullptr, &o.dpool) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkDescriptorSetLayout dsls[2] = {o.dsl, o.dsl};
    VkDescriptorSet dsets[2]{};
    VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dsai.descriptorPool = o.dpool; dsai.descriptorSetCount = 2; dsai.pSetLayouts = dsls;
    if (vk.alloc_desc_sets(dev, &dsai, dsets) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }
    o.dset = dsets[0];
    o.bb_dset = dsets[1];
    o.bb_view_cached = VK_NULL_HANDLE;

    VkDescriptorImageInfo dii{o.sampler, o.atlas_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = o.dset; w.dstBinding = 0; w.descriptorCount = 1;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &dii;
    vk.update_desc_sets(dev, 1, &w, 0, nullptr);

    VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    plci.setLayoutCount = 1; plci.pSetLayouts = &o.dsl;
    if (vk.create_pipeline_layout(dev, &plci, nullptr, &o.pipe_layout) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkPushConstantRange pcr{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(uint32_t)};
    VkPipelineLayoutCreateInfo pplci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pplci.setLayoutCount = 1; pplci.pSetLayouts = &o.dsl;
    pplci.pushConstantRangeCount = 1; pplci.pPushConstantRanges = &pcr;
    if (vk.create_pipeline_layout(dev, &pplci, nullptr, &o.present_pipe_layout) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkAttachmentDescription att{};
    att.format = sw_fmt; att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference cref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sp{};
    sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sp.colorAttachmentCount = 1; sp.pColorAttachments = &cref;
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.srcAccessMask = 0;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rpci.attachmentCount = 1; rpci.pAttachments = &att;
    rpci.subpassCount = 1; rpci.pSubpasses = &sp;
    rpci.dependencyCount = 1; rpci.pDependencies = &dep;
    if (vk.create_render_pass(dev, &rpci, nullptr, &o.rp) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    VkShaderModule vm = VK_NULL_HANDLE, fm = VK_NULL_HANDLE;
    VkShaderModuleCreateInfo smci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smci.codeSize = sizeof(kOverlayVertSpv); smci.pCode = kOverlayVertSpv;
    if (vk.create_shader_module(dev, &smci, nullptr, &vm) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }
    smci.codeSize = sizeof(kOverlayFragSpv); smci.pCode = kOverlayFragSpv;
    if (vk.create_shader_module(dev, &smci, nullptr, &fm) != VK_SUCCESS) {
        vk.destroy_shader_module(dev, vm, nullptr); destroy_overlay_gpu(); o.failed = true; return false;
    }
    VkPipelineShaderStageCreateInfo stgs[2]{};
    stgs[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stgs[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stgs[0].module = vm; stgs[0].pName = "main";
    stgs[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stgs[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stgs[1].module = fm; stgs[1].pName = "main";

    VkVertexInputBindingDescription vb{0, sizeof(OverlayVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[3]{
        {0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
        {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
        {2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16},
    };
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &vb;
    vi.vertexAttributeDescriptionCount = 3; vi.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = 1; vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.blendEnable = VK_TRUE;
    cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    cba.colorBlendOp = VK_BLEND_OP_ADD;
    cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    cba.alphaBlendOp = VK_BLEND_OP_ADD;
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1; cb.pAttachments = &cba;
    const VkDynamicState dyn_s[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dyn.dynamicStateCount = 2; dyn.pDynamicStates = dyn_s;

    VkGraphicsPipelineCreateInfo gpci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gpci.stageCount = 2; gpci.pStages = stgs;
    gpci.pVertexInputState = &vi; gpci.pInputAssemblyState = &ia;
    gpci.pViewportState = &vp; gpci.pRasterizationState = &rs;
    gpci.pMultisampleState = &ms; gpci.pColorBlendState = &cb;
    gpci.pDynamicState = &dyn; gpci.layout = o.pipe_layout; gpci.renderPass = o.rp;
    VkResult res = vk.create_graphics_pipelines(dev, VK_NULL_HANDLE, 1, &gpci, nullptr, &o.pipe);
    vk.destroy_shader_module(dev, vm, nullptr);
    vk.destroy_shader_module(dev, fm, nullptr);
    if (res != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    /* Fullscreen present_rot pipeline (3-vertex triangle, 4B VS push constant xform, no blend) */
    VkShaderModule pvm = VK_NULL_HANDLE, pfm = VK_NULL_HANDLE;
    smci.codeSize = sizeof(kPresentRotVertSpv); smci.pCode = kPresentRotVertSpv;
    if (vk.create_shader_module(dev, &smci, nullptr, &pvm) != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }
    smci.codeSize = sizeof(kPresentRotFragSpv); smci.pCode = kPresentRotFragSpv;
    if (vk.create_shader_module(dev, &smci, nullptr, &pfm) != VK_SUCCESS) {
        vk.destroy_shader_module(dev, pvm, nullptr); destroy_overlay_gpu(); o.failed = true; return false;
    }
    VkPipelineShaderStageCreateInfo pstgs[2]{};
    pstgs[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pstgs[0].stage = VK_SHADER_STAGE_VERTEX_BIT; pstgs[0].module = pvm; pstgs[0].pName = "main";
    pstgs[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pstgs[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; pstgs[1].module = pfm; pstgs[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo pvi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineColorBlendAttachmentState pcba{};
    pcba.blendEnable = VK_FALSE;
    pcba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo pcb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    pcb.attachmentCount = 1; pcb.pAttachments = &pcba;
    gpci.pStages = pstgs;
    gpci.pVertexInputState = &pvi;
    gpci.pColorBlendState = &pcb;
    gpci.layout = o.present_pipe_layout;
    res = vk.create_graphics_pipelines(dev, VK_NULL_HANDLE, 1, &gpci, nullptr, &o.present_pipe);
    vk.destroy_shader_module(dev, pvm, nullptr);
    vk.destroy_shader_module(dev, pfm, nullptr);
    if (res != VK_SUCCESS) { destroy_overlay_gpu(); o.failed = true; return false; }

    o.rp_fmt = sw_fmt;
    o.ready = true;
    return true;
}

static float read_soc_temp_c() {
    float best_mc = 0.0f;
    char path[64], buf[32];
    for (int z = 0; z < 24; ++z) {
        std::snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/temp", z);
        FILE* f = std::fopen(path, "r");
        if (!f) continue;
        if (std::fgets(buf, sizeof(buf), f)) {
            int val = std::atoi(buf);
            if (val > 15000 && val < 120000 && float(val) > best_mc) best_mc = float(val);
        }
        std::fclose(f);
    }
    return best_mc * 0.001f;
}

static bool draw_present_and_overlay(const GpuSurface* bb, VkImage swap_img, uint32_t sw_w, uint32_t sw_h) {
    using clock = std::chrono::steady_clock;
    static auto s_last = clock::now();
    static uint32_t s_fc = 0;
    ++s_fc;
    const auto now = clock::now();
    const double el = std::chrono::duration<double>(now - s_last).count();
    if (el >= 1.0) {
        g_r.fps_est = static_cast<uint32_t>(s_fc / el + 0.5);
        g_r.hud_gpu_ms = g_r.ts_last_gpu_ms;
        g_r.hud_cpu_ms = float(double(g_r.cpu_draw_last + g_r.cpu_rp_last + g_r.cpu_pres_last) * 1e-3);
        g_r.hud_temp_c = read_soc_temp_c();
        if (g_r.env.log_fn) {
            char fb[160];
            std::snprintf(fb, sizeof(fb), "ps_vk_fps: %.1f (frames=%u draws=%u pipes=%u df=%u G=%.1f C=%.1f T=%.0f)",
                          s_fc / el, s_fc, g_r.draw_calls_frame,
                          g_r.dev->pipelines().pipeline_count(),
                          g_r.dev->descriptors().desc_fail_count(),
                          g_r.hud_gpu_ms, g_r.hud_cpu_ms, g_r.hud_temp_c);
            g_r.env.log_fn(fb);
        }
        s_fc = 0;
        s_last = now;
    }

    VkImageView sw_view = g_r.dev->active_swap_view();
    if (!bb || !bb->image || !bb->view || !sw_view || !sw_w || !sw_h || !ensure_overlay_gpu()) return false;

    sync_cmd_q();
    const auto& vk = g_r.dev->vk();
    VkDevice dev = g_r.dev->device();
    VkCommandBuffer cmd = g_r.dev->active_cmd();
    auto& o = g_r.ovl;
    const PresentTransform pt = g_r.dev->swap_transform();
    const VkExtent2D log_ext = g_r.dev->logical_extent();
    const uint32_t log_w = log_ext.width ? log_ext.width : sw_w;
    const uint32_t log_h = log_ext.height ? log_ext.height : sw_h;

    if (o.bb_view_cached != bb->view) {
        if (o.bb_view_cached != VK_NULL_HANDLE) { sync_cmd_q(); vk.device_wait_idle(dev); }
        VkDescriptorImageInfo dii{o.sampler, bb->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = o.bb_dset; w.dstBinding = 0; w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &dii;
        vk.update_desc_sets(dev, 1, &w, 0, nullptr);
        o.bb_view_cached = bb->view;
    }

    OverlayGpu::FbSlot* slot = nullptr;
    for (auto& s : o.fbs) { if (s.view == sw_view && s.w == sw_w && s.h == sw_h) { slot = &s; break; } }
    if (!slot) {
        const uint32_t idx = g_r.dev->swap_image_index() & 7u;
        slot = &o.fbs[idx];
        if (slot->fb) {
            sync_cmd_q();
            vk.device_wait_idle(dev);
            vk.destroy_framebuffer(dev, slot->fb, nullptr);
            slot->fb = VK_NULL_HANDLE;
        }
        VkFramebufferCreateInfo fci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fci.renderPass = o.rp; fci.attachmentCount = 1; fci.pAttachments = &sw_view;
        fci.width = sw_w; fci.height = sw_h; fci.layers = 1;
        if (vk.create_framebuffer(dev, &fci, nullptr, &slot->fb) != VK_SUCCESS) return false;
        slot->view = sw_view; slot->w = sw_w; slot->h = sw_h;
    }

    static const uint8_t kDigits[10][5] = {
        {0b111,0b101,0b101,0b101,0b111}, {0b010,0b110,0b010,0b010,0b111},
        {0b111,0b001,0b111,0b100,0b111}, {0b111,0b001,0b111,0b001,0b111},
        {0b101,0b101,0b111,0b001,0b001}, {0b111,0b100,0b111,0b001,0b111},
        {0b111,0b100,0b111,0b101,0b111}, {0b111,0b001,0b001,0b001,0b001},
        {0b111,0b101,0b111,0b101,0b111}, {0b111,0b101,0b111,0b001,0b111},
    };
    static const uint8_t kGlyphs[15][5] = {
        {0b111,0b101,0b101,0b101,0b111}, {0b010,0b110,0b010,0b010,0b111},
        {0b111,0b001,0b111,0b100,0b111}, {0b111,0b001,0b111,0b001,0b111},
        {0b101,0b101,0b111,0b001,0b001}, {0b111,0b100,0b111,0b001,0b111},
        {0b111,0b100,0b111,0b101,0b111}, {0b111,0b001,0b001,0b001,0b001},
        {0b111,0b101,0b111,0b101,0b111}, {0b111,0b101,0b111,0b001,0b111},
        {0b111,0b100,0b101,0b101,0b111}, /* G */
        {0b111,0b100,0b100,0b100,0b111}, /* C */
        {0b000,0b010,0b000,0b010,0b000}, /* : */
        {0b000,0b000,0b000,0b000,0b010}, /* . */
        {0b000,0b000,0b000,0b000,0b000}, /* space */
    };
    static OverlayVertex verts[512 * 6];
    uint32_t nq = 0;
    const float inv_w = 2.0f / float(log_w);
    const float inv_h = 2.0f / float(log_h);
    auto push_q = [&](float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32_t abgr) {
        if (nq >= 512u) return;
        const float nx0 = x0 * inv_w - 1.0f, nx1 = x1 * inv_w - 1.0f;
        const float ny0 = y0 * inv_h - 1.0f, ny1 = y1 * inv_h - 1.0f;
        float rx00, ry00, rx10, ry10, rx01, ry01, rx11, ry11;
        present_transform_apply_ndc(pt, nx0, ny0, rx00, ry00);
        present_transform_apply_ndc(pt, nx1, ny0, rx10, ry10);
        present_transform_apply_ndc(pt, nx0, ny1, rx01, ry01);
        present_transform_apply_ndc(pt, nx1, ny1, rx11, ry11);
        OverlayVertex* q = &verts[nq * 6u];
        q[0] = {rx00, ry00, u0, v0, abgr}; q[1] = {rx10, ry10, u1, v0, abgr}; q[2] = {rx01, ry01, u0, v1, abgr};
        q[3] = {rx10, ry10, u1, v0, abgr}; q[4] = {rx11, ry11, u1, v1, abgr}; q[5] = {rx01, ry01, u0, v1, abgr};
        ++nq;
    };

    /* Read show_fps & hud_abs=fps once per launch / on frame 0 */
    static int s_fps_cfg_loaded = 0;
    static int s_show_fps = 1;
    static float s_fps_cx = 0.915f, s_fps_cy = 0.095f;
    if (!s_fps_cfg_loaded) {
        s_fps_cfg_loaded = 1;
        if (FILE* f = std::fopen("/storage/emulated/0/nfsps/rt_cfg.txt", "r")) {
            char ln[128]; int v = 1;
            while (std::fgets(ln, sizeof(ln), f)) {
                if (std::sscanf(ln, "show_fps=%d", &v) == 1) s_show_fps = v ? 1 : 0;
            }
            std::fclose(f);
        }
        if (FILE* f = std::fopen("/storage/emulated/0/nfsps/touch_layout.cfg", "r")) {
            char ln[160]; int cx_i = 0, cy_i = 0;
            while (std::fgets(ln, sizeof(ln), f)) {
                if (std::sscanf(ln, "hud_abs=fps,%d,%d", &cx_i, &cy_i) == 2) {
                    if (cx_i < 200) cx_i = 200; if (cx_i > 9800) cx_i = 9800;
                    if (cy_i < 200) cy_i = 200; if (cy_i > 9800) cy_i = 9800;
                    s_fps_cx = float(cx_i) / 10000.0f;
                    s_fps_cy = float(cy_i) / 10000.0f;
                }
            }
            std::fclose(f);
        }
    }

    /* Authentic NFS ProStreet FPS plaque (sharp #0A0A0A matte box + #C2D100 lime accent border, movable & toggleable) */
    const float wu = 0.5f, wv = 258.0f / 260.0f;
    if (s_show_fps) {
        const uint32_t fv = std::min<uint32_t>(g_r.fps_est, 999u);
        int digs[3], nd = 0;
        if (fv >= 100u) digs[nd++] = int(fv / 100u);
        if (fv >= 10u) digs[nd++] = int((fv / 10u) % 10u);
        digs[nd++] = int(fv % 10u);

        char l2[32];
        const int tn = (g_r.hud_temp_c > 1.0f)
            ? std::snprintf(l2, sizeof(l2), "G:%.1f C:%.1f %.0fC", g_r.hud_gpu_ms, g_r.hud_cpu_ms, g_r.hud_temp_c)
            : std::snprintf(l2, sizeof(l2), "G:%.1f C:%.1f", g_r.hud_gpu_ms, g_r.hud_cpu_ms);

        const int sc = std::max(4, int(log_h) / 105);   /* ~1.5x bigger crisp digits */
        const int sc2 = std::max(2, sc / 3);
        const int pad = sc * 2;
        const int bw = std::max(2, int(log_h) / 360);   /* crisp ProStreet border */
        const int accent_w = std::max(4, sc);           /* thick lime-yellow left stripe */

        const int digits_w = nd * 4 * sc - sc;
        const int sub_w = (tn > 0 ? tn : 0) * 4 * sc2 - sc2;
        const int totW = std::max(digits_w, sub_w) + pad * 2 + accent_w + bw;
        const int sub_h = (tn > 0) ? (5 * sc2 + sc2 * 2) : 0;
        const int totH = 5 * sc + pad * 2 + sub_h + bw * 2;

        int fx0 = int(s_fps_cx * float(log_w)) - totW / 2;
        int fy0 = int(s_fps_cy * float(log_h)) - totH / 2;
        if (fx0 < bw) fx0 = bw;
        if (fy0 < bw) fy0 = bw;
        if (fx0 + totW > int(log_w) - bw) fx0 = int(log_w) - totW - bw;
        if (fy0 + totH > int(log_h) - bw) fy0 = int(log_h) - totH - bw;

        const uint32_t c_bg     = 0xEE0A0A0Au; /* matte #0A0A0A */
        const uint32_t c_sub_bg = 0xFF141614u;
        const uint32_t c_lime   = 0xFF00D1C2u; /* #C2D100 in ABGR */
        const uint32_t fg = (fv >= 45u) ? c_lime : ((fv >= 25u) ? 0xFF28DCFFu : 0xFF4040FFu);

        /* Outer #C2D100 border + #0A0A0A body + left accent bar */
        push_q(float(fx0 - bw), float(fy0 - bw), float(fx0 + totW + bw), float(fy0 + totH + bw), wu, wv, wu, wv, 0xFF0A0A0Au);
        push_q(float(fx0), float(fy0), float(fx0 + totW), float(fy0 + totH), wu, wv, wu, wv, c_bg);
        push_q(float(fx0), float(fy0), float(fx0 + accent_w), float(fy0 + totH), wu, wv, wu, wv, fg);
        /* Top thin lime bar */
        push_q(float(fx0 + accent_w), float(fy0), float(fx0 + totW), float(fy0 + bw), wu, wv, wu, wv, c_lime);
        /* Bottom sub-strip background */
        if (tn > 0) {
            push_q(float(fx0 + accent_w), float(fy0 + totH - sub_h), float(fx0 + totW), float(fy0 + totH), wu, wv, wu, wv, c_sub_bg);
        }

        const int content_x = fx0 + accent_w + (totW - accent_w - digits_w) / 2;
        const int content_y = fy0 + pad;
        for (int i = 0; i < nd; ++i) {
            const int dx = content_x + i * 4 * sc;
            for (int r = 0; r < 5; ++r) {
                for (int c = 0; c < 3; ++c) {
                    if ((kDigits[digs[i]][r] >> (2 - c)) & 1) {
                        push_q(float(dx + c * sc), float(content_y + r * sc),
                               float(dx + (c + 1) * sc), float(content_y + (r + 1) * sc), wu, wv, wu, wv, fg);
                    }
                }
            }
        }
        if (tn > 0) {
            const uint32_t fg2 = (g_r.hud_temp_c >= 80.0f) ? 0xFF4040FFu
                               : ((g_r.hud_temp_c >= 68.0f) ? 0xFF28A0FFu : 0xFFE3E4E1u);
            const int sx0 = fx0 + accent_w + (totW - accent_w - sub_w) / 2;
            const int sy0 = fy0 + totH - sub_h + sc2;
            for (int i = 0; i < tn; ++i) {
                const char ch = l2[i];
                int gi = 14;
                if (ch >= '0' && ch <= '9') gi = ch - '0';
                else if (ch == 'G') gi = 10;
                else if (ch == 'C') gi = 11;
                else if (ch == ':') gi = 12;
                else if (ch == '.') gi = 13;
                if (gi == 14) continue;
                const int dx = sx0 + i * 4 * sc2;
                for (int r = 0; r < 5; ++r) {
                    const uint8_t row = kGlyphs[gi][r];
                    for (int c = 0; c < 3; ++c) {
                        if ((row >> (2 - c)) & 1) {
                            push_q(float(dx + c * sc2), float(sy0 + r * sc2),
                                   float(dx + (c + 1) * sc2), float(sy0 + (r + 1) * sc2), wu, wv, wu, wv, fg2);
                        }
                    }
                }
            }
        }
    }

    /* Circular & gate touch icons from touch_icons.h (logical landscape coords) */
    if (g_r.env.touch_set_bb && g_r.env.touch_get_ui) {
        g_r.env.touch_set_bb(int(log_w), int(log_h));
        PsVkTouchBtn btns[20]{};
        const int nb = g_r.env.touch_get_ui(btns, 20);
        const float du = 1.0f / float(TOUCH_ICON_COUNT);
        for (int i = 0; i < nb && i < 20; ++i) {
            const auto& b = btns[i];
            int ico = b.icon_id;
            if (ico < 0 || ico >= TOUCH_ICON_COUNT) ico = i % TOUCH_ICON_COUNT;
            const float u0 = float(ico) * du + 0.5f / float(TOUCH_ICON_SIZE * TOUCH_ICON_COUNT);
            const float u1 = float(ico + 1) * du - 0.5f / float(TOUCH_ICON_SIZE * TOUCH_ICON_COUNT);
            const float v0 = (b.pressed ? 128.5f : 0.5f) / 260.0f;
            const float v1 = (b.pressed ? 255.5f : 127.5f) / 260.0f;
            push_q(b.x0 * float(log_w), b.y0 * float(log_h), b.x1 * float(log_w), b.y1 * float(log_h),
                   u0, v0, u1, v1, 0xFFFFFFFFu);
        }
    }

    g_r.dev->layouts().transition_range(vk, cmd, bb->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 1, 0, 1);
    VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    bi.renderPass = o.rp; bi.framebuffer = slot->fb;
    bi.renderArea = {{0, 0}, {sw_w, sw_h}};
    vk.cmd_begin_render_pass(cmd, &bi, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vport{0.f, 0.f, float(sw_w), float(sw_h), 0.f, 1.f};
    VkRect2D ovl_sc{{0, 0}, {sw_w, sw_h}};
    vk.cmd_set_viewport(cmd, 0, 1, &vport);
    vk.cmd_set_scissor(cmd, 0, 1, &ovl_sc);

    /* Pass 0a: pre-rotated backbuffer fullscreen triangle */
    const uint32_t xform = uint32_t(pt);
    vk.cmd_bind_pipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, o.present_pipe);
    vk.cmd_push_constants(cmd, o.present_pipe_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(xform), &xform);
    vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, o.present_pipe_layout, 0, 1, &o.bb_dset, 0, nullptr);
    vk.cmd_draw(cmd, 3u, 1u, 0u, 0u);

    /* Pass 0b: pre-rotated HUD + touch icons in the same render pass */
    if (nq > 0u) {
        const uint32_t vbytes = nq * 6u * sizeof(OverlayVertex);
        auto va = g_r.dev->ring().alloc_vb_ib(vbytes, 16);
        if (va.ptr) {
            std::memcpy(va.ptr, verts, vbytes);
            vk.cmd_bind_pipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, o.pipe);
            vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, o.pipe_layout, 0, 1, &o.dset, 0, nullptr);
            vk.cmd_bind_vertex_buffers(cmd, 0, 1, &va.buffer, &va.offset);
            vk.cmd_draw(cmd, nq * 6u, 1u, 0u, 0u);
        }
    }
    vk.cmd_end_render_pass(cmd);
    g_r.dev->layouts().set_range(swap_img, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 1, 0, 1);
    return true;
}

static uint32_t do_present() {
    if (!g_r.dev || g_r.dev->is_surface_lost() || g_r.dev->is_device_lost()) return kD3dOk;
    ensure_frame_open();
    if (!g_r.frame_open) return kD3dOk;
    end_active_rp();

    auto bit = g_r.surfs.find(g_r.backbuf_surf_id);
    if (g_r.cap_frame_active && bit != g_r.surfs.end() && bit->second.image) {
        record_rt_cap(6, "06_backbuf_final", bit->second.image, bit->second.layout,
                      bit->second.w, bit->second.h, bit->second.d3d_fmt, bit->second.tex_id, g_r.backbuf_surf_id, bit->second.is_ds);
    }
    /* vc148 1-shot dump of #00 R32F shadow map + backbuffer once in race */
    VkBuffer sd_buf = VK_NULL_HANDLE; VkDeviceMemory sd_bmem = VK_NULL_HANDLE; void* sd_map = nullptr;
    uint32_t sd_w = 0, sd_h = 0;
    VkImage sc_img = VK_NULL_HANDLE; VkDeviceMemory sc_imem = VK_NULL_HANDLE;
    VkBuffer sc_buf = VK_NULL_HANDLE; VkDeviceMemory sc_bmem = VK_NULL_HANDLE; void* sc_map = nullptr;
    if (!g_r.sh00_dump_done && g_r.sh00_dump_sid && g_r.last_frame_draws >= 1000u) {
        PsVkStats st{};
        g_r.dev->fill_stats(&st);
        if (st.frame_index >= 1800u) {
            sync_cmd_q();
            const auto& vk = g_r.dev->vk();
            VkDevice dev = g_r.dev->device();
            VkCommandBuffer cmd = g_r.dev->active_cmd();
            auto& lt = g_r.dev->layouts();
            auto sit = g_r.surfs.find(g_r.sh00_dump_sid);
            if (sit != g_r.surfs.end() && sit->second.image && sit->second.w >= 1000u && sit->second.d3d_fmt == 114u) {
                const auto& ss = sit->second;
                const VkDeviceSize bsz = VkDeviceSize(ss.w) * VkDeviceSize(ss.h) * 4u;
                VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
                bci.size = bsz; bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
                if (vk.create_buffer(dev, &bci, nullptr, &sd_buf) == VK_SUCCESS) {
                    VkMemoryRequirements mr{}; vk.get_buffer_mem_reqs(dev, sd_buf, &mr);
                    uint32_t mt = find_mem(vk, g_r.dev->phys(), mr.memoryTypeBits,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
                    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize = mr.size; ai.memoryTypeIndex = mt;
                    if (mt != UINT32_MAX && vk.alloc_memory(dev, &ai, nullptr, &sd_bmem) == VK_SUCCESS &&
                        vk.bind_buffer_mem(dev, sd_buf, sd_bmem, 0) == VK_SUCCESS &&
                        vk.map_memory(dev, sd_bmem, 0, bsz, 0, &sd_map) == VK_SUCCESS) {
                        const VkImageLayout orig = lt.get(ss.image, 0, 0);
                        lt.transition_range(vk, cmd, ss.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
                        VkBufferImageCopy bic{};
                        bic.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                        bic.imageExtent = {ss.w, ss.h, 1};
                        vk.cmd_copy_image_to_buffer(cmd, ss.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, sd_buf, 1, &bic);
                        lt.transition_range(vk, cmd, ss.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            (orig != VK_IMAGE_LAYOUT_UNDEFINED) ? orig : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 1, 0, 1);
                        sd_w = ss.w; sd_h = ss.h;
                    }
                }
            }
            if (bit != g_r.surfs.end() && bit->second.image) {
                const uint32_t cw = 240u, ch = 108u;
                const VkDeviceSize bsz = VkDeviceSize(cw) * ch * 4u;
                VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
                ici.imageType = VK_IMAGE_TYPE_2D; ici.format = VK_FORMAT_B8G8R8A8_UNORM;
                ici.extent = {cw, ch, 1}; ici.mipLevels = 1; ici.arrayLayers = 1;
                ici.samples = VK_SAMPLE_COUNT_1_BIT; ici.tiling = VK_IMAGE_TILING_OPTIMAL;
                ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
                ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                if (vk.create_image(dev, &ici, nullptr, &sc_img) == VK_SUCCESS) {
                    VkMemoryRequirements imr{}; vk.get_image_mem_reqs(dev, sc_img, &imr);
                    uint32_t imt = find_mem(vk, g_r.dev->phys(), imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
                    VkMemoryAllocateInfo iai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; iai.allocationSize = imr.size; iai.memoryTypeIndex = imt;
                    if (imt != UINT32_MAX && vk.alloc_memory(dev, &iai, nullptr, &sc_imem) == VK_SUCCESS &&
                        vk.bind_image_mem(dev, sc_img, sc_imem, 0) == VK_SUCCESS) {
                        VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
                        bci.size = bsz; bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
                        if (vk.create_buffer(dev, &bci, nullptr, &sc_buf) == VK_SUCCESS) {
                            VkMemoryRequirements bmr{}; vk.get_buffer_mem_reqs(dev, sc_buf, &bmr);
                            uint32_t bmt = find_mem(vk, g_r.dev->phys(), bmr.memoryTypeBits,
                                                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
                            VkMemoryAllocateInfo bai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; bai.allocationSize = bmr.size; bai.memoryTypeIndex = bmt;
                            if (bmt != UINT32_MAX && vk.alloc_memory(dev, &bai, nullptr, &sc_bmem) == VK_SUCCESS &&
                                vk.bind_buffer_mem(dev, sc_buf, sc_bmem, 0) == VK_SUCCESS &&
                                vk.map_memory(dev, sc_bmem, 0, bsz, 0, &sc_map) == VK_SUCCESS) {
                                lt.transition_range(vk, cmd, bit->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
                                StagingUploader::transition_image(vk, cmd, sc_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                                                  VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 1, 0, 1);
                                VkImageBlit blc{};
                                blc.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                                blc.srcOffsets[1] = {int32_t(bit->second.w), int32_t(bit->second.h), 1};
                                blc.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                                blc.dstOffsets[1] = {int32_t(cw), int32_t(ch), 1};
                                vk.cmd_blit_image(cmd, bit->second.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                                  sc_img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blc, VK_FILTER_LINEAR);
                                StagingUploader::transition_image(vk, cmd, sc_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                                                  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
                                VkBufferImageCopy bic{};
                                bic.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                                bic.imageExtent = {cw, ch, 1};
                                vk.cmd_copy_image_to_buffer(cmd, sc_img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, sc_buf, 1, &bic);
                            }
                        }
                    }
                }
            }
            g_r.sh00_dump_done = true;
        }
    }
    VkImage swap_img = g_r.dev->active_swap_image();
    if (bit != g_r.surfs.end() && swap_img) {
        sync_cmd_q();
        const auto& vk = g_r.dev->vk();
        VkCommandBuffer cmd = g_r.dev->active_cmd();
        auto& lt = g_r.dev->layouts();
        const uint32_t sw_w = g_r.dev->swap_extent().width;
        const uint32_t sw_h = g_r.dev->swap_extent().height;
        if (draw_present_and_overlay(&bit->second, swap_img, sw_w, sw_h)) {
            bit->second.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        } else {
            lt.transition_range(vk, cmd, bit->second.image, VK_IMAGE_ASPECT_COLOR_BIT,
                                VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1, 0, 1);
            lt.transition_range(vk, cmd, swap_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 1, 0, 1);
            VkImageBlit bl{};
            bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            bl.srcOffsets[1] = {int32_t(bit->second.w), int32_t(bit->second.h), 1};
            bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            bl.dstOffsets[1] = {int32_t(sw_w), int32_t(sw_h), 1};
            vk.cmd_blit_image(cmd, bit->second.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                              swap_img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_LINEAR);
            lt.transition_range(vk, cmd, swap_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 1, 0, 1);
            bit->second.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        }
    }

    sync_cmd_q();
    const auto pr_t0 = std::chrono::steady_clock::now();
    g_r.dev->end_frame_present(g_r.fps_est);
    g_r.dev->pipelines().maybe_save_cache(
        g_r.dev->vk(), g_r.dev->device(),
        g_r.dev->pipe_cache_path(), g_r.dev->pipe_manifest_path());
    if (sd_map || sc_map) {
        const auto& vk = g_r.dev->vk();
        VkDevice dev = g_r.dev->device();
        vk.device_wait_idle(dev);
        if (sd_map && sd_w && sd_h) {
            const float* src = static_cast<const float*>(sd_map);
            const uint32_t dw = 200u, dh = 200u;
            std::vector<uint8_t> pgm(size_t(dw) * dh);
            std::vector<float> samp; samp.reserve(size_t(dw) * dh);
            uint32_t c0 = 0, c1 = 0, cnan = 0;
            for (uint32_t y = 0; y < dh; ++y) {
                const uint32_t sy = (y * sd_h) / dh;
                for (uint32_t x = 0; x < dw; ++x) {
                    const uint32_t sx = (x * sd_w) / dw;
                    const float v = src[size_t(sy) * sd_w + sx];
                    if (v != v) { ++cnan; pgm[size_t(y) * dw + x] = 0; continue; }
                    if (v <= 0.f) ++c0;
                    if (v >= 1.f) ++c1;
                    samp.push_back(v);
                    const float cv = (v < 0.f) ? 0.f : (v > 1.f ? 1.f : v);
                    pgm[size_t(y) * dw + x] = uint8_t(cv * 255.0f + 0.5f);
                }
            }
            std::sort(samp.begin(), samp.end());
            auto pctf = [&](size_t num) { return samp.empty() ? 0.f : samp[(samp.size() - 1) * num / 100u]; };
            if (FILE* fp = std::fopen("/sdcard/nfsps/sh00_v148.pgm", "wb")) {
                std::fprintf(fp, "P5\n%u %u\n255\n", dw, dh);
                std::fwrite(pgm.data(), 1, pgm.size(), fp);
                std::fclose(fp);
            }
            if (g_r.env.log_fn) {
                char lb[256];
                std::snprintf(lb, sizeof(lb),
                              "sh00_dump: %ux%u tid=%u min=%.4f p5=%.4f p50=%.4f p95=%.4f max=%.4f z0=%u z1=%u nan=%u",
                              sd_w, sd_h, g_r.sh00_dump_tid,
                              samp.empty() ? 0.f : samp.front(), pctf(5), pctf(50), pctf(95),
                              samp.empty() ? 0.f : samp.back(), c0, c1, cnan);
                g_r.env.log_fn(lb);
            }
        }
        if (sc_map) {
            const uint8_t* bgra = static_cast<const uint8_t*>(sc_map);
            const uint32_t cw = 240u, ch = 108u;
            std::vector<uint8_t> rgb(size_t(cw) * ch * 3u);
            for (uint32_t i = 0; i < cw * ch; ++i) {
                rgb[i * 3u + 0] = bgra[i * 4u + 2];
                rgb[i * 3u + 1] = bgra[i * 4u + 1];
                rgb[i * 3u + 2] = bgra[i * 4u + 0];
            }
            if (FILE* fp = std::fopen("/sdcard/nfsps/frame_v148.ppm", "wb")) {
                std::fprintf(fp, "P6\n%u %u\n255\n", cw, ch);
                std::fwrite(rgb.data(), 1, rgb.size(), fp);
                std::fclose(fp);
            }
        }
    }
    if (sd_buf || sc_buf || sc_img) {
        const auto& vk = g_r.dev->vk();
        VkDevice dev = g_r.dev->device();
        if (sd_map) vk.unmap_memory(dev, sd_bmem);
        if (sd_buf) vk.destroy_buffer(dev, sd_buf, nullptr);
        if (sd_bmem) vk.free_memory(dev, sd_bmem, nullptr);
        if (sc_map) vk.unmap_memory(dev, sc_bmem);
        if (sc_buf) vk.destroy_buffer(dev, sc_buf, nullptr);
        if (sc_bmem) vk.free_memory(dev, sc_bmem, nullptr);
        if (sc_img) vk.destroy_image(dev, sc_img, nullptr);
        if (sc_imem) vk.free_memory(dev, sc_imem, nullptr);
    }
    if (g_r.cap_frame_active) flush_rt_caps();
    g_r.cpu_pres_last = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - pr_t0).count());
    g_r.frame_open = false;
    static uint64_t s_f = 0;
    ++s_f;
    if (s_f == 1 || s_f == 2 || s_f == 5 || s_f == 10 || s_f == 30 || (s_f % 60u) == 0u) {
        if (g_r.env.log_fn) {
            PsVkStats st{};
            g_r.dev->fill_stats(&st);
            const AllocStats ast = g_r.dev->alloc().stats();
            char buf[512];
            std::snprintf(buf, sizeof(buf),
                          "ps_vk_present: f=%llu %ux%u draws=%u mrt=%u df=%u uf=%u ur=%u pipes=%u ph=%llu pm=%llu pres=%llu/%llu ubo=%u vb=%u vk=%d alloc[a=%u s=%u d=%u def=%u u=%.1f/%.1fM] obj[b=%zu t=%zu s=%zu] tex[cr=%u up=%u fl=%u 1s=%u slk=%u upd=%u t0=%u d0=%u cr=%u] sb[%u,%u,%u,%u,%u] rs27[%u,%u] rs15[%u,%u] sr=%u/%u",
                          (unsigned long long)s_f, st.width, st.height, g_r.draw_calls_frame, g_r.dbg_mrt_draws,
                          g_r.dev->descriptors().desc_fail_count(), g_r.dbg_ubo_fail, g_r.ubo_reuse_frame,
                          st.pipeline_count, (unsigned long long)st.pipeline_hits,
                          (unsigned long long)st.pipeline_misses, (unsigned long long)st.pres_hits,
                          (unsigned long long)st.pres_runs, st.ring_ubo_bytes_last,
                          st.ring_vb_bytes_last, st.last_vk_result,
                          ast.vk_allocs, ast.slabs_alive, ast.dedicated_alive, ast.deferred_count,
                          double(ast.bytes_used) / (1024.0 * 1024.0),
                          double(ast.bytes_alloc) / (1024.0 * 1024.0),
                          g_r.bufs.size(), g_r.texs.size(), g_r.surfs.size(),
                          g_r.dbg_tex_cr, g_r.dbg_tex_up, g_r.dbg_tex_fail, g_r.dbg_oneshot_up,
                          g_r.dbg_surf_lk, g_r.dbg_upd_tex, g_r.dbg_draws_tex0,
                          g_r.dbg_draws_dummy0, g_r.dbg_clear_rects,
                          g_r.dbg_sb_cr, g_r.dbg_sb_beg, g_r.dbg_sb_end, g_r.dbg_sb_cap, g_r.dbg_sb_app,
                          g_r.dbg_rs27_0, g_r.dbg_rs27_1, g_r.dbg_rs15_0, g_r.dbg_rs15_1,
                          g_r.dbg_stretch_ok, g_r.dbg_stretch_rect);
            g_r.env.log_fn(buf);
            if ((s_f % 60u) == 0u) {
                char pb[320];
                std::snprintf(pb, sizeof(pb),
                              "ps_vk_perf: f=%llu draw_cpu=%.2fms rp_cpu=%.2fms pres_cpu=%.2fms gpu_rp=%.2fms rps=%u/%u draws=%u vb_kb=%u ubo_kb=%u ub_up=%u ub_dd=%u ur=%u db=%u fbh=%u fbu=%u fg_dc=%u sk07=%u uf=%u df=%u",
                              (unsigned long long)s_f,
                              double(g_r.cpu_draw_us) * 1e-3, double(g_r.cpu_rp_us) * 1e-3,
                              double(g_r.cpu_pres_last) * 1e-3, g_r.ts_last_gpu_ms,
                              g_r.ts_last_rps, g_r.rp_cnt_frame, g_r.draw_calls_frame,
                              st.ring_vb_bytes_last / 1024u,
                              st.ring_ubo_bytes_last / 1024u, g_r.ubo_uploads_frame,
                              g_r.ubo_dedup_hits_frame, g_r.ubo_reuse_frame,
                              g_r.dev->descriptors().desc_binds_frame(),
                              g_r.dev->descriptors().fb_cache_hits_frame(),
                              g_r.dev->descriptors().fb_updates_frame(),
                              g_r.fg_dc_frame, g_r.sk07_frame,
                              g_r.dbg_ubo_fail, g_r.dev->descriptors().desc_fail_count());
                g_r.env.log_fn(pb);
                if (g_r.cpu_pres_last > 5000u || (s_f >= 1800u && s_f <= 1920u)) {
                    char prb[192];
                    std::snprintf(prb, sizeof(prb),
                                  "ps_vk_pres_brk: f=%llu preT=0x%x curT=0x%x fence=%.2fms acq=%.2fms sub=%.2fms pres=%.2fms",
                                  (unsigned long long)s_f, g_r.dev->swap_pre_transform(), g_r.dev->swap_cur_transform(),
                                  double(g_r.dev->last_fence_us()) * 1e-3, double(g_r.dev->last_acq_us()) * 1e-3,
                                  double(g_r.dev->last_sub_us()) * 1e-3, double(g_r.dev->last_pres_us()) * 1e-3);
                    g_r.env.log_fn(prb);
                }
                if (g_r.ts_last_top_n > 0u) {
                    char tb[448];
                    int off = std::snprintf(tb, sizeof(tb), "ps_vk_rp_top:");
                    for (uint32_t i = 0; i < g_r.ts_last_top_n && off < int(sizeof(tb)) - 64; ++i) {
                        const auto& r = g_r.ts_last_top[i];
                        off += std::snprintf(tb + off, sizeof(tb) - size_t(off),
                                             " [%ux%u f=%u dr=%u l=%u/%u %.2fms]",
                                             r.w, r.h, r.d3d_fmt, r.draws, r.load_c, r.load_d, r.ms);
                    }
                    g_r.env.log_fn(tb);
                }
            }
        }
    }
    return kD3dOk;
}

static const uint8_t* find_rcdata_guest(uint32_t name_va, uint32_t* out_sz, char* label, size_t nlabel) {
    const uint32_t base = 0x00400000u;
    if (!mem_ok(base + 0x3Cu)) return nullptr;
    const uint32_t nt = base + mr32(base + 0x3Cu);
    if (!mem_ok(nt + 0x90u)) return nullptr;
    const uint32_t rva = mr32(nt + 0x78u + 16u);
    if (!rva || !mem_ok(base + rva + 16u)) return nullptr;
    const uint32_t root = base + rva;
    uint32_t dir = root;
    char want[64]{};
    uint32_t want_id = 0;
    if (name_va >= 0x10000u && mem_ok(name_va)) {
        const char* s = reinterpret_cast<const char*>(g_r.env.guest_mem + name_va);
        std::strncpy(want, s, sizeof(want) - 1);
    } else {
        want_id = name_va;
    }
    if (label && nlabel) std::snprintf(label, nlabel, "%s", want[0] ? want : "(id)");

    for (int level = 0; level < 3; ++level) {
        const uint32_t n = uint32_t(mr16(dir + 12u)) + uint32_t(mr16(dir + 14u));
        uint32_t next = 0;
        for (uint32_t i = 0; i < n && !next; ++i) {
            const uint32_t e = dir + 16u + 8u * i;
            if (!mem_ok(e + 8u)) return nullptr;
            const uint32_t id = mr32(e), off = mr32(e + 4u);
            bool hit = false;
            if (level == 0) hit = (id == 10u);
            else if (level == 2) hit = true;
            else if (want[0]) {
                if (id & 0x80000000u) {
                    const uint32_t s = root + (id & 0x7FFFFFFFu);
                    const uint32_t sl = mr16(s);
                    hit = (sl == std::strlen(want));
                    for (uint32_t k = 0; hit && k < sl; ++k) {
                        int a = mr16(s + 2u + 2u * k), b = static_cast<unsigned char>(want[k]);
                        if (a >= 'a' && a <= 'z') a -= 32;
                        if (b >= 'a' && b <= 'z') b -= 32;
                        hit = (a == b);
                    }
                }
            } else hit = (id == want_id);
            if (hit) next = off;
        }
        if (!next) return nullptr;
        if (level < 2) {
            if (!(next & 0x80000000u)) return nullptr;
            dir = root + (next & 0x7FFFFFFFu);
        } else {
            const uint32_t de = root + next;
            if (!mem_ok(de + 8u)) return nullptr;
            const uint32_t drva = mr32(de), dsz = mr32(de + 4u);
            if (!dsz || !mem_ok(base + drva)) return nullptr;
            *out_sz = dsz;
            return g_r.env.guest_mem + base + drva;
        }
    }
    return nullptr;
}

static uint32_t new_fx_handle(uint32_t kind, uint32_t fx_idx, uint32_t idx) {
    uint32_t h = g_r.env.gh_alloc(16u, 1, 4);
    if (!h) return 0;
    mr32(h + 0) = kFxHMagic;
    mr32(h + 4) = kind; /* 1=param, 2=tech, 3=pass((tid<<16)|pid) */
    mr32(h + 8) = fx_idx;
    mr32(h + 12) = idx;
    return h;
}

static uint32_t intern_guest_str(const char* s) {
    if (!s || !*s) return 0;
    auto it = g_r.str_intern.find(s);
    if (it != g_r.str_intern.end()) return it->second;
    const size_t n = std::strlen(s) + 1u;
    uint32_t va = g_r.env.gh_alloc(static_cast<uint32_t>(n), 0, 4);
    if (!va) return 0;
    std::memcpy(g_r.env.guest_mem + va, s, n);
    g_r.str_intern.emplace(s, va);
    return va;
}

static void fill_sm30_caps(uint32_t p) {
    if (!mem_ok(p)) return;
    std::memset(g_r.env.guest_mem + p, 0, 0x130);
    auto mrf = [](uint32_t va, float v) { std::memcpy(g_r.env.guest_mem + va, &v, 4); };
    mr32(p + 0x00) = 1; mr32(p + 0x08) = 0x00020000; mr32(p + 0x0C) = 0x00000002;
    mr32(p + 0x10) = 0x00000020; mr32(p + 0x14) = 0x80000001; mr32(p + 0x18) = 1;
    mr32(p + 0x1C) = 0x001BBEF0; mr32(p + 0x20) = 0x0000033F; mr32(p + 0x24) = 0x0F730191;
    mr32(p + 0x28) = 0x000000FF; mr32(p + 0x2C) = 0x00003FFF; mr32(p + 0x30) = 0x00003FFF;
    mr32(p + 0x34) = 0x000000FF; mr32(p + 0x38) = 0x0008FFFF; mr32(p + 0x3C) = 0x0021EDA5;
    mr32(p + 0x40) = 0x07030700; mr32(p + 0x44) = 0x07030700; mr32(p + 0x48) = 0x07030700;
    mr32(p + 0x4C) = 0x0000003F; mr32(p + 0x50) = 0x0000003F; mr32(p + 0x54) = 0x0000001F;
    mr32(p + 0x58) = 8192; mr32(p + 0x5C) = 8192; mr32(p + 0x60) = 256; mr32(p + 0x64) = 8192;
    mr32(p + 0x68) = 4096; mr32(p + 0x6C) = 16;
    mrf(p + 0x70, 1.0e10f); mrf(p + 0x74, -32768.0f); mrf(p + 0x78, -32768.0f);
    mrf(p + 0x7C, 32768.0f); mrf(p + 0x80, 32768.0f); mrf(p + 0x84, 0.0f);
    mr32(p + 0x88) = 0x000001FF; mr32(p + 0x8C) = 0x00100008; mr32(p + 0x90) = 0x03FFFFFF;
    mr32(p + 0x94) = 8; mr32(p + 0x98) = 8; mr32(p + 0x9C) = 0x0000013B;
    mr32(p + 0xA0) = 8; mr32(p + 0xA4) = 6; mr32(p + 0xA8) = 4; mr32(p + 0xAC) = 8;
    mrf(p + 0xB0, 256.0f); mr32(p + 0xB4) = 1048575; mr32(p + 0xB8) = 1048575;
    mr32(p + 0xBC) = 16; mr32(p + 0xC0) = 508;
    mr32(p + 0xC4) = 0xFFFE0300u; /* VS 3.0 */
    mr32(p + 0xC8) = 256;
    mr32(p + 0xCC) = 0xFFFF0300u; /* PS 3.0 */
    mrf(p + 0xD0, 8.0f);
    mr32(p + 0xD4) = 0x00000051;
}

} // namespace ps_vk

using namespace ps_vk;

extern "C" {

int32_t ps_vk_router_init(const PsVkConfig* cfg, const PsVkRouterEnv* env) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    if (!env || !env->guest_mem || !env->gh_alloc) return 0;
    g_r.env = *env;
    if (cfg) g_r.cfg = *cfg;
    else ps_vk_default_config(&g_r.cfg);
    g_r.cfg.sh_lin = 0; /* hard invariant */
    g_r.dev = std::make_unique<Device>(g_r.cfg, g_r.env.vk_cb);
    g_r.dev->set_log_fn(g_r.env.log_fn);
    g_r.dev->alloc().set_guest_free_fn(g_r.env.gh_free);
    g_r.dev->set_swapchain_invalidate_cb(destroy_overlay_swap_fbs);
    if (g_r.env.asset_mgr) {
        g_r.dev->set_asset_manager(g_r.env.asset_mgr, "ps_vk");
    } else {
        g_r.dev->set_shader_pack_dir("/sdcard/nfsps/ps_vk");
    }
    g_r.active = (g_r.cfg.vk_native != 0);
    if (g_r.env.log_fn) {
        char buf[192];
        std::snprintf(buf, sizeof(buf),
                      "ps_vk_router: init active=%d fp16=%d prepass_opt=%d motion_blur=%d fix_allz=%d",
                      int(g_r.active), g_r.cfg.vk_fp16, g_r.cfg.prepass_opt,
                      g_r.cfg.vk_motion_blur, g_r.cfg.fix_allz_bone);
        g_r.env.log_fn(buf);
    }
    return 1;
}

void ps_vk_router_shutdown(void) {
    g_r.cmd_q.stop();
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    if (g_r.dev) {
        const auto& vk = g_r.dev->vk();
        VkDevice d = g_r.dev->device();
        if (d) {
            sync_cmd_q();
            if (!g_r.dev->is_device_lost()) vk.device_wait_idle(d);
            destroy_overlay_gpu();
            for (auto& kv : g_r.fb_cache) if (kv.second) vk.destroy_framebuffer(d, kv.second, nullptr);
            for (auto& kv : g_r.rp_cache) if (kv.second) vk.destroy_render_pass(d, kv.second, nullptr);
            for (auto& kv : g_r.bufs) {
                for (int i = 0; i < 3; ++i) {
                    if (i > 0 && kv.second.slot_buf[i] == kv.second.slot_buf[0]) continue;
                    g_r.dev->alloc().free_buffer(vk, d, kv.second.slot_buf[i], kv.second.slot_alloc[i]);
                }
            }
            for (auto& kv : g_r.texs) {
                for (VkImageView sv : kv.second.sub_views) {
                    if (sv) vk.destroy_image_view(d, sv, nullptr);
                }
                kv.second.sub_views.clear();
                if (kv.second.view) vk.destroy_image_view(d, kv.second.view, nullptr);
                if (kv.second.image) g_r.dev->layouts().unregister_image(kv.second.image);
                g_r.dev->alloc().free_image(vk, d, kv.second.image, kv.second.mem_alloc, kv.second.raw_mem);
                for (auto& pl : kv.second.pending_locks) {
                    if (pl.second.guest_va && g_r.env.gh_free) g_r.env.gh_free(pl.second.guest_va);
                }
                kv.second.pending_locks.clear();
            }
            for (auto& kv : g_r.surfs) {
                if (kv.second.owns_image && kv.second.view) vk.destroy_image_view(d, kv.second.view, nullptr);
                if (kv.second.owns_image && kv.second.image) g_r.dev->layouts().unregister_image(kv.second.image);
                if (kv.second.owns_image) {
                    g_r.dev->alloc().free_image(vk, d, kv.second.image, kv.second.mem_alloc);
                }
            }
        }
    }
    g_r.fb_cache.clear(); g_r.rp_cache.clear(); g_r.str_intern.clear();
    g_r.vdecl_dbg.clear(); g_r.state_blocks.clear();
    g_r.bufs.clear(); g_r.texs.clear(); g_r.surfs.clear(); g_r.surf_cache.clear();
    g_r.buf_tab.clear(); g_r.tex_tab.clear(); g_r.surf_tab.clear();
    std::memset(g_r.ps_flags_cache, 0, sizeof(g_r.ps_flags_cache));
    g_r.dev.reset();
    g_r.active = false;
}

int32_t ps_vk_router_is_active(void) { return g_r.active ? 1 : 0; }
int32_t ps_vk_router_prepass_opt_enabled(void) { return (g_r.active && g_r.cfg.prepass_opt != 0) ? 1 : 0; }

void ps_vk_router_set_window(ANativeWindow* win, uint32_t w, uint32_t h) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    g_r.live_win = win;
    if (!g_r.dev) return;
    if (g_r.dev->is_initialized()) {
        g_r.in_rp = false;
        g_r.active_rp = VK_NULL_HANDLE;
        g_r.frame_open = false;
        if (win) {
            g_r.dev->on_window_created(win, w, h);
        } else {
            g_r.dev->on_window_lost();
        }
    } else if (win && w > 0 && h > 0) {
        g_r.vp = Device::make_d3d9_viewport(0.f, 0.f, float(w), float(h));
    }
}

uint32_t ps_vk_router_create_d3d9(uint32_t /*sdk*/) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    if (!g_r.d3d9_obj) g_r.d3d9_obj = make_guest_obj(CK_D3D9, 17, 1);
    return g_r.d3d9_obj;
}

uint32_t ps_vk_router_get_device(void) { return g_r.dev_obj; }

uint32_t ps_vk_router_dispatch(uint32_t token, uint32_t* args, uint32_t* out_argc) {
    static const uint8_t kD3d9Argc[17] = {
        3,1,1,2,1,4,3,5,3,6,7,7,6,5,4,2,7
    };
    static const uint8_t kDevArgc[119] = {
        3,1,1,1,1,1,2,2,3,2, 4,4,2,3,3,1,2,5,5,3,
        2,4,3,9,10,8,7,7,9,9, 5,3,3,3,6,4,7,3,3,2,
        2,1,1,7,3,3,3,2,2,2, 2,3,3,3,3,3,3,3,3,3,
        1,2,2,2,3,3,4,4,4,4, 2,3,3,2,2,2,2,2,1,2,
        1,4,7,5,9,7,3,2,2,2, 2,3,2,2,4,4,4,4,4,4,
        5,5,3,3,2,2,3,2,2,4, 4,4,4,4,4,4,4,2,3
    };
    static const uint8_t kTexArgc[22] = {
        3,1,1,2,5,4,2,2,1,1,1, 2,1,1,2,1,1,3,3,5,2,2
    };
    static const uint8_t kCubeArgc[22] = {
        3,1,1,2,5,4,2,2,1,1,1, 2,1,1,2,1,1,3,4,6,3,3
    };
    static const uint8_t kBufArgc[14] = {
        3,1,1,2,5,4,2,2,1,1,1, 5,1,2
    };
    static const uint8_t kSurfArgc[17] = {
        3,1,1,2,5,4,2,2,1,1,1, 3,2,4,1,2,2
    };
    static const uint8_t kQueryArgc[8] = {
        3,1,1,2,1,1,2,4
    };

    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    const uint32_t kind = (token - kTokenBase) >> 12;
    const uint32_t m = (token >> 4) & 0xFFu;
    uint32_t argc = 1;
    if (kind == CK_D3D9 && m < 17) argc = kD3d9Argc[m];
    else if (kind == CK_DEVICE && m < 119) argc = kDevArgc[m];
    else if (kind == CK_TEX2D && m < 22) argc = kTexArgc[m];
    else if (kind == CK_CUBE && m < 22) argc = kCubeArgc[m];
    else if (kind == CK_VOL && m < 22) argc = kTexArgc[m];
    else if ((kind == CK_VB || kind == CK_IB) && m < 14) argc = kBufArgc[m];
    else if (kind == CK_SURF && m < 17) argc = kSurfArgc[m];
    else if (kind == CK_QUERY && m < 8) argc = kQueryArgc[m];
    else if (m == 0) argc = 3;
    else if (m == 3 && kind >= CK_TEX2D) argc = 2;

    uint32_t hr = kD3dOk;
    if (m == 0) { /* QueryInterface */
        if (mem_ok(args[2])) mr32(args[2]) = 0;
        if (out_argc) *out_argc = 3;
        return 0x80004002u; /* E_NOINTERFACE */
    }
    if (m == 3 && kind >= CK_TEX2D) { /* GetDevice */
        if (mem_ok(args[1])) mr32(args[1]) = g_r.dev_obj;
        if (out_argc) *out_argc = 2;
        return kD3dOk;
    }

    if (kind == CK_D3D9) {
        switch (m) {
        case 3:  hr = kD3dErrInvalid; break; /* RegisterSoftwareDevice */
        case 4:  hr = 1; break; /* GetAdapterCount */
        case 5: { /* GetAdapterIdentifier */
            if (mem_ok(args[3])) {
                std::memset(g_r.env.guest_mem + args[3], 0, 1100);
                std::snprintf(reinterpret_cast<char*>(g_r.env.guest_mem + args[3]), 512, "ps_vk");
                std::snprintf(reinterpret_cast<char*>(g_r.env.guest_mem + args[3] + 512), 512, "ps_vk Native Vulkan (Adreno)");
                std::snprintf(reinterpret_cast<char*>(g_r.env.guest_mem + args[3] + 1024), 32, "\\\\.\\DISPLAY1");
                mr32(args[3] + 1064) = 0x5143u;
                mr32(args[3] + 1068) = 0x0650u;
                mr32(args[3] + 1096) = 1u;
            }
            break;
        }
        case 6:  hr = ps_vk_adapter_modes(g_r.disp_w, g_r.disp_h, nullptr, 0); break; /* GetAdapterModeCount */
        case 7: { /* EnumAdapterModes(this, adapter, fmt, mode_idx, out) */
            PsVkDisplayMode modes[64]{};
            uint32_t n = ps_vk_adapter_modes(g_r.disp_w, g_r.disp_h, modes, 64);
            if (args[3] < n && mem_ok(args[4])) {
                mr32(args[4] + 0) = modes[args[3]].width;
                mr32(args[4] + 4) = modes[args[3]].height;
                mr32(args[4] + 8) = modes[args[3]].refresh_hz;
                mr32(args[4] + 12) = args[2];
            } else hr = kD3dErrInvalid;
            break;
        }
        case 8: { /* GetAdapterDisplayMode */
            if (mem_ok(args[2])) {
                mr32(args[2] + 0) = g_r.disp_w; mr32(args[2] + 4) = g_r.disp_h;
                mr32(args[2] + 8) = g_r.disp_hz; mr32(args[2] + 12) = 22;
            }
            break;
        }
        case 9:  hr = kD3dOk; break; /* CheckDeviceType */
        case 10: hr = kD3dOk; break; /* CheckDeviceFormat (argc=7!) */
        case 11: { /* CheckDeviceMultiSampleType(this, ad, type, fmt, windowed, msType, pQuality) */
            const uint32_t ms_type = args[5];
            /* nfs.exe probes MSAA before CreateDevice (when dev->is_initialized() is false and
             * msaa_sample_counts is still default 1). Advertise 2x/4x before init and clamp to
             * real hardware framebufferColorSampleCounts & framebufferDepthSampleCounts on create. */
            const VkSampleCountFlags sup = (g_r.dev && g_r.dev->is_initialized())
                ? g_r.dev->caps().msaa_sample_counts
                : VkSampleCountFlags(VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_2_BIT | VK_SAMPLE_COUNT_4_BIT);
            if (ms_type == 0u) {
                if (mem_ok(args[6])) mr32(args[6]) = 0u;
                hr = kD3dOk;
            } else if ((ms_type == 2u || ms_type == 4u) && (sup & ms_type) != 0u) {
                if (mem_ok(args[6])) mr32(args[6]) = 1u;
                hr = kD3dOk;
            } else {
                hr = 0x8876086Au; /* D3DERR_NOTAVAILABLE */
            }
            break;
        }
        case 12: hr = kD3dOk; break; /* CheckDepthStencilMatch */
        case 13: hr = kD3dOk; break; /* CheckDeviceFormatConversion */
        case 14: fill_sm30_caps(args[3]); hr = kD3dOk; break; /* GetDeviceCaps */
        case 15: hr = 0xF0000300u; break; /* GetAdapterMonitor */
        case 16: { /* CreateDevice(this, ad, type, hwnd, flags, pp, out_dev) */
            uint32_t pp = args[5];
            uint32_t w = (mem_ok(pp) && mr32(pp)) ? mr32(pp) : 2400u;
            uint32_t h = (mem_ok(pp) && mr32(pp + 4)) ? mr32(pp + 4) : 1080u;
            uint32_t hz = (mem_ok(pp) && mr32(pp + 48)) ? mr32(pp + 48) : 60u;
            uint32_t req_ms = (mem_ok(pp) && mr32(pp + 16)) ? mr32(pp + 16) : 0u;
            if ((req_ms == 0u || req_ms == 1u) && mem_ok(0x00AC6F14u)) {
                uint32_t opts = mr32(0x00AC6F14u);
                if (opts >= 0x00100000u && opts < 0x7F000000u && mem_ok(opts + 0x48u)) {
                    uint32_t fsaa = mr32(opts + 0x48u);
                    if (fsaa == 1u) req_ms = 2u;
                    else if (fsaa >= 2u) req_ms = 4u;
                }
            }
            g_r.disp_w = w; g_r.disp_h = h; g_r.disp_hz = hz;
            if (req_ms == 2u || req_ms == 4u) {
                const VkSampleCountFlags sup = g_r.dev ? g_r.dev->caps().msaa_sample_counts : VkSampleCountFlags(VK_SAMPLE_COUNT_1_BIT);
                g_r.msaa_samples = (sup & req_ms) ? req_ms : 1u;
            } else {
                g_r.msaa_samples = 1u;
            }
            bool ok = g_r.dev->is_initialized() || g_r.dev->init(g_r.live_win, w, h);
            if (g_r.env.log_fn) {
                char msg[224];
                std::snprintf(msg, sizeof(msg), "ps_vk_router: CreateDevice %ux%u win=%p ok=%d bindless=%d fp16=%d msaa=%ux(cap=0x%x)",
                              w, h, (void*)g_r.live_win, int(ok),
                              int(g_r.dev->caps().use_bindless), int(g_r.dev->caps().use_fp16),
                              g_r.msaa_samples, unsigned(g_r.dev->caps().msaa_sample_counts));
                g_r.env.log_fn(msg);
            }
            if (!ok) {
                hr = kD3dErrInvalid;
                break;
            }
            if (g_r.cfg.cmd_queue != 0 && g_r.dev->caps().use_bindless) {
                g_r.cmd_q.start(replay_cmd_packet, nullptr);
            }
            if (!g_r.dev_obj) g_r.dev_obj = make_guest_obj(CK_DEVICE, 119, 1);
            create_gpu_surface_standalone(w, h, 21, false, true, &g_r.backbuf_surf_id, &g_r.backbuf_obj);
            create_gpu_surface_standalone(w, h, 75, true, false, &g_r.cur_ds_surf_id, &g_r.cur_ds_obj);
            g_r.cur_rt_surf_id[0] = g_r.backbuf_surf_id;
            g_r.cur_rt_obj[0] = g_r.backbuf_obj;
            g_r.cur_rt_surf_id[1] = 0u;
            g_r.cur_rt_obj[1] = 0u;
            g_r.vp = Device::make_d3d9_viewport(0.f, 0.f, float(w), float(h));
            if (g_r.cfg.sh_res > 0 && mem_ok(0x00AC6EC0u + 0x54u)) {
                uint32_t opts = mr32(0x00AC6EC0u + 0x54u);
                if (opts >= 0x00100000u && opts < 0x7F000000u && mem_ok(opts + 0x58u)) {
                    mr32(opts + 0x58u) = static_cast<uint32_t>(g_r.cfg.sh_res);
                }
            }
            if (mem_ok(0x00AC6EC0u + 0x50u)) {
                uint32_t lim = mr32(0x00AC6EC0u + 0x50u);
                if (lim >= 0x00100000u && lim < 0x7F000000u && mem_ok(lim + 0x48u)) {
                    const uint32_t old_fsaa = mr32(lim + 0x48u);
                    const VkSampleCountFlags sup = g_r.dev->caps().msaa_sample_counts;
                    const uint32_t max_fsaa = (sup & VK_SAMPLE_COUNT_4_BIT) ? 2u
                                            : (sup & VK_SAMPLE_COUNT_2_BIT) ? 1u : 0u;
                    mr32(lim + 0x48u) = max_fsaa;
                    if (g_r.env.log_fn) {
                        char lb[128];
                        std::snprintf(lb, sizeof(lb), "ps_vk_router: lim+0x48 (max_fsaa) %u -> %u (cap=0x%x)",
                                      old_fsaa, max_fsaa, unsigned(sup));
                        g_r.env.log_fn(lb);
                    }
                }
            }
            if (mem_ok(args[6])) mr32(args[6]) = g_r.dev_obj;
            break;
        }
        default: hr = kD3dOk; break;
        }
    } else if (kind == CK_DEVICE) {
        switch (m) {
        case 4:  hr = 512u * 1024u * 1024u; break; /* GetAvailableTextureMem */
        case 6:  if (mem_ok(args[1])) mr32(args[1]) = g_r.d3d9_obj; break; /* GetDirect3D */
        case 7:  fill_sm30_caps(args[1]); hr = kD3dOk; break; /* GetDeviceCaps */
        case 8:  if (mem_ok(args[2])) { mr32(args[2]) = g_r.disp_w; mr32(args[2]+4) = g_r.disp_h; mr32(args[2]+8) = g_r.disp_hz; mr32(args[2]+12) = 22; } break; /* GetDisplayMode */
        case 9:  if (mem_ok(args[1])) { mr32(args[1]) = 0; mr32(args[1]+4) = 1; mr32(args[1]+8) = 0xF0000301u; mr32(args[1]+12) = 0x40u; } break; /* GetCreationParameters */
        case 15: hr = 1; break; /* GetNumberOfSwapChains */
        case 16: { /* Reset(this, pPresentationParameters) */
            uint32_t pp = args[1];
            uint32_t w = (mem_ok(pp) && mr32(pp + 0)) ? mr32(pp + 0) : g_r.disp_w;
            uint32_t h = (mem_ok(pp) && mr32(pp + 4)) ? mr32(pp + 4) : g_r.disp_h;
            uint32_t hz = (mem_ok(pp) && mr32(pp + 48)) ? mr32(pp + 48) : g_r.disp_hz;
            uint32_t req_ms = mem_ok(pp) ? mr32(pp + 16) : 0u;
            /* nfs.exe passes D3DMULTISAMPLE_NONMASKABLE (1) when g_FSAALevel is 1 (2x) or 2 (4x). */
            if ((req_ms == 0u || req_ms == 1u) && mem_ok(0x00AC6F14u)) {
                uint32_t opts = mr32(0x00AC6F14u);
                if (opts >= 0x00100000u && opts < 0x7F000000u && mem_ok(opts + 0x48u)) {
                    uint32_t fsaa = mr32(opts + 0x48u);
                    if (fsaa == 1u) req_ms = 2u;
                    else if (fsaa >= 2u) req_ms = 4u;
                }
            }
            uint32_t new_ms = 1u;
            if (req_ms == 2u || req_ms == 4u) {
                const VkSampleCountFlags sup = g_r.dev ? g_r.dev->caps().msaa_sample_counts : VkSampleCountFlags(VK_SAMPLE_COUNT_1_BIT);
                new_ms = (sup & req_ms) ? req_ms : 1u;
            }
            g_r.msaa_samples = new_ms;
            if (w >= 320u && h >= 240u && w <= 4096u && h <= 2160u && g_r.dev && g_r.dev->is_initialized()) {
                auto* old_bb = find_surf(g_r.backbuf_surf_id);
                if (!old_bb || old_bb->w != w || old_bb->h != h) {
                    end_active_rp();
                    sync_cmd_q();
                    const auto& vk = g_r.dev->vk();
                    VkDevice dev = g_r.dev->device();
                    vk.device_wait_idle(dev);
                    for (auto& kv : g_r.fb_cache) {
                        if (kv.second) vk.destroy_framebuffer(dev, kv.second, nullptr);
                    }
                    g_r.fb_cache.clear();
                    uint32_t new_bb_id = 0, new_bb_obj = 0, new_ds_id = 0, new_ds_obj = 0;
                    if (create_gpu_surface_standalone(w, h, 21, false, true, &new_bb_id, &new_bb_obj) &&
                        create_gpu_surface_standalone(w, h, 75, true, false, &new_ds_id, &new_ds_obj)) {
                        const uint32_t old_bb_id = g_r.backbuf_surf_id;
                        const uint32_t old_ds_id = g_r.cur_ds_surf_id;
                        auto free_old_surf = [&](uint32_t sid) {
                            auto it = g_r.surfs.find(sid);
                            if (it == g_r.surfs.end() || !it->second.owns_image) return;
                            if (it->second.view) vk.destroy_image_view(dev, it->second.view, nullptr);
                            if (it->second.image) {
                                g_r.dev->layouts().unregister_image(it->second.image);
                                g_r.dev->alloc().free_image(vk, dev, it->second.image, it->second.mem_alloc);
                            }
                            it->second.view = VK_NULL_HANDLE;
                            it->second.image = VK_NULL_HANDLE;
                            it->second.owns_image = false;
                        };
                        if (old_bb_id && old_bb_id != new_bb_id) free_old_surf(old_bb_id);
                        if (old_ds_id && old_ds_id != new_ds_id) free_old_surf(old_ds_id);
                        g_r.backbuf_surf_id = new_bb_id;
                        g_r.backbuf_obj = new_bb_obj;
                        g_r.cur_ds_surf_id = new_ds_id;
                        g_r.cur_ds_obj = new_ds_obj;
                        g_r.cur_rt_surf_id[0] = new_bb_id;
                        g_r.cur_rt_obj[0] = new_bb_obj;
                        g_r.cur_rt_surf_id[1] = 0u;
                        g_r.cur_rt_obj[1] = 0u;
                    }
                    g_r.vp = Device::make_d3d9_viewport(0.f, 0.f, float(w), float(h));
                    g_r.scissor = {{0, 0}, {w, h}};
                }
                g_r.disp_w = w; g_r.disp_h = h; g_r.disp_hz = hz;
                if (g_r.env.vk_cb.reg_set_res) {
                    g_r.env.vk_cb.reg_set_res(static_cast<int32_t>(w), static_cast<int32_t>(h));
                }
                if (g_r.env.log_fn) {
                    char msg[192];
                    uint32_t g_fsaa = 99u;
                    if (mem_ok(0x00AC6F14u)) {
                        uint32_t opts = mr32(0x00AC6F14u);
                        if (opts >= 0x00100000u && opts < 0x7F000000u && mem_ok(opts + 0x48u))
                            g_fsaa = mr32(opts + 0x48u);
                    }
                    std::snprintf(msg, sizeof(msg), "ps_vk_router: Reset %ux%u @ %uHz pp_ms=%u g_fsaa=%u msaa=%ux",
                                  w, h, hz, req_ms, g_fsaa, g_r.msaa_samples);
                    g_r.env.log_fn(msg);
                }
            }
            hr = kD3dOk;
            break;
        }
        case 17: argc = 5; hr = do_present(); break; /* Present */
        case 18:
            argc = 5;
            if (mem_ok(args[4])) {
                if (auto* bs = find_surf(g_r.backbuf_surf_id)) ++bs->ref_cnt;
                mr32(args[4]) = g_r.backbuf_obj;
            }
            break; /* GetBackBuffer */
        case 23: { /* CreateTexture(this, w, h, levels, usage, fmt, pool, out_tex, shared) */
            argc = 9; uint32_t obj = 0;
            hr = create_gpu_texture(args[1], args[2], 1, args[3], args[4], args[5], false, false, &obj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[7])) mr32(args[7]) = obj;
            break;
        }
        case 24: { /* CreateVolumeTexture */
            argc = 10; uint32_t obj = 0;
            hr = create_gpu_texture(args[1], args[2], args[3], args[4], args[5], args[6], false, true, &obj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[8])) mr32(args[8]) = obj;
            break;
        }
        case 25: { /* CreateCubeTexture */
            argc = 8; uint32_t obj = 0;
            hr = create_gpu_texture(args[1], args[1], 1, args[2], args[3], args[4], true, false, &obj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[6])) mr32(args[6]) = obj;
            break;
        }
        case 26: { /* CreateVertexBuffer */
            argc = 7; uint32_t obj = 0;
            hr = create_gpu_buffer(args[1], false, 0, args[2], &obj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[5])) mr32(args[5]) = obj;
            break;
        }
        case 27: { /* CreateIndexBuffer */
            argc = 7; uint32_t obj = 0;
            hr = create_gpu_buffer(args[1], true, args[3], args[2], &obj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[5])) mr32(args[5]) = obj;
            break;
        }
        case 28: { /* CreateRenderTarget */
            argc = 9; uint32_t sid = 0, sobj = 0;
            hr = create_gpu_surface_standalone(args[1], args[2], args[3], false, false, &sid, &sobj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[7])) mr32(args[7]) = sobj;
            break;
        }
        case 29: { /* CreateDepthStencilSurface */
            argc = 9; uint32_t sid = 0, sobj = 0;
            hr = create_gpu_surface_standalone(args[1], args[2], args[3], true, false, &sid, &sobj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[7])) mr32(args[7]) = sobj;
            break;
        }
        case 36: { /* CreateOffscreenPlainSurface */
            uint32_t sid = 0, sobj = 0;
            hr = create_gpu_surface_standalone(args[1], args[2], args[3], false, false, &sid, &sobj) ? 0u : kD3dErrInvalid;
            if (mem_ok(args[5])) mr32(args[5]) = sobj;
            break;
        }
        case 37: /* SetRenderTarget(idx, pRT) — MRT=2 supported */
            argc = 3;
            if (args[1] < 2u) {
                const uint32_t idx = args[1];
                const uint32_t new_rt = (args[2] && mem_ok(args[2] + 4))
                    ? mr32(args[2] + 4)
                    : ((idx == 0u) ? g_r.backbuf_surf_id : 0u);
                if (new_rt != g_r.cur_rt_surf_id[idx]) {
                    if (g_r.pending_clear_c || g_r.pending_clear_d || g_r.pending_clear_s) {
                        auto cit = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
                        if (!(g_r.cfg.prepass_opt && cit != g_r.surfs.end() && is_prepass_07_rt(cit->second))) {
                            if (ensure_active_rp()) end_active_rp();
                        }
                        g_r.pending_clear_c = false; g_r.pending_clear_d = false; g_r.pending_clear_s = false;
                    } else {
                        end_active_rp();
                    }
                    g_r.cur_rt_obj[idx] = args[2];
                    g_r.cur_rt_surf_id[idx] = new_rt;
                }
                /* D3D9 spec: SetRenderTarget(0, pRT) ALWAYS resets viewport to full RT0 size. */
                if (idx == 0u) {
                    auto nrt = g_r.surfs.find(new_rt);
                    if (nrt != g_r.surfs.end()) {
                        g_r.vp = Device::make_d3d9_viewport(0.f, 0.f, float(nrt->second.w), float(nrt->second.h));
                        g_r.bound_vp_valid = false;
                        g_r.bound_sc_valid = false;
                    }
                }
            }
            break;
        case 38:
            argc = 3;
            if (args[1] < 2u) {
                if (mem_ok(args[2])) {
                    if (g_r.cur_rt_surf_id[args[1]]) {
                        if (auto* rs = find_surf(g_r.cur_rt_surf_id[args[1]])) ++rs->ref_cnt;
                    }
                    mr32(args[2]) = g_r.cur_rt_obj[args[1]];
                }
            } else {
                hr = kD3dErrInvalid;
            }
            break;
        case 39: { /* SetDepthStencilSurface */
            argc = 2;
            const uint32_t new_ds = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            if (new_ds != g_r.cur_ds_surf_id) {
                if (g_r.pending_clear_c || g_r.pending_clear_d || g_r.pending_clear_s) {
                    auto cit = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
                    if (!(g_r.cfg.prepass_opt && cit != g_r.surfs.end() && is_prepass_07_rt(cit->second))) {
                        if (ensure_active_rp()) end_active_rp();
                    }
                    g_r.pending_clear_c = false; g_r.pending_clear_d = false; g_r.pending_clear_s = false;
                } else {
                    end_active_rp();
                }
                g_r.cur_ds_obj = args[1];
                g_r.cur_ds_surf_id = new_ds;
            }
            break;
        }
        case 40:
            argc = 2;
            if (mem_ok(args[1])) {
                if (g_r.cur_ds_surf_id) {
                    if (auto* ds = find_surf(g_r.cur_ds_surf_id)) ++ds->ref_cnt;
                }
                mr32(args[1]) = g_r.cur_ds_obj;
            }
            break;
        case 41: argc = 1; ensure_frame_open(); break; /* BeginScene */
        case 42: argc = 1; end_active_rp(); break; /* EndScene */
        case 31: { /* UpdateTexture(this, pSrcTex, pDstTex) */
            argc = 3;
            ++g_r.dbg_upd_tex;
            const uint32_t sid = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            const uint32_t did = (args[2] && mem_ok(args[2] + 4)) ? mr32(args[2] + 4) : 0u;
            GpuTexture* st = find_tex(sid);
            GpuTexture* dt = find_tex(did);
            if (st && dt && st->image && dt->image && st->image != dt->image &&
                st->vk_fmt == dt->vk_fmt && st->layers == dt->layers &&
                !st->is_ds && !dt->is_ds && !st->is_volume && !dt->is_volume &&
                !g_r.dev->layouts().has_uniform_layout(st->image, VK_IMAGE_LAYOUT_UNDEFINED)) {
                ensure_frame_open();
                if (g_r.frame_open) {
                    end_active_rp();
                    sync_cmd_q();
                    const auto& vk = g_r.dev->vk();
                    VkCommandBuffer cmd = g_r.dev->active_cmd();
                    auto& lt = g_r.dev->layouts();
                    const uint32_t nm = std::min(st->levels, dt->levels);
                    uint32_t start_src = 0u, start_dst = 0u;
                    for (uint32_t sm = 0; sm < st->levels; ++sm) {
                        const uint32_t sw = std::max(1u, st->w >> sm), sh = std::max(1u, st->h >> sm);
                        if (sw == dt->w && sh == dt->h) { start_src = sm; break; }
                    }
                    const uint32_t copy_mips = std::min(st->levels - start_src, nm);
                    if (copy_mips > 0u) {
                        lt.transition_range(vk, cmd, st->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, start_src, copy_mips, 0, st->layers);
                        lt.transition_range(vk, cmd, dt->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, start_dst, copy_mips, 0, dt->layers);
                        std::vector<VkImageCopy> copies;
                        copies.reserve(copy_mips);
                        for (uint32_t m_i = 0; m_i < copy_mips; ++m_i) {
                            const uint32_t mw = std::max(1u, dt->w >> (start_dst + m_i));
                            const uint32_t mh = std::max(1u, dt->h >> (start_dst + m_i));
                            VkImageCopy ic{};
                            ic.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, start_src + m_i, 0, st->layers};
                            ic.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, start_dst + m_i, 0, dt->layers};
                            ic.extent = {mw, mh, 1};
                            copies.push_back(ic);
                        }
                        vk.cmd_copy_image(cmd, st->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                          dt->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                          uint32_t(copies.size()), copies.data());
                        lt.transition_range(vk, cmd, st->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, start_src, copy_mips, 0, st->layers);
                        lt.transition_range(vk, cmd, dt->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, start_dst, copy_mips, 0, dt->layers);
                        st->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                        dt->layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                    }
                }
            }
            break;
        }
        case 43: { /* Clear(this, cnt, rects, flags, color, z, stencil) */
            argc = 7;
            if (g_r.cfg.prepass_opt != 0) {
                auto crt = g_r.surfs.find(g_r.cur_rt_surf_id[0]);
                if (crt != g_r.surfs.end() && is_prepass_07_rt(crt->second)) {
                    if (crt->second.tex_id) g_r.prepass07_tex_id = crt->second.tex_id;
                    break;
                }
            }
            const uint32_t fl = args[3];
            float cz = 1.0f;
            std::memcpy(&cz, &args[5], 4);
            if (args[1] > 0 && args[2] != 0 && mem_ok(args[2]) && g_r.dev->vk().cmd_clear_attachments) {
                ++g_r.dbg_clear_rects;
                if (ensure_active_rp()) {
                    const uint32_t col = args[4];
                    const float ca = float((col >> 24) & 0xFFu) / 255.f;
                    const float cr = float((col >> 16) & 0xFFu) / 255.f;
                    const float cg = float((col >> 8) & 0xFFu) / 255.f;
                    const float cb = float(col & 0xFFu) / 255.f;
                    VkClearAttachment atts[3]{};
                    uint32_t n_att = 0;
                    if (fl & 1u) {
                        for (uint8_t ci = 0; ci < g_r.active_rp_color_cnt && ci < 2u; ++ci) {
                            auto& a = atts[n_att++];
                            a.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                            a.colorAttachment = ci;
                            a.clearValue.color = {{cr, cg, cb, ca}};
                        }
                    }
                    if ((fl & 6u) && g_r.active_rp_d_fmt != VK_FORMAT_UNDEFINED) {
                        VkImageAspectFlags dmask = 0;
                        if (fl & 2u) dmask |= VK_IMAGE_ASPECT_DEPTH_BIT;
                        if ((fl & 4u) && fmt_has_stencil(g_r.active_rp_d_fmt)) dmask |= VK_IMAGE_ASPECT_STENCIL_BIT;
                        if (dmask) {
                            auto& a = atts[n_att++];
                            a.aspectMask = dmask;
                            a.clearValue.depthStencil = {cz, args[6]};
                        }
                    }
                    std::vector<VkClearRect> rects;
                    const uint32_t rc = std::min(args[1], 64u);
                    rects.reserve(rc);
                    for (uint32_t ri = 0; ri < rc && mem_ok(args[2] + ri * 16u + 12u); ++ri) {
                        const uint32_t p = args[2] + ri * 16u;
                        const int32_t x0 = std::clamp<int32_t>(int32_t(mr32(p + 0)), 0, int32_t(g_r.active_rp_w));
                        const int32_t y0 = std::clamp<int32_t>(int32_t(mr32(p + 4)), 0, int32_t(g_r.active_rp_h));
                        const int32_t x1 = std::clamp<int32_t>(int32_t(mr32(p + 8)), 0, int32_t(g_r.active_rp_w));
                        const int32_t y1 = std::clamp<int32_t>(int32_t(mr32(p + 12)), 0, int32_t(g_r.active_rp_h));
                        if (x1 > x0 && y1 > y0) {
                            rects.push_back({{{x0, y0}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}}, 0u, 1u});
                        }
                    }
                    if (n_att > 0u && !rects.empty()) {
                        sync_cmd_q();
                        g_r.dev->vk().cmd_clear_attachments(g_r.dev->active_cmd(), n_att, atts,
                                                            uint32_t(rects.size()), rects.data());
                    }
                }
                break;
            }
            if (fl & 1u) { g_r.pending_clear_c = true; g_r.clear_color_argb = args[4]; }
            if (fl & 2u) { g_r.pending_clear_d = true; g_r.clear_z = cz; }
            if (fl & 4u) { g_r.pending_clear_s = true; g_r.clear_stencil = args[6]; }
            break;
        }
        case 34: { /* StretchRect(this, pSrc, pSrcRect, pDst, pDstRect, Filter) */
            ++g_r.dbg_stretch_rect;
            uint32_t sid = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            uint32_t did = (args[3] && mem_ok(args[3] + 4)) ? mr32(args[3] + 4) : 0u;
            auto sit = g_r.surfs.find(sid);
            auto dit = g_r.surfs.find(did);
            if (sit != g_r.surfs.end() && dit != g_r.surfs.end() && sit->second.image && dit->second.image) {
                auto& ss = sit->second;
                auto& ds = dit->second;
                if (g_r.env.log_fn && g_r.dbg_stretch_rect <= 8u) {
                    char sb[160];
                    std::snprintf(sb, sizeof(sb), "ps_vk_sr#%u %ux%u(fmt=%u,bb=%d) -> %ux%u(fmt=%u,bb=%d) flt=%u",
                                  g_r.dbg_stretch_rect, ss.w, ss.h, ss.d3d_fmt, int(ss.is_backbuffer),
                                  ds.w, ds.h, ds.d3d_fmt, int(ds.is_backbuffer), args[5]);
                    g_r.env.log_fn(sb);
                }
                if (!(ss.image == ds.image && ss.level == ds.level && ss.face == ds.face)) {
                    ensure_frame_open();
                    if (g_r.frame_open) {
                        end_active_rp();
                        int32_t sx0 = 0, sy0 = 0, sx1 = int32_t(ss.w), sy1 = int32_t(ss.h);
                        int32_t dx0 = 0, dy0 = 0, dx1 = int32_t(ds.w), dy1 = int32_t(ds.h);
                        if (args[2] && mem_ok(args[2] + 12u)) {
                            sx0 = int32_t(mr32(args[2])); sy0 = int32_t(mr32(args[2] + 4));
                            sx1 = int32_t(mr32(args[2] + 8)); sy1 = int32_t(mr32(args[2] + 12));
                        }
                        if (args[4] && mem_ok(args[4] + 12u)) {
                            dx0 = int32_t(mr32(args[4])); dy0 = int32_t(mr32(args[4] + 4));
                            dx1 = int32_t(mr32(args[4] + 8)); dy1 = int32_t(mr32(args[4] + 12));
                        }
                        const bool same_ext = (sx1 > sx0 && sy1 > sy0 && dx1 > dx0 && dy1 > dy0 &&
                                               (sx1 - sx0) == (dx1 - dx0) && (sy1 - sy0) == (dy1 - dy0));
                        const bool both_ds = ss.is_ds && ds.is_ds;
                        const bool use_copy = both_ds && ss.vk_fmt == ds.vk_fmt && same_ext;
                        const VkImageAspectFlags sa = ss.is_ds
                            ? (fmt_has_stencil(ss.vk_fmt) && use_copy
                                   ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                                   : VK_IMAGE_ASPECT_DEPTH_BIT)
                            : VK_IMAGE_ASPECT_COLOR_BIT;
                        const VkImageAspectFlags da = ds.is_ds
                            ? (fmt_has_stencil(ds.vk_fmt) && use_copy
                                   ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                                   : VK_IMAGE_ASPECT_DEPTH_BIT)
                            : VK_IMAGE_ASPECT_COLOR_BIT;
                        sync_cmd_q();
                        const auto& vk = g_r.dev->vk();
                        VkCommandBuffer cmd = g_r.dev->active_cmd();
                        auto& lt = g_r.dev->layouts();
                        lt.transition_range(vk, cmd, ss.image, sa, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, ss.level, 1, ss.face, 1);
                        lt.transition_range(vk, cmd, ds.image, da, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, ds.level, 1, ds.face, 1);
                        if (use_copy) {
                            VkImageCopy ic{};
                            ic.srcSubresource = {sa, ss.level, ss.face, 1};
                            ic.srcOffset = {sx0, sy0, 0};
                            ic.dstSubresource = {da, ds.level, ds.face, 1};
                            ic.dstOffset = {dx0, dy0, 0};
                            ic.extent = {uint32_t(sx1 - sx0), uint32_t(sy1 - sy0), 1};
                            vk.cmd_copy_image(cmd, ss.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                              ds.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &ic);
                        } else {
                            VkImageBlit bl{};
                            bl.srcSubresource = {sa, ss.level, ss.face, 1};
                            bl.srcOffsets[0] = {sx0, sy0, 0}; bl.srcOffsets[1] = {sx1, sy1, 1};
                            bl.dstSubresource = {da, ds.level, ds.face, 1};
                            bl.dstOffsets[0] = {dx0, dy0, 0}; bl.dstOffsets[1] = {dx1, dy1, 1};
                            const VkFilter flt = (ss.is_ds || ds.is_ds || args[5] != 2u) ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
                            vk.cmd_blit_image(cmd, ss.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                              ds.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, flt);
                        }
                        ss.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
                        ds.layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                        ++g_r.dbg_stretch_ok;
                    }
                }
            }
            break;
        }
        case 35: { /* ColorFill(this, pSurface, pRect, Color) */
            argc = 4;
            ++g_r.dbg_color_fill;
            const uint32_t sid = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            GpuSurface* sf = find_surf(sid);
            if (sf && sf->image && !sf->is_ds) {
                const uint32_t col = args[3];
                const float ca = float((col >> 24) & 0xFFu) / 255.f;
                const float cr = float((col >> 16) & 0xFFu) / 255.f;
                const float cg = float((col >> 8) & 0xFFu) / 255.f;
                const float cb = float(col & 0xFFu) / 255.f;
                ensure_frame_open();
                if (g_r.frame_open) {
                    end_active_rp();
                    sync_cmd_q();
                    const auto& vk = g_r.dev->vk();
                    VkCommandBuffer cmd = g_r.dev->active_cmd();
                    auto& lt = g_r.dev->layouts();
                    if (args[2] && mem_ok(args[2] + 12u) && vk.cmd_clear_attachments) {
                        const int32_t x0 = std::clamp<int32_t>(int32_t(mr32(args[2] + 0)), 0, int32_t(sf->w));
                        const int32_t y0 = std::clamp<int32_t>(int32_t(mr32(args[2] + 4)), 0, int32_t(sf->h));
                        const int32_t x1 = std::clamp<int32_t>(int32_t(mr32(args[2] + 8)), 0, int32_t(sf->w));
                        const int32_t y1 = std::clamp<int32_t>(int32_t(mr32(args[2] + 12)), 0, int32_t(sf->h));
                        if (x1 > x0 && y1 > y0) {
                            const bool undef = (lt.get(sf->image, sf->level, sf->face) == VK_IMAGE_LAYOUT_UNDEFINED);
                            if (!undef) {
                                lt.transition_range(vk, cmd, sf->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, sf->level, 1, sf->face, 1);
                            }
                            RpKey rpk{};
                            rpk.c_fmt = sf->vk_fmt;
                            rpk.load_c = undef ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
                            rpk.store_c = VK_ATTACHMENT_STORE_OP_STORE;
                            rpk.load_d = VK_ATTACHMENT_LOAD_OP_DONT_CARE; rpk.store_d = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                            rpk.load_s = VK_ATTACHMENT_LOAD_OP_DONT_CARE; rpk.store_s = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                            rpk.load_c1 = VK_ATTACHMENT_LOAD_OP_DONT_CARE; rpk.store_c1 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                            VkRenderPass rp = get_or_create_rp(rpk);
                            VkFramebuffer fb = rp ? get_or_create_fb({rp, sf->view, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, sf->w, sf->h}) : VK_NULL_HANDLE;
                            if (rp && fb) {
                                VkClearValue cv{};
                                cv.color = {{0.f, 0.f, 0.f, 0.f}};
                                VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
                                bi.renderPass = rp; bi.framebuffer = fb; bi.renderArea = {{0, 0}, {sf->w, sf->h}};
                                bi.clearValueCount = 1; bi.pClearValues = &cv;
                                vk.cmd_begin_render_pass(cmd, &bi, VK_SUBPASS_CONTENTS_INLINE);
                                VkClearAttachment att{};
                                att.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                                att.colorAttachment = 0;
                                att.clearValue.color = {{cr, cg, cb, ca}};
                                VkClearRect rect{{{x0, y0}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}}, 0u, 1u};
                                vk.cmd_clear_attachments(cmd, 1, &att, 1, &rect);
                                vk.cmd_end_render_pass(cmd);
                                lt.set_range(sf->image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, sf->level, 1, sf->face, 1);
                                sf->layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                                reset_draw_cmd_cache();
                            }
                        }
                    } else {
                        lt.transition_range(vk, cmd, sf->image, VK_IMAGE_ASPECT_COLOR_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, sf->level, 1, sf->face, 1);
                        VkClearColorValue ccv{{cr, cg, cb, ca}};
                        VkImageSubresourceRange rg{VK_IMAGE_ASPECT_COLOR_BIT, sf->level, 1, sf->face, 1};
                        vk.cmd_clear_color_image(cmd, sf->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &ccv, 1, &rg);
                        sf->layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                    }
                }
            }
            break;
        }
        case 47: /* SetViewport */
            argc = 2;
            if (mem_ok(args[1])) {
                float min_z = 0.f, max_z = 1.f;
                if (mem_ok(args[1] + 20u)) {
                    std::memcpy(&min_z, g_r.env.guest_mem + args[1] + 16u, 4);
                    std::memcpy(&max_z, g_r.env.guest_mem + args[1] + 20u, 4);
                    if (!(min_z >= 0.f && min_z <= 1.f)) min_z = 0.f;
                    if (!(max_z >= 0.f && max_z <= 1.f)) max_z = 1.f;
                }
                g_r.vp = Device::make_d3d9_viewport(
                    float(mr32(args[1] + 0)), float(mr32(args[1] + 4)),
                    float(mr32(args[1] + 8)), float(mr32(args[1] + 12)), min_z, max_z);
            }
            break;
        case 57: argc = 3; ps_vk_router_set_rs(args[1], args[2]); break;
        case 58: { /* GetRenderState(this, rs, pVal) */
            ++g_r.dbg_get_rs;
            uint32_t rs = args[1], v = 0u;
            if (rs < 256u && g_r.rs_shadow_valid[rs]) {
                v = g_r.rs_shadow[rs];
            } else {
                switch (rs) {
                case 7: v = 1; break; case 8: v = 3; break; case 14: v = 1; break;
                case 19: v = 2; break; case 20: v = 1; break; case 22: v = 3; break;
                case 23: v = 4; break; case 25: v = 8; break; case 53: case 54: case 55: v = 1; break;
                case 56: v = 8; break; case 58: case 59: v = 0xFFu; break; case 168: case 190: v = 0xFu; break;
                case 186: case 187: case 188: v = 1; break; case 189: v = 8; break; case 193: v = 0xFFFFFFFFu; break;
                case 171: case 209: v = 1; break; case 207: v = 2; break; case 208: v = 1; break;
                default: v = 0; break;
                }
            }
            if (mem_ok(args[2])) mr32(args[2]) = v;
            break;
        }
        case 59: { /* CreateStateBlock(this, type, ppSB) */
            ++g_r.dbg_sb_cr;
            uint32_t sbid = g_r.next_id++;
            StateBlockRec rec{};
            if (args[1] == 1u || args[1] == 2u) { /* ALL / PIXELSTATE */
                for (uint32_t r = 0; r < 256u; ++r) {
                    if (g_r.rs_shadow_valid[r]) {
                        rec.rs_val[r] = g_r.rs_shadow[r];
                        rec.rs_mask[r >> 6] |= (1ull << (r & 63u));
                    }
                }
                for (uint32_t s = 0; s < 8u; ++s) {
                    rec.tex_obj[s] = g_r.bound_tex_obj[s];
                    rec.tex_mask |= uint8_t(1u << s);
                    rec.samp[s] = g_r.bound_samp[s];
                    rec.samp_mask |= uint8_t(1u << s);
                    rec.samp_is_shadow[s] = g_r.dev->draw_state().samp_is_shadow[s];
                }
                rec.ps_obj = g_r.bound_ps_obj; rec.has_ps = true;
                rec.ps_null_explicit = g_r.dev->draw_state().ps_null_explicit;
            }
            if (args[1] == 1u || args[1] == 3u) { /* ALL / VERTEXSTATE */
                rec.vs_obj = g_r.bound_vs_obj; rec.has_vs = true;
                rec.vdecl_id = g_r.bound_vdecl_id; rec.has_vdecl = true;
            }
            g_r.state_blocks.emplace(sbid, rec);
            if (mem_ok(args[2])) mr32(args[2]) = make_guest_obj(CK_SB, 6, sbid);
            break;
        }
        case 60: { /* BeginStateBlock */
            ++g_r.dbg_sb_beg;
            g_r.recording_sb_id = g_r.next_id++;
            g_r.state_blocks[g_r.recording_sb_id] = StateBlockRec{};
            break;
        }
        case 61: { /* EndStateBlock */
            ++g_r.dbg_sb_end;
            uint32_t sbid = g_r.recording_sb_id;
            g_r.recording_sb_id = 0;
            if (!sbid) { sbid = g_r.next_id++; g_r.state_blocks[sbid] = StateBlockRec{}; }
            if (mem_ok(args[1])) mr32(args[1]) = make_guest_obj(CK_SB, 6, sbid);
            break;
        }
        case 64: /* GetTexture */
            if (mem_ok(args[2])) mr32(args[2]) = (args[1] < 8) ? g_r.bound_tex_obj[args[1]] : 0u;
            break;
        case 65: /* SetTexture */
            argc = 3;
            if (args[1] < 8) {
                if (g_r.recording_sb_id) {
                    auto& sb = g_r.state_blocks[g_r.recording_sb_id];
                    sb.tex_obj[args[1]] = args[2];
                    sb.tex_mask |= uint8_t(1u << args[1]);
                } else {
                    g_r.bound_tex_obj[args[1]] = args[2];
                }
            }
            break;
        case 69: /* SetSamplerState */
            argc = 4;
            if (args[1] < 8) {
                SamplerKey* sp = g_r.recording_sb_id
                    ? &g_r.state_blocks[g_r.recording_sb_id].samp[args[1]]
                    : &g_r.bound_samp[args[1]];
                if (g_r.recording_sb_id) {
                    auto& sb = g_r.state_blocks[g_r.recording_sb_id];
                    if ((sb.samp_mask & (1u << args[1])) == 0) *sp = g_r.bound_samp[args[1]];
                    sb.samp_mask |= uint8_t(1u << args[1]);
                }
                if (args[2] == 1) sp->addr_u = uint8_t(args[3]);
                else if (args[2] == 2) sp->addr_v = uint8_t(args[3]);
                else if (args[2] == 3) sp->addr_w = uint8_t(args[3]);
                else if (args[2] == 4) sp->border_argb = args[3];
                else if (args[2] == 5) sp->mag_filter = uint8_t(args[3]);
                else if (args[2] == 6) sp->min_filter = uint8_t(args[3]);
                else if (args[2] == 7) sp->mip_filter = uint8_t(args[3]);
                else if (args[2] == 8) sp->lod_bias_bits = args[3];
                else if (args[2] == 9) sp->min_lod = uint8_t(std::min<uint32_t>(args[3], 15u));
                else if (args[2] == 10) sp->max_aniso = uint8_t(std::clamp<uint32_t>(args[3], 1u, 16u));
            }
            break;
        case 75: /* SetScissorRect */
            argc = 2;
            if (mem_ok(args[1])) {
                int32_t l = int32_t(mr32(args[1] + 0)), t = int32_t(mr32(args[1] + 4));
                int32_t r = int32_t(mr32(args[1] + 8)), b = int32_t(mr32(args[1] + 12));
                g_r.scissor = {{l, t}, {uint32_t(std::max(0, r - l)), uint32_t(std::max(0, b - t))}};
            }
            break;
        case 81: argc = 4; issue_draw(args[1], false, args[2], 0, 0, args[3]); break; /* DrawPrimitive */
        case 82: argc = 7; issue_draw(args[1], true, args[2], args[4], args[5], args[6]); break; /* DrawIndexedPrimitive */
        case 83: { /* DrawPrimitiveUP */
            argc = 5;
            uint32_t up_vc = args[2] * 3u;
            if (args[1] == 5u || args[1] == 6u) up_vc = args[2] + 2u;
            else if (args[1] == 3u) up_vc = args[2] + 1u;
            else if (args[1] == 2u) up_vc = args[2] * 2u;
            else if (args[1] == 1u) up_vc = args[2];
            if (mem_ok(args[3])) issue_draw(args[1], false, 0, up_vc, 0, args[2], g_r.env.guest_mem + args[3], args[4]);
            break;
        }
        case 84: /* DrawIndexedPrimitiveUP */
            argc = 9;
            if (mem_ok(args[7]) && mem_ok(args[5]))
                issue_draw(args[1], true, 0, args[3], 0, args[4], g_r.env.guest_mem + args[7], args[8],
                           g_r.env.guest_mem + args[5], args[6] == 102u);
            break;
        case 86: { /* CreateVertexDeclaration */
            argc = 3;
            std::vector<D3D9VertexElement> elems;
            uint32_t p = args[1];
            for (int i = 0; i < 32 && mem_ok(p + 8u); ++i, p += 8u) {
                uint16_t stream = mr16(p);
                if (stream == 0xFFu) break;
                D3D9VertexElement el{};
                el.stream = stream;
                el.offset = mr16(p + 2u);
                el.type = g_r.env.guest_mem[p + 4u];
                el.method = g_r.env.guest_mem[p + 5u];
                el.usage = g_r.env.guest_mem[p + 6u];
                el.usage_index = g_r.env.guest_mem[p + 7u];
                elems.push_back(el);
            }
            const uint32_t zero_strides[4]{};
            uint16_t vid = g_r.dev->pipelines().register_vertex_decl(
                elems.data(), static_cast<uint32_t>(elems.size()), zero_strides, g_r.dev->caps());
            uint32_t id = g_r.next_id++;
            g_r.vdecls.emplace(id, vid);
            g_r.vdecl_dbg.emplace(vid, VdeclDbgInfo{elems});
            if (mem_ok(args[2])) mr32(args[2]) = make_guest_obj(CK_VDECL, 5, id);
            break;
        }
        case 87: argc = 2; ps_vk_router_set_vertex_decl(args[1]); break;
        case 89: argc = 2; ++g_r.dbg_set_fvf; break; /* SetFVF */
        case 91: case 106: { /* CreateVertexShader / CreatePixelShader */
            argc = 3;
            uint8_t p8[8]{};
            if (mem_ok(args[1])) {
                size_t trim = FxRuntime::trim_dxso_len(g_r.env.guest_mem + args[1], 65536u);
                FxRuntime::sha1_prefix8(g_r.env.guest_mem + args[1], trim, p8);
            }
            uint16_t sid = g_r.dev->resources().lookup_shader_id_by_sha1(p8);
            uint32_t id = g_r.next_id++;
            g_r.shaders.emplace(id, sid);
            reg_shader(id, sid);
            if (mem_ok(args[2])) mr32(args[2]) = make_guest_obj(CK_SHADER, 5, id);
            break;
        }
        case 92: { /* SetVertexShader */
            argc = 2; g_r.bound_vs_obj = args[1];
            uint32_t id = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            const uint16_t sid = find_shader(id);
            auto& ds = g_r.dev->draw_state();
            ds.vs_id = sid;
            ds.pipe_key.vs_id = sid;
            break;
        }
        case 107: { /* SetPixelShader */
            argc = 2;
            g_r.bound_ps_obj = args[1];
            uint32_t id = (args[1] && mem_ok(args[1] + 4)) ? mr32(args[1] + 4) : 0u;
            const uint16_t sid = find_shader(id);
            auto& ds = g_r.dev->draw_state();
            ds.ps_id = sid;
            ds.pipe_key.ps_id = sid;
            ds.ps_null_explicit = (args[1] == 0u);
            for (uint32_t i = 0; i < 8u; ++i) {
                ds.tex_handle[i] = 0u;
                ds.samp_mask[i] = 0u;
                ds.samp_is_shadow[i] = 0u;
            }
            ds.fx_tex_set_mask = 0u;
            ds.fx_samp_emitted_mask = 0u;
            const auto* ps_e = g_r.dev->resources().get_shader_entry(sid);
            ds.samp_used_mask = ps_e ? ps_e->sampler_mask : 0u;
            break;
        }
        case 94: /* SetVertexShaderConstantF */
            argc = 4;
            if (args[3] > 0u && args[1] + args[3] <= 256u && mem_ok(args[2])) {
                auto& ds = g_r.dev->draw_state();
                const size_t nbytes = size_t(args[3]) * 16u;
                float* dst = ds.vs_const + args[1] * 4u;
                const void* src = g_r.env.guest_mem + args[2];
                if (std::memcmp(dst, src, nbytes) != 0) {
                    std::memcpy(dst, src, nbytes);
                    for (uint32_t k = 0; k < args[3]; ++k) ds.vs_slot_pv[args[1] + k] = nullptr;
                    mark_c_dirty(ds.vs_dirty_mask, args[1], args[3]);
                }
                ds.vs_c_count = std::max(ds.vs_c_count, args[1] + args[3]);
            }
            break;
        case 109: /* SetPixelShaderConstantF */
            argc = 4;
            if (args[3] > 0u && args[1] + args[3] <= 256u && mem_ok(args[2])) {
                auto& ds = g_r.dev->draw_state();
                const size_t nbytes = size_t(args[3]) * 16u;
                float* dst = ds.ps_const + args[1] * 4u;
                const void* src = g_r.env.guest_mem + args[2];
                if (std::memcmp(dst, src, nbytes) != 0) {
                    std::memcpy(dst, src, nbytes);
                    for (uint32_t k = 0; k < args[3]; ++k) ds.ps_slot_pv[args[1] + k] = nullptr;
                    mark_c_dirty(ds.ps_dirty_mask, args[1], args[3]);
                }
                ds.ps_c_count = std::max(ds.ps_c_count, args[1] + args[3]);
            }
            break;
        case 100: argc = 5; ps_vk_router_set_stream_source(args[1], args[2], args[3], args[4]); break;
        case 104: argc = 2; ps_vk_router_set_indices(args[1]); break;
        case 118: /* CreateQuery(this, type, ppQuery) */
            if (args[2] && mem_ok(args[2])) {
                uint32_t id = g_r.next_id++;
                mr32(args[2]) = make_guest_obj(CK_QUERY, 8, (args[1] << 24) | (id & 0xFFFFFFu));
            }
            break;
        default: hr = kD3dOk; break;
        }
    } else if (kind == CK_QUERY) {
        const uint32_t qh = (args[0] && mem_ok(args[0] + 4)) ? mr32(args[0] + 4) : 0u;
        const uint32_t qtype = qh >> 24;
        if (m == 4) hr = qtype; /* GetType */
        else if (m == 5) hr = (qtype == 8u) ? 4u : 8u; /* GetDataSize (EVENT=BOOL=4B) */
        else if (m == 6) hr = kD3dOk; /* Issue */
        else if (m == 7) { /* GetData(this, pData, dwSize, flags) -> ready=1 */
            if (args[1] && args[2] && mem_ok(args[1])) {
                std::memset(g_r.env.guest_mem + args[1], 0, std::min(args[2], 64u));
                if (qtype == 8u && args[2] >= 4u) mr32(args[1]) = 1u; /* TRUE = signaled */
            }
            hr = kD3dOk; /* S_OK */
        }
    } else if (kind == CK_SB) {
        static const uint8_t kSbArgc[6] = {3,1,1,2,1,1};
        if (m < 6) argc = kSbArgc[m];
        const uint32_t sbid = (args[0] && mem_ok(args[0] + 4)) ? mr32(args[0] + 4) : 0u;
        auto sit = g_r.state_blocks.find(sbid);
        if (sit != g_r.state_blocks.end()) {
            auto& sb = sit->second;
            if (m == 4) { /* Capture */
                ++g_r.dbg_sb_cap;
                for (uint32_t w = 0; w < 4u; ++w) {
                    uint64_t mask = sb.rs_mask[w];
                    while (mask) {
                        uint32_t b = uint32_t(__builtin_ctzll(mask));
                        mask &= mask - 1ull;
                        uint32_t r = w * 64u + b;
                        if (g_r.rs_shadow_valid[r]) sb.rs_val[r] = g_r.rs_shadow[r];
                    }
                }
                for (uint32_t s = 0; s < 8u; ++s) {
                    if (sb.tex_mask & (1u << s)) sb.tex_obj[s] = g_r.bound_tex_obj[s];
                    if (sb.samp_mask & (1u << s)) sb.samp[s] = g_r.bound_samp[s];
                }
                if (sb.has_vs) sb.vs_obj = g_r.bound_vs_obj;
                if (sb.has_ps) {
                    sb.ps_obj = g_r.bound_ps_obj;
                    sb.ps_null_explicit = g_r.dev->draw_state().ps_null_explicit;
                    for (uint32_t s = 0; s < 8u; ++s) {
                        sb.samp_is_shadow[s] = g_r.dev->draw_state().samp_is_shadow[s];
                    }
                }
                if (sb.has_vdecl) sb.vdecl_id = g_r.bound_vdecl_id;
                if (sb.has_scissor_en) sb.scissor_en = g_r.scissor_en;
            } else if (m == 5) { /* Apply */
                ++g_r.dbg_sb_app;
                for (uint32_t w = 0; w < 4u; ++w) {
                    uint64_t mask = sb.rs_mask[w];
                    while (mask) {
                        uint32_t b = uint32_t(__builtin_ctzll(mask));
                        mask &= mask - 1ull;
                        uint32_t r = w * 64u + b;
                        ps_vk_router_set_rs(r, sb.rs_val[r]);
                    }
                }
                for (uint32_t s = 0; s < 8u; ++s) {
                    if (sb.tex_mask & (1u << s)) g_r.bound_tex_obj[s] = sb.tex_obj[s];
                    if (sb.samp_mask & (1u << s)) g_r.bound_samp[s] = sb.samp[s];
                }
                if (sb.has_vs) {
                    g_r.bound_vs_obj = sb.vs_obj;
                    uint32_t id = (sb.vs_obj && mem_ok(sb.vs_obj + 4)) ? mr32(sb.vs_obj + 4) : 0u;
                    const uint16_t sid = find_shader(id);
                    g_r.dev->draw_state().vs_id = sid;
                    g_r.dev->draw_state().pipe_key.vs_id = sid;
                }
                if (sb.has_ps) {
                    g_r.bound_ps_obj = sb.ps_obj;
                    uint32_t id = (sb.ps_obj && mem_ok(sb.ps_obj + 4)) ? mr32(sb.ps_obj + 4) : 0u;
                    const uint16_t sid = find_shader(id);
                    auto& ds = g_r.dev->draw_state();
                    ds.ps_id = sid;
                    ds.pipe_key.ps_id = sid;
                    ds.ps_null_explicit = (sid == 0u) && sb.ps_null_explicit;
                    for (uint32_t i = 0; i < 8u; ++i) {
                        ds.tex_handle[i] = 0u;
                        ds.samp_mask[i] = 0u;
                        ds.samp_is_shadow[i] = sb.samp_is_shadow[i];
                    }
                    ds.fx_tex_set_mask = 0u;
                    ds.fx_samp_emitted_mask = 0u;
                    const auto* ps_e = g_r.dev->resources().get_shader_entry(sid);
                    ds.samp_used_mask = ps_e ? ps_e->sampler_mask : 0u;
                }
                if (sb.has_vdecl) g_r.bound_vdecl_id = sb.vdecl_id;
                if (sb.has_scissor_en) g_r.scissor_en = sb.scissor_en;
            }
        }
        hr = kD3dOk;
    } else if (kind == CK_VB || kind == CK_IB) {
        uint32_t id = (args[0] && mem_ok(args[0] + 4)) ? mr32(args[0] + 4) : 0u;
        GpuBuffer* bp = find_buf(id);
        if (m == 1 && bp) { /* AddRef */
            hr = ++bp->ref_cnt;
        } else if (m == 2 && bp) { /* Release */
            if (bp->ref_cnt > 0u) --bp->ref_cnt;
            hr = bp->ref_cnt;
            if (hr == 0u) try_free_buffer(id);
        } else if (m == 11) { /* Lock(this, off, size, ppb, flags) */
            if (bp && mem_ok(args[3])) {
                auto& b = *bp;
                uint32_t off = (args[1] < b.size) ? args[1] : 0u;
                uint32_t sz = (args[2] == 0u || off + args[2] > b.size) ? (b.size - off) : args[2];
                b.lock_off = off;
                b.lock_size = sz;
                b.lock_flags = args[4];
                mr32(args[3]) = b.guest_shadow + off;
            }
        } else if (m == 12) { /* Unlock */
            if (bp && bp->guest_shadow) {
                auto& b = *bp;
                const uint32_t off = (b.lock_off < b.size) ? b.lock_off : 0u;
                const uint32_t sz = (b.lock_size > 0u && off + b.lock_size <= b.size) ? b.lock_size : (b.size - off);
                const bool is_noow = (b.lock_flags & 0x1000u) != 0u;    /* D3DLOCK_NOOVERWRITE */
                const bool is_disc = (b.lock_flags & 0x2000u) != 0u;    /* D3DLOCK_DISCARD */
                if (b.ever_drawn) b.is_dynamic = true;
                if (b.is_dynamic) {
                    for (int k = 0; k < 3; ++k) {
                        if (is_disc) {
                            b.dirty_lo[k] = 0u;
                            b.dirty_hi[k] = b.size;
                            b.slot_need_full[k] = true;
                            b.slot_all_noow[k] = false;
                        } else {
                            if (off < b.dirty_lo[k]) b.dirty_lo[k] = off;
                            if (off + sz > b.dirty_hi[k]) b.dirty_hi[k] = off + sz;
                            if (!is_noow) b.slot_all_noow[k] = false;
                        }
                    }
                    ++b.cpu_gen;
                } else if (b.mapped) {
                    std::memcpy(b.mapped + off, g_r.env.guest_mem + b.guest_shadow + off, sz);
                    g_r.dev->alloc().flush_range(g_r.dev->vk(), g_r.dev->device(), b.mem_alloc, off, sz);
                }
                b.lock_off = 0;
                b.lock_size = 0;
                b.lock_flags = 0;
            }
        } else if (m == 13) { /* GetDesc */
            if (bp && mem_ok(args[1])) {
                mr32(args[1] + 0) = bp->is_index ? bp->fmt : 0u;
                mr32(args[1] + 4) = bp->is_index ? 7u : 6u; /* D3DRTYPE_INDEXBUFFER / VERTEXBUFFER */
                mr32(args[1] + 8) = bp->usage;
                mr32(args[1] + 12) = 1u; /* MANAGED */
                mr32(args[1] + 16) = bp->size;
                mr32(args[1] + 20) = 0u;
            }
        }
    } else if (kind == CK_SURF) {
        uint32_t id = (args[0] && mem_ok(args[0] + 4)) ? mr32(args[0] + 4) : 0u;
        auto it = g_r.surfs.find(id);
        if (m == 1 && it != g_r.surfs.end()) { /* AddRef */
            hr = ++it->second.ref_cnt;
        } else if (m == 2 && it != g_r.surfs.end()) { /* Release */
            if (it->second.ref_cnt > 0u) --it->second.ref_cnt;
            hr = it->second.ref_cnt;
            if (hr == 0u) try_free_surface(id);
        } else if (m == 12 && it != g_r.surfs.end() && mem_ok(args[1])) { /* GetDesc */
            mr32(args[1] + 0) = it->second.d3d_fmt;
            mr32(args[1] + 4) = 1u; /* D3DRTYPE_SURFACE */
            mr32(args[1] + 8) = it->second.is_ds ? 2u : 1u;
            mr32(args[1] + 12) = 0u; /* DEFAULT */
            mr32(args[1] + 16) = 0u;
            mr32(args[1] + 20) = 0u;
            mr32(args[1] + 24) = it->second.w;
            mr32(args[1] + 28) = it->second.h;
        } else if (m == 13 && it != g_r.surfs.end() && it->second.tex_id != 0) { /* LockRect(this, pLockedRect, pRect, Flags) */
            auto tit = g_r.texs.find(it->second.tex_id);
            if (tit != g_r.texs.end()) {
                ++g_r.dbg_surf_lk;
                const uint32_t lvl = it->second.level, face = it->second.face;
                const uint32_t mw = std::max(1u, tit->second.w >> lvl);
                const uint32_t mh = std::max(1u, tit->second.h >> lvl);
                const uint32_t pitch = calc_pitch(tit->second.d3d_fmt, mw, false);
                const uint32_t bpp = d3dfmt_bpp(tit->second.d3d_fmt);
                const uint32_t sz = (bpp == 0u) ? pitch * ((mh + 3u) / 4u) : pitch * mh;
                auto& pl = tit->second.pending_locks[(face << 8) | lvl];
                pl.level = lvl; pl.face = face; pl.pitch = pitch; pl.size = sz;
                pl.readonly = (args[3] & 0x10u) != 0u;
                pl.has_rect = false;
                uint32_t byte_off = 0u;
                if (args[2] && mem_ok(args[2] + 12u)) {
                    const uint32_t rx0 = std::min<uint32_t>(mr32(args[2] + 0), mw);
                    const uint32_t ry0 = std::min<uint32_t>(mr32(args[2] + 4), mh);
                    const uint32_t rx1 = std::min<uint32_t>(mr32(args[2] + 8), mw);
                    const uint32_t ry1 = std::min<uint32_t>(mr32(args[2] + 12), mh);
                    if (rx1 > rx0 && ry1 > ry0) {
                        pl.has_rect = (rx0 > 0u || ry0 > 0u || rx1 < mw || ry1 < mh);
                        pl.rx0 = rx0; pl.ry0 = ry0; pl.rx1 = rx1; pl.ry1 = ry1;
                        if (bpp > 0u) byte_off = ry0 * pitch + rx0 * bpp;
                        else {
                            const uint32_t bb = (tit->second.d3d_fmt == 0x31545844u) ? 8u : 16u;
                            byte_off = (ry0 / 4u) * pitch + (rx0 / 4u) * bb;
                        }
                    }
                }
                if (!pl.guest_va || pl.cap < sz) {
                    if (pl.guest_va && g_r.env.gh_free) g_r.env.gh_free(pl.guest_va);
                    pl.guest_va = g_r.env.gh_alloc(sz, 0, 16);
                    pl.cap = pl.guest_va ? sz : 0u;
                }
                if (mem_ok(args[1])) {
                    mr32(args[1] + 0) = pitch;
                    mr32(args[1] + 4) = pl.guest_va ? (pl.guest_va + byte_off) : 0u;
                }
            }
        } else if (m == 14 && it != g_r.surfs.end() && it->second.tex_id != 0) { /* UnlockRect */
            auto tit = g_r.texs.find(it->second.tex_id);
            if (tit != g_r.texs.end()) {
                const uint32_t key = (it->second.face << 8) | it->second.level;
                auto lit = tit->second.pending_locks.find(key);
                if (lit != tit->second.pending_locks.end() && lit->second.guest_va && !lit->second.readonly) {
                    flush_tex_upload(tit->second, lit->second.face, lit->second.level,
                                     g_r.env.guest_mem + lit->second.guest_va, lit->second.size, &lit->second);
                }
            }
        }
    } else if (kind == CK_TEX2D || kind == CK_CUBE || kind == CK_VOL) {
        uint32_t id = (args[0] && mem_ok(args[0] + 4)) ? mr32(args[0] + 4) : 0u;
        auto it = g_r.texs.find(id);
        if (m == 1 && it != g_r.texs.end()) { /* AddRef */
            hr = ++it->second.ref_cnt;
        } else if (m == 2 && it != g_r.texs.end()) { /* Release -> drop_stale_lock() VP6 parity + deferred free */
            it->second.vp6_locked = false;
            if (it->second.ref_cnt > 0u) --it->second.ref_cnt;
            hr = it->second.ref_cnt;
            if (hr == 0u) try_free_texture(id);
        } else if (m == 13 && it != g_r.texs.end()) { /* GetLevelCount */
            hr = it->second.levels;
        } else if (m == 17 && it != g_r.texs.end() && mem_ok(args[2])) { /* GetLevelDesc */
            const uint32_t lvl = args[1];
            mr32(args[2] + 0) = it->second.d3d_fmt;
            mr32(args[2] + 4) = 1u; /* D3DRTYPE_SURFACE */
            mr32(args[2] + 8) = it->second.usage;
            mr32(args[2] + 12) = 1u; /* MANAGED */
            mr32(args[2] + 16) = 0u;
            mr32(args[2] + 20) = 0u;
            mr32(args[2] + 24) = std::max(1u, it->second.w >> lvl);
            mr32(args[2] + 28) = std::max(1u, it->second.h >> lvl);
        } else if (m == 18 && it != g_r.texs.end() && kind != CK_VOL) { /* GetSurfaceLevel / GetCubeMapSurface */
            const bool is_cube = (kind == CK_CUBE);
            argc = is_cube ? 4u : 3u;
            const uint32_t face = is_cube ? args[1] : 0u;
            const uint32_t lvl  = is_cube ? args[2] : args[1];
            const uint32_t out_p = is_cube ? args[3] : args[2];
            const uint64_t sc_key = (uint64_t(id) << 16) | (uint64_t(face & 0xFFu) << 8) | uint64_t(lvl & 0xFFu);
            auto sc_it = g_r.surf_cache.find(sc_key);
            if (sc_it != g_r.surf_cache.end()) {
                if (mem_ok(sc_it->second + 4u)) {
                    if (auto* sf = find_surf(mr32(sc_it->second + 4u))) ++sf->ref_cnt;
                }
                if (mem_ok(out_p)) mr32(out_p) = sc_it->second;
            } else {
                VkImageView sv = VK_NULL_HANDLE;
                VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
                vci.image = it->second.image;
                vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
                vci.format = it->second.vk_fmt;
                if (!it->second.is_ds) vci.components = d3dfmt_swizzle(it->second.d3d_fmt);
                vci.subresourceRange = {
                    it->second.is_ds ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT,
                    lvl, 1, face, 1
                };
                if (g_r.dev->vk().create_image_view(g_r.dev->device(), &vci, nullptr, &sv) == VK_SUCCESS) {
                    it->second.sub_views.push_back(sv);
                    GpuSurface s{};
                    s.tex_id = id; s.level = lvl; s.face = face;
                    s.w = std::max(1u, it->second.w >> lvl);
                    s.h = std::max(1u, it->second.h >> lvl);
                    s.d3d_fmt = it->second.d3d_fmt; s.vk_fmt = it->second.vk_fmt;
                    s.image = it->second.image; s.view = sv;
                    s.is_ds = it->second.is_ds; s.layout = it->second.layout;
                    uint32_t sid = g_r.next_id++;
                    auto emp = g_r.surfs.emplace(sid, s);
                    reg_surf(sid, &emp.first->second);
                    uint32_t sobj = make_guest_obj(CK_SURF, 17, sid);
                    g_r.surf_cache.emplace(sc_key, sobj);
                    if (mem_ok(out_p)) mr32(out_p) = sobj;
                }
            }
        } else if (m == 19 && it != g_r.texs.end() && kind != CK_VOL) { /* LockRect */
            const bool is_cube = (kind == CK_CUBE);
            argc = is_cube ? 6u : 5u;
            const uint32_t face = is_cube ? args[1] : 0u;
            const uint32_t lvl = is_cube ? args[2] : args[1];
            const uint32_t lrect = is_cube ? args[3] : args[2];
            const uint32_t prect = is_cube ? args[4] : args[3];
            const uint32_t flags = is_cube ? args[5] : args[4];
            const uint32_t mw = std::max(1u, it->second.w >> lvl);
            const uint32_t mh = std::max(1u, it->second.h >> lvl);
            const uint32_t pitch = calc_pitch(it->second.d3d_fmt, mw, false);
            const uint32_t bpp = d3dfmt_bpp(it->second.d3d_fmt);
            const uint32_t sz = (bpp == 0u) ? pitch * ((mh + 3u) / 4u) : pitch * mh;
            auto& pl = it->second.pending_locks[(face << 8) | lvl];
            pl.level = lvl; pl.face = face; pl.pitch = pitch; pl.size = sz;
            pl.readonly = (flags & 0x10u) != 0u;
            pl.has_rect = false;
            uint32_t byte_off = 0u;
            if (prect && mem_ok(prect + 12u)) {
                const uint32_t rx0 = std::min<uint32_t>(mr32(prect + 0), mw);
                const uint32_t ry0 = std::min<uint32_t>(mr32(prect + 4), mh);
                const uint32_t rx1 = std::min<uint32_t>(mr32(prect + 8), mw);
                const uint32_t ry1 = std::min<uint32_t>(mr32(prect + 12), mh);
                if (rx1 > rx0 && ry1 > ry0) {
                    pl.has_rect = (rx0 > 0u || ry0 > 0u || rx1 < mw || ry1 < mh);
                    pl.rx0 = rx0; pl.ry0 = ry0; pl.rx1 = rx1; pl.ry1 = ry1;
                    if (bpp > 0u) byte_off = ry0 * pitch + rx0 * bpp;
                    else {
                        const uint32_t bb = (it->second.d3d_fmt == 0x31545844u) ? 8u : 16u;
                        byte_off = (ry0 / 4u) * pitch + (rx0 / 4u) * bb;
                    }
                }
            }
            if (!pl.guest_va || pl.cap < sz) {
                if (pl.guest_va && g_r.env.gh_free) g_r.env.gh_free(pl.guest_va);
                pl.guest_va = g_r.env.gh_alloc(sz, 0, 16);
                pl.cap = pl.guest_va ? sz : 0u;
            }
            if (mem_ok(lrect)) {
                mr32(lrect + 0) = pitch;
                mr32(lrect + 4) = pl.guest_va ? (pl.guest_va + byte_off) : 0u;
            }
        } else if (m == 20 && it != g_r.texs.end() && kind != CK_VOL) { /* UnlockRect */
            const bool is_cube = (kind == CK_CUBE);
            argc = is_cube ? 3u : 2u;
            const uint32_t face = is_cube ? args[1] : 0u;
            const uint32_t lvl = is_cube ? args[2] : args[1];
            auto lit = it->second.pending_locks.find((face << 8) | lvl);
            if (lit != it->second.pending_locks.end() && lit->second.guest_va && !lit->second.readonly) {
                flush_tex_upload(it->second, lit->second.face, lit->second.level,
                                 g_r.env.guest_mem + lit->second.guest_va, lit->second.size, &lit->second);
            }
        }
    }
    if (out_argc) *out_argc = argc;
    return hr;
}

static uint32_t alloc_fx_handle_cb(void*, uint32_t kind, uint32_t fx_idx, uint32_t idx) {
    return new_fx_handle(kind, fx_idx, idx);
}

static void fx_rs_shadow_cb(void*, uint32_t rs, uint32_t val) {
    if (rs < 256u) {
        g_r.rs_shadow[rs] = val;
        g_r.rs_shadow_valid[rs] = true;
    }
}

int32_t ps_vk_router_fx_create(uint32_t eff_obj, uint32_t name_va, uint32_t pool_va) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    if (!g_r.active || !g_r.dev || !eff_obj || !mem_ok(eff_obj + 4u)) return 0;
    char label[64]{};
    uint32_t sz = 0;
    const uint8_t* raw = find_rcdata_guest(name_va, &sz, label, sizeof(label));
    if (!raw) return 0;
    const int32_t idx = g_r.dev->fx().create_effect(label, raw, sz, pool_va, &g_r.dev->resources(),
                                                    alloc_fx_handle_cb, nullptr);
    if (idx < 0) return 0;
    mr32(eff_obj + 4u) = uint32_t(idx + 1);
    return 1;
}

static inline int32_t fx_idx_from_obj(uint32_t obj) {
    if (!obj || !mem_ok(obj + 4u)) return -1;
    uint32_t id = mr32(obj + 4u);
    return id ? int32_t(id - 1u) : -1;
}

int32_t ps_vk_router_fx_set_raw_matrix4_ptr(uint32_t obj, uint32_t handle, const uint32_t* s) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u)) return 0;
    return g_r.dev->fx().set_matrix4_colmajor(fx_idx_from_obj(obj), mr32(handle + 12u), s);
}
int32_t ps_vk_router_fx_set_raw_matrices(uint32_t obj, uint32_t handle, uint32_t src_va, uint32_t count) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u) || !mem_ok(src_va)) return 0;
    return g_r.dev->fx().set_matrices_colmajor(fx_idx_from_obj(obj), mr32(handle + 12u),
                                               reinterpret_cast<const uint32_t*>(g_r.env.guest_mem + src_va), count);
}
int32_t ps_vk_router_fx_set_raw_vec4_ptr(uint32_t obj, uint32_t handle, const uint32_t* s) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u)) return 0;
    return g_r.dev->fx().set_vec4(fx_idx_from_obj(obj), mr32(handle + 12u), s);
}
int32_t ps_vk_router_fx_set_texture(uint32_t obj, uint32_t handle, uint32_t tex) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u)) return 0;
    return g_r.dev->fx().set_texture(fx_idx_from_obj(obj), mr32(handle + 12u), tex);
}
int32_t ps_vk_router_fx_set_float(uint32_t obj, uint32_t handle, uint32_t fbits) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u)) return 0;
    return g_r.dev->fx().set_float(fx_idx_from_obj(obj), mr32(handle + 12u), fbits);
}
int32_t ps_vk_router_fx_get_technique(uint32_t obj, uint32_t idx, uint32_t* out_h) {
    int32_t fi = fx_idx_from_obj(obj);
    if (!g_r.active || !g_r.dev || fi < 0 || !out_h) return 0;
    const uint32_t h = g_r.dev->fx().get_tech_handle(fi, idx);
    *out_h = h;
    return h ? 1 : 0;
}
int32_t ps_vk_router_fx_set_technique(uint32_t obj, uint32_t handle) {
    if (!g_r.active || !g_r.dev || !handle || !mem_ok(handle + 12u)) return 0;
    return g_r.dev->fx().set_technique(fx_idx_from_obj(obj), mr32(handle + 12u));
}
int32_t ps_vk_router_fx_begin(uint32_t obj, uint32_t out_passes_va) {
    uint32_t np = 0;
    if (!g_r.active || !g_r.dev || !g_r.dev->fx().begin(fx_idx_from_obj(obj), 1u, &np)) return 0;
    if (mem_ok(out_passes_va)) mr32(out_passes_va) = np;
    return 1;
}
static void sync_fx_tex_samp_to_bound(NativeDrawState& ds) {
    for (uint32_t i = 0; i < 8u; ++i) {
        if (ds.fx_tex_set_mask & (1u << i)) {
            g_r.bound_tex_obj[i] = ds.tex_handle[i];
            ds.tex_handle[i] = 0u;
        }
        if (ds.fx_samp_emitted_mask & (1u << i)) {
            const uint16_t sm = ds.samp_mask[i];
            auto& sp = g_r.bound_samp[i];
            if (sm & (1u << 1)) sp.addr_u = uint8_t(ds.samp_val[i][1]);
            if (sm & (1u << 2)) sp.addr_v = uint8_t(ds.samp_val[i][2]);
            if (sm & (1u << 3)) sp.addr_w = uint8_t(ds.samp_val[i][3]);
            if (sm & (1u << 4)) sp.border_argb = ds.samp_val[i][4];
            if (sm & (1u << 5)) sp.mag_filter = uint8_t(ds.samp_val[i][5]);
            if (sm & (1u << 6)) sp.min_filter = uint8_t(ds.samp_val[i][6]);
            if (sm & (1u << 7)) sp.mip_filter = uint8_t(ds.samp_val[i][7]);
            if (sm & (1u << 8)) sp.lod_bias_bits = ds.samp_val[i][8];
            if (sm & (1u << 9)) sp.min_lod = uint8_t(std::min<uint32_t>(ds.samp_val[i][9], 15u));
            if (sm & (1u << 10)) sp.max_aniso = uint8_t(std::clamp<uint32_t>(ds.samp_val[i][10], 1u, 16u));
            /* tp=11 (D3DSAMP_SRGBTEXTURE) requires an _SRGB VkImageView format; tracked separately. */
            ds.samp_mask[i] = 0u;
        }
    }
    ds.fx_tex_set_mask = 0u;
    ds.fx_samp_emitted_mask = 0u;
}

int32_t ps_vk_router_fx_begin_pass(uint32_t obj, uint32_t pass) {
    if (!g_r.active || !g_r.dev) return 0;
    auto& ds = g_r.dev->draw_state();
    int32_t ok = g_r.dev->fx().begin_pass(fx_idx_from_obj(obj), pass, ds, fx_rs_shadow_cb, nullptr);
    if (ok) sync_fx_tex_samp_to_bound(ds);
    return ok;
}
int32_t ps_vk_router_fx_commit_changes(uint32_t obj) {
    if (!g_r.active || !g_r.dev) return 0;
    auto& ds = g_r.dev->draw_state();
    int32_t ok = g_r.dev->fx().commit_changes(fx_idx_from_obj(obj), ds);
    if (ok) sync_fx_tex_samp_to_bound(ds);
    return ok;
}
int32_t ps_vk_router_fx_end_pass(uint32_t obj) {
    return (g_r.active && g_r.dev) ? g_r.dev->fx().end_pass(fx_idx_from_obj(obj)) : 0;
}
int32_t ps_vk_router_fx_end(uint32_t obj) {
    return (g_r.active && g_r.dev) ? g_r.dev->fx().end(fx_idx_from_obj(obj)) : 0;
}

int32_t ps_vk_router_fx_call(uint32_t eff_obj, uint32_t m, const uint32_t* args, uint32_t* out_ret) {
    int32_t fi = fx_idx_from_obj(eff_obj);
    if (!g_r.active || !g_r.dev || fi < 0 || !args || !out_ret) return 0;
    uint32_t r = 0;
    switch (m) {
    case 3: /* GetDesc */
        if (mem_ok(args[1])) {
            mr32(args[1] + 0) = 0;
            mr32(args[1] + 4) = g_r.dev->fx().get_param_count(fi);
            mr32(args[1] + 8) = g_r.dev->fx().get_tech_count(fi);
            mr32(args[1] + 12) = 0;
        }
        break;
    case 4: /* GetParameterDesc (also handles annotation handles) */
        if (mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            const uint32_t hk = mr32(args[1] + 4u);
            const uint32_t hi = mr32(args[1] + 12u);
            FxRuntime::ParamDescInfo di{};
            const bool ok = (hk == 4u)
                ? g_r.dev->fx().get_ann_desc(fi, hi, &di)
                : g_r.dev->fx().get_param_desc(fi, hi, &di);
            if (ok) {
                mr32(args[2] + 0)  = intern_guest_str(di.name);
                mr32(args[2] + 4)  = intern_guest_str(di.sem);
                mr32(args[2] + 8)  = di.cls;
                mr32(args[2] + 12) = di.type;
                mr32(args[2] + 16) = di.rows;
                mr32(args[2] + 20) = di.cols;
                mr32(args[2] + 24) = di.elements;
                mr32(args[2] + 28) = 0;
                mr32(args[2] + 32) = di.nanns;
                mr32(args[2] + 36) = di.flags;
                mr32(args[2] + 40) = (di.cls <= 3u) ? (4u * di.n) : 4u;
            } else r = kD3dErrInvalid;
        }
        break;
    case 5: /* GetTechniqueDesc */
        if (mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            FxRuntime::TechDescInfo di{};
            if (g_r.dev->fx().get_tech_desc(fi, mr32(args[1] + 12u), &di)) {
                mr32(args[2] + 0) = intern_guest_str(di.name);
                mr32(args[2] + 4) = di.npasses;
                mr32(args[2] + 8) = di.nanns;
            } else r = kD3dErrInvalid;
        }
        break;
    case 6: /* GetPassDesc */
        if (mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            const uint32_t pk = mr32(args[1] + 12u);
            FxRuntime::PassDescInfo di{};
            if (g_r.dev->fx().get_pass_desc(fi, pk >> 16, pk & 0xFFFFu, &di)) {
                mr32(args[2] + 0) = intern_guest_str(di.name);
                mr32(args[2] + 4) = di.nanns;
                mr32(args[2] + 8) = 0;
                mr32(args[2] + 12) = 0;
            } else r = kD3dErrInvalid;
        }
        break;
    case 8: /* GetParameter */
        r = !args[1] ? g_r.dev->fx().get_param_handle(fi, args[2]) : 0u;
        break;
    case 9: /* GetParameterByName */
        if (mem_ok(args[2])) {
            int32_t p = g_r.dev->fx().find_param(fi, reinterpret_cast<const char*>(g_r.env.guest_mem + args[2]));
            r = (p >= 0) ? g_r.dev->fx().get_param_handle(fi, uint32_t(p)) : 0u;
        }
        break;
    case 10: /* GetParameterBySemantic */
        if (mem_ok(args[2])) {
            int32_t p = g_r.dev->fx().find_param_by_semantic(fi, reinterpret_cast<const char*>(g_r.env.guest_mem + args[2]));
            r = (p >= 0) ? g_r.dev->fx().get_param_handle(fi, uint32_t(p)) : 0u;
        }
        break;
    case 11: /* GetParameterElement */
        if (args[1] && mem_ok(args[1] + 12u)) {
            r = g_r.dev->fx().get_param_elem_handle(fi, mr32(args[1] + 12u), args[2], alloc_fx_handle_cb, nullptr);
        }
        break;
    case 12: r = g_r.dev->fx().get_tech_handle(fi, args[1]); break;
    case 13: /* GetTechniqueByName */
        if (mem_ok(args[1])) {
            int32_t t = g_r.dev->fx().find_tech(fi, reinterpret_cast<const char*>(g_r.env.guest_mem + args[1]));
            r = (t >= 0) ? g_r.dev->fx().get_tech_handle(fi, uint32_t(t)) : 0u;
        }
        break;
    case 14: /* GetPass */
        if (args[1] && mem_ok(args[1] + 12u)) {
            r = g_r.dev->fx().get_pass_handle(fi, mr32(args[1] + 12u), args[2]);
        }
        break;
    case 15: /* GetPassByName */
        if (args[1] && mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            const uint32_t tid = mr32(args[1] + 12u);
            int32_t pid = g_r.dev->fx().find_pass(fi, tid, reinterpret_cast<const char*>(g_r.env.guest_mem + args[2]));
            r = (pid >= 0) ? g_r.dev->fx().get_pass_handle(fi, tid, uint32_t(pid)) : 0u;
        }
        break;
    case 18: /* GetAnnotation */
        if (args[1] && mem_ok(args[1] + 12u)) {
            r = g_r.dev->fx().get_annotation_handle(fi, mr32(args[1] + 4u), mr32(args[1] + 12u), args[2]);
        }
        break;
    case 19: /* GetAnnotationByName */
        if (args[1] && mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            r = g_r.dev->fx().get_annotation_by_name(
                fi, mr32(args[1] + 4u), mr32(args[1] + 12u),
                reinterpret_cast<const char*>(g_r.env.guest_mem + args[2]));
        }
        break;
    case 20: /* SetValue */
        if (mem_ok(args[2]) && mem_ok(args[1] + 12u)) {
            const uint32_t pid = mr32(args[1] + 12u);
            FxRuntime::ParamDescInfo di{};
            if (g_r.dev->fx().get_param_desc(fi, pid, &di) && di.cls == 4u && args[3] >= 4u) {
                g_r.dev->fx().set_texture(fi, pid, mr32(args[2]));
            } else if (args[3] == 64u && g_r.dev->fx().is_colmajor_mat4(fi, pid)) {
                g_r.dev->fx().set_matrix4(fi, pid, reinterpret_cast<const uint32_t*>(g_r.env.guest_mem + args[2]));
            } else {
                g_r.dev->fx().set_raw_value(fi, pid, g_r.env.guest_mem + args[2], 0, args[3]);
            }
        }
        break;
    case 22: case 26: case 30: ps_vk_router_fx_set_float(eff_obj, args[1], args[2]); break;
    case 23: case 27: case 31: /* GetBool / GetInt / GetFloat */
        if (args[1] && mem_ok(args[1] + 12u) && mem_ok(args[2])) {
            const int dst_kind = (m == 23u) ? 1 : ((m == 27u) ? 2 : 3);
            uint32_t val = 0;
            if (g_r.dev->fx().get_scalar(fi, mr32(args[1] + 4u), mr32(args[1] + 12u), dst_kind, &val)) {
                mr32(args[2]) = val;
            } else r = kD3dErrInvalid;
        } else r = kD3dErrInvalid;
        break;
    case 24: case 28: case 32: /* SetBoolArray / SetIntArray / SetFloatArray */
        if (mem_ok(args[2]) && mem_ok(args[1] + 12u) && args[3] > 0u) {
            const int kind = (m == 24u) ? 1 : ((m == 28u) ? 2 : 3);
            g_r.dev->fx().set_scalar_array(fi, mr32(args[1] + 12u), kind,
                                           reinterpret_cast<const uint32_t*>(g_r.env.guest_mem + args[2]), args[3]);
        }
        break;
    case 34: if (mem_ok(args[2])) ps_vk_router_fx_set_raw_vec4_ptr(eff_obj, args[1], reinterpret_cast<const uint32_t*>(g_r.env.guest_mem + args[2])); break;
    case 36: /* SetVectorArray */
        if (mem_ok(args[2]) && mem_ok(args[1] + 12u) && args[3] > 0u) {
            g_r.dev->fx().set_vector_array(fi, mr32(args[1] + 12u),
                                           reinterpret_cast<const uint32_t*>(g_r.env.guest_mem + args[2]), args[3]);
        }
        break;
    case 38: case 40: case 42: case 44: case 46: case 48:
        if (mem_ok(args[2]) && mem_ok(args[1] + 12u)) {
            const unsigned base = (m >= 44u) ? (m - 44u) : (m - 38u);
            const bool tr = (m >= 44u);
            const bool ptr_arr = (base >= 4u);
            const uint32_t cnt = (base >= 2u) ? args[3] : 1u;
            bool ok_ptrs = true;
            if (ptr_arr) {
                for (uint32_t e = 0; e < cnt && e < 64u; ++e) {
                    if (!mem_ok(args[2] + e * 4u) || !mem_ok(mr32(args[2] + e * 4u))) { ok_ptrs = false; break; }
                }
            }
            if (ok_ptrs) {
                g_r.dev->fx().set_matrix_generic(fi, mr32(args[1] + 12u), g_r.env.guest_mem, args[2],
                                                 0xF0000000u, cnt, tr, ptr_arr);
            }
        }
        break;
    case 53: /* GetTexture */
        if (mem_ok(args[1] + 12u) && mem_ok(args[2])) mr32(args[2]) = g_r.dev->fx().get_texture(fi, mr32(args[1] + 12u));
        break;
    case 59: /* GetCurrentTechnique */
        { int32_t ct = g_r.dev->fx().get_current_tech(fi); r = (ct >= 0) ? g_r.dev->fx().get_tech_handle(fi, uint32_t(ct)) : 0u; }
        break;
    case 60: /* ValidateTechnique */
        r = kD3dOk;
        break;
    case 61: { /* FindNextValidTechnique */
        uint32_t next = 0;
        if (!args[1]) {
            next = g_r.dev->fx().get_tech_handle(fi, 0);
        } else if (mem_ok(args[1] + 12u)) {
            next = g_r.dev->fx().get_tech_handle(fi, mr32(args[1] + 12u) + 1u);
        }
        if (mem_ok(args[2])) mr32(args[2]) = next;
        r = next ? 0u : 1u;
        break;
    }
    case 62: /* IsParameterUsed */
        r = 1u;
        break;
    case 68: if (mem_ok(args[1])) mr32(args[1]) = g_r.dev_obj; break;
    case 52: ps_vk_router_fx_set_texture(eff_obj, args[1], args[2]); break;
    case 58: ps_vk_router_fx_set_technique(eff_obj, args[1]); break;
    case 63:
        if (args[2] & 1u) ++g_r.dbg_fxb_nosave;
        else ++g_r.dbg_fxb_save;
        ps_vk_router_fx_begin(eff_obj, args[1]);
        break;
    case 64: ps_vk_router_fx_begin_pass(eff_obj, args[1]); break;
    case 65: ps_vk_router_fx_commit_changes(eff_obj); break;
    case 66: ps_vk_router_fx_end_pass(eff_obj); break;
    case 67: ps_vk_router_fx_end(eff_obj); break;
    case 78: /* SetRawValue(this, h, data, off, bytes) */
        if (mem_ok(args[2]) && mem_ok(args[1] + 12u))
            g_r.dev->fx().set_raw_value(fi, mr32(args[1] + 12u), g_r.env.guest_mem + args[2], args[3], args[4]);
        break;
    default: break;
    }
    *out_ret = r;
    return 1;
}

static void apply_sampler_state(uint32_t stage, uint32_t tp, uint32_t val) {
    if (stage >= 8u) return;
    SamplerKey* sp = g_r.recording_sb_id
        ? &g_r.state_blocks[g_r.recording_sb_id].samp[stage]
        : &g_r.bound_samp[stage];
    if (g_r.recording_sb_id) {
        auto& sb = g_r.state_blocks[g_r.recording_sb_id];
        if ((sb.samp_mask & (1u << stage)) == 0) *sp = g_r.bound_samp[stage];
        sb.samp_mask |= uint8_t(1u << stage);
    }
    if (tp == 1) sp->addr_u = uint8_t(val);
    else if (tp == 2) sp->addr_v = uint8_t(val);
    else if (tp == 3) sp->addr_w = uint8_t(val);
    else if (tp == 4) sp->border_argb = val;
    else if (tp == 5) sp->mag_filter = uint8_t(val);
    else if (tp == 6) sp->min_filter = uint8_t(val);
    else if (tp == 7) sp->mip_filter = uint8_t(val);
    else if (tp == 8) sp->lod_bias_bits = val;
    else if (tp == 9) sp->min_lod = uint8_t(std::min<uint32_t>(val, 15u));
    else if (tp == 10) sp->max_aniso = uint8_t(std::clamp<uint32_t>(val, 1u, 16u));
}

int32_t ps_vk_router_try_fast_sm(uint32_t method, uint32_t a0, uint32_t a1, uint32_t a2, const float* const_src) {
    if (!g_r.active || !g_r.dev) return 0;
    switch (method) {
    case 57: /* SetRenderState */
        return ps_vk_router_set_rs(a0, a1);
    case 69: /* SetSamplerState */
        if (a0 < 8u && a1 < 32u) {
            apply_sampler_state(a0, a1, a2);
            return 1;
        }
        return 0;
    case 65: /* SetTexture */
        if (a0 < 8u) {
            if (g_r.recording_sb_id) {
                auto& sb = g_r.state_blocks[g_r.recording_sb_id];
                sb.tex_obj[a0] = a1;
                sb.tex_mask |= uint8_t(1u << a0);
            } else {
                g_r.bound_tex_obj[a0] = a1;
            }
            return 1;
        }
        return 0;
    case 92: { /* SetVertexShader */
        g_r.bound_vs_obj = a0;
        uint32_t id = (a0 && mem_ok(a0 + 4u)) ? mr32(a0 + 4u) : 0u;
        const uint16_t sid = find_shader(id);
        auto& ds = g_r.dev->draw_state();
        ds.vs_id = sid;
        ds.pipe_key.vs_id = sid;
        return 1;
    }
    case 107: { /* SetPixelShader */
        g_r.bound_ps_obj = a0;
        uint32_t id = (a0 && mem_ok(a0 + 4u)) ? mr32(a0 + 4u) : 0u;
        const uint16_t sid = find_shader(id);
        auto& ds = g_r.dev->draw_state();
        ds.ps_id = sid;
        ds.pipe_key.ps_id = sid;
        ds.ps_null_explicit = (a0 == 0u);
        for (uint32_t i = 0; i < 8u; ++i) {
            ds.tex_handle[i] = 0u;
            ds.samp_mask[i] = 0u;
            ds.samp_is_shadow[i] = 0u;
        }
        ds.fx_tex_set_mask = 0u;
        ds.fx_samp_emitted_mask = 0u;
        const auto* ps_e = g_r.dev->resources().get_shader_entry(sid);
        ds.samp_used_mask = ps_e ? ps_e->sampler_mask : 0u;
        return 1;
    }
    case 94: /* SetVertexShaderConstantF */
        if (a2 > 0u && a0 + a2 <= 256u && const_src) {
            auto& ds = g_r.dev->draw_state();
            const size_t nbytes = size_t(a2) * 16u;
            float* dst = ds.vs_const + a0 * 4u;
            if (std::memcmp(dst, const_src, nbytes) != 0) {
                std::memcpy(dst, const_src, nbytes);
                for (uint32_t k = 0; k < a2; ++k) ds.vs_slot_pv[a0 + k] = nullptr;
                mark_c_dirty(ds.vs_dirty_mask, a0, a2);
            }
            ds.vs_c_count = std::max(ds.vs_c_count, a0 + a2);
            return 1;
        }
        return 0;
    case 109: /* SetPixelShaderConstantF */
        if (a2 > 0u && a0 + a2 <= 256u && const_src) {
            auto& ds = g_r.dev->draw_state();
            const size_t nbytes = size_t(a2) * 16u;
            float* dst = ds.ps_const + a0 * 4u;
            if (std::memcmp(dst, const_src, nbytes) != 0) {
                std::memcpy(dst, const_src, nbytes);
                for (uint32_t k = 0; k < a2; ++k) ds.ps_slot_pv[a0 + k] = nullptr;
                mark_c_dirty(ds.ps_dirty_mask, a0, a2);
            }
            ds.ps_c_count = std::max(ds.ps_c_count, a0 + a2);
            return 1;
        }
        return 0;
    default:
        return 0;
    }
}

int32_t ps_vk_router_set_vertex_decl(uint32_t decl_obj) {
    uint32_t id = (decl_obj && mem_ok(decl_obj + 4u)) ? mr32(decl_obj + 4u) : 0u;
    auto it = g_r.vdecls.find(id);
    g_r.bound_vdecl_id = (it != g_r.vdecls.end()) ? it->second : 0u;
    return 1;
}

int32_t ps_vk_router_set_rs(uint32_t rs, uint32_t val) {
    if (!g_r.dev) return 0;
    if (g_r.recording_sb_id && rs < 256u) {
        auto& sb = g_r.state_blocks[g_r.recording_sb_id];
        if (rs == 174u) { sb.scissor_en = (val != 0); sb.has_scissor_en = true; }
        sb.rs_val[rs] = val;
        sb.rs_mask[rs >> 6] |= (1ull << (rs & 63u));
        return 1;
    }
    if (rs < 256u) {
        if (g_r.rs_shadow_valid[rs] && g_r.rs_shadow[rs] == val) return 1;
        g_r.rs_shadow[rs] = val;
        g_r.rs_shadow_valid[rs] = true;
    }
    if (rs == 174u) { g_r.scissor_en = (val != 0); return 1; }
    auto& pk = g_r.dev->draw_state().pipe_key;
    switch (rs) {
    case 7:   pk.z_enable = val ? 1 : 0; break;
    case 8:   pk.fill_mode = uint8_t(val); break;
    case 14:  pk.z_write_enable = val ? 1 : 0; break;
    case 15:  g_r.dev->draw_state().alpha_test_enable = val ? 1 : 0; break;
    case 19:  pk.src_blend = uint8_t(val); break;
    case 20:  pk.dst_blend = uint8_t(val); break;
    case 22:  pk.cull_mode = uint8_t(val); break;
    case 23:  pk.z_func = uint8_t(val); break;
    case 24:  g_r.dev->draw_state().alpha_ref = uint8_t(val & 0xFFu); break;
    case 25:  g_r.dev->draw_state().alpha_func = uint8_t(val & 0xFu); break;
    case 27:  pk.blend_enable = val ? 1 : 0; break;
    case 52:  pk.stencil_enable = val ? 1 : 0; break;
    case 53:  pk.stencil_fail = uint8_t(val); break;
    case 54:  pk.stencil_zfail = uint8_t(val); break;
    case 55:  pk.stencil_pass = uint8_t(val); break;
    case 56:  pk.stencil_func = uint8_t(val); break;
    case 57:  g_r.dev->draw_state().stencil_ref = val; break;
    case 58:  pk.stencil_mask = uint8_t(val); break;
    case 59:  pk.stencil_wmask = uint8_t(val); break;
    case 168: pk.color_write_mask = uint8_t(val & 0xFu); break;
    case 171: pk.blend_op = uint8_t(val); break;
    case 175: std::memcpy(&g_r.dev->draw_state().slope_scale_depth_bias, &val, sizeof(float)); break;
    case 185: pk.two_sided_stencil = val ? 1 : 0; break;
    case 186: pk.stencil_ccw_fail = uint8_t(val); break;
    case 187: pk.stencil_ccw_zfail = uint8_t(val); break;
    case 188: pk.stencil_ccw_pass = uint8_t(val); break;
    case 189: pk.stencil_ccw_func = uint8_t(val); break;
    case 190: pk.color_write_mask1 = uint8_t(val & 0xFu); break;
    case 193: g_r.dev->draw_state().blend_factor_argb = val; break;
    case 195: std::memcpy(&g_r.dev->draw_state().depth_bias, &val, sizeof(float)); break;
    case 206: pk.sep_alpha = val ? 1 : 0; break;
    case 207: pk.src_blend_alpha = uint8_t(val); break;
    case 208: pk.dst_blend_alpha = uint8_t(val); break;
    case 209: pk.blend_op_alpha = uint8_t(val); break;
    default:  break;
    }
    return 1;
}

int32_t ps_vk_router_set_stream_source(uint32_t s, uint32_t vb, uint32_t off, uint32_t str) {
    if (s < 4) {
        g_r.streams[s].vb_id = (vb && mem_ok(vb + 4u)) ? mr32(vb + 4u) : 0u;
        g_r.streams[s].offset = off;
        g_r.streams[s].stride = str;
    }
    return 1;
}

int32_t ps_vk_router_set_indices(uint32_t ib) {
    g_r.bound_ib_id = (ib && mem_ok(ib + 4u)) ? mr32(ib + 4u) : 0u;
    return 1;
}

int32_t ps_vk_router_draw_prim(uint32_t prim, uint32_t startV, uint32_t primCnt) {
    return issue_draw(prim, false, startV, 0, 0, primCnt) ? 1 : 0;
}

int32_t ps_vk_router_draw_indexed(uint32_t prim, int32_t baseV, uint32_t /*minV*/, uint32_t numV, uint32_t startI, uint32_t primCnt) {
    return issue_draw(prim, true, uint32_t(baseV), numV, startI, primCnt) ? 1 : 0;
}

uint32_t ps_vk_router_create_cube_in_mem(uint32_t /*src_va*/, uint32_t /*len*/) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    uint32_t obj = 0;
    if (!g_r.dev || !create_gpu_texture(1, 1, 1, 1, 0, 21, true, false, &obj)) return 0;
    uint32_t tid = mr32(obj + 4u);
    auto it = g_r.texs.find(tid);
    if (it != g_r.texs.end()) {
        TextureEntry te{};
        te.image = it->second.image; te.width = 1; te.height = 1; te.depth = 1; te.layers = 6;
        StagingUploader::upload_solid_texture(g_r.dev->vk(), g_r.dev->phys(), g_r.dev->device(),
                                              g_r.dev->active_cmd_pool(), g_r.dev->queue(), te, 0xFF808080u);
        it->second.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
    return obj;
}

uint32_t ps_vk_router_create_vol_in_mem(uint32_t src_va, uint32_t len) {
    std::lock_guard<std::recursive_mutex> lk(g_r.mu);
    if (!g_r.dev) return 0;
    if (src_va && len >= 128u && mem_ok(src_va)) {
        TextureEntry te{};
        if (StagingUploader::upload_dds_volume(g_r.dev->vk(), g_r.dev->phys(), g_r.dev->device(),
                                               g_r.dev->active_cmd_pool(), g_r.dev->queue(),
                                               g_r.env.guest_mem + src_va, len,
                                               g_r.dev->caps().use_bc_textures, te)) {
            GpuTexture gt{};
            gt.image = te.image; gt.view = te.view; gt.raw_mem = te.mem; gt.vk_fmt = te.format;
            gt.w = te.width; gt.h = te.height; gt.d = te.depth; gt.levels = te.mips; gt.layers = 1;
            gt.is_volume = true; gt.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            gt.bindless_binding = 2;
            gt.bindless_slot = g_r.dev->descriptors().register_bindless_image(
                g_r.dev->vk(), g_r.dev->device(), 2, gt.view);
            uint32_t id = g_r.next_id++;
            auto emp = g_r.texs.emplace(id, std::move(gt));
            reg_tex(id, &emp.first->second);
            return make_guest_obj(CK_VOL, 22, id);
        }
    }
    uint32_t obj = 0;
    if (!create_gpu_texture(1, 1, 1, 1, 0, 21, false, true, &obj)) return 0;
    uint32_t tid = mr32(obj + 4u);
    auto it = g_r.texs.find(tid);
    if (it != g_r.texs.end()) {
        TextureEntry te{};
        te.image = it->second.image; te.width = 1; te.height = 1; te.depth = 1; te.layers = 1;
        StagingUploader::upload_solid_texture(g_r.dev->vk(), g_r.dev->phys(), g_r.dev->device(),
                                              g_r.dev->active_cmd_pool(), g_r.dev->queue(), te, 0xFF808080u);
        it->second.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
    return obj;
}

} // extern "C"
