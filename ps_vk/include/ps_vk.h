#pragma once
/*
 * ps_vk.h — Public C API for the native Vulkan backend replacing DXVK 1.9.2b.
 * Path B (Phase 1 standalone skeleton): zero DXVK dependency, toggled later via vk_native=0/1.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ANativeWindow ANativeWindow;
typedef struct AAssetManager AAssetManager;

typedef void* (*ps_vk_get_instance_proc_addr_fn)(void* instance, const char* name);
typedef void  (*ps_vk_reg_set_res_fn)(int32_t w, int32_t h);
typedef float (*ps_vk_get_rel_ar_fn)(void);
typedef void  (*ps_vk_gfx_prefs_tick_fn)(void);

typedef struct PsVkConfig {
    int32_t vk_native;            /* 0 = DXVK (default during Phase 1), 1 = ps_vk */
    int32_t vk_fp16;              /* 0 = FP32 ref baseline (default first run), 1 = mixed float16_t + VOL guard */
    int32_t vk_bindless;          /* -1 = auto probe, 0 = force fallback pool, 1 = force bindless */
    int32_t vk_vol_guard;         /* 1 = dynamic branch on car 3D VOLUMEMAP_SAMPLER */
    int32_t prepass_opt;          /* 0 = legacy 2400x1080 #07, 1 = reuse #08 main_d24s8 (600x270 smoke) */
    int32_t vk_merge_08_12;       /* 1 = merge #08 + #12 to keep scene_color + depth on tile */
    int32_t vk_merge_17_18;       /* 1 = merge #17 + #18 directly into swapchain + native overlay */
    int32_t vk_bloom_opt;         /* 0 = original 13-tap #13, 1 = Phase 2-3 bilinear/compute fp16 slot */
    int32_t vk_motion_blur;       /* 1 = keep original #09/#12 motion blur (default!), 0 = skip */
    int32_t vk_multiview_cube;    /* 0 = 6 cube passes, 1 = VK_KHR_multiview (viewMask=0x3F) */
    int32_t fix_allz_bone;        /* 0/1 toggle for all_zero_3x3 camBlendMatrices sanitize */
    int32_t turnip;               /* 1 = Turnip Mesa 27 (adrenotools), 0 = Qualcomm 512.502.0 */
    int32_t sh_res;               /* 2 = 1600x1600, 3 = 2048x2048 (never cut below 2!) */
    int32_t sh_lin;               /* MUST stay 0 (manual 5-tap binary PCF on raw R32F) */
    int32_t cube_rgba8;           /* 1 = RGBA8 fallback for cube/uncompressed when BC unavailable */
    int32_t max_frames_in_flight; /* default 3 (triple-buffered ring arena + swapchain) */
    int32_t win_wait_ms;          /* default 5000 (preserves g_live_win 5s wait) */
    int32_t pass_ts;              /* 0 = off, 1 = 2-query per-pass timestamps (no 128-query tailPool!) */
    int32_t vk_alpha_test;        /* 1 = D3DRS_ALPHATESTENABLE discard in PS via push constant, 0 = bypass */
    int32_t fg_liveness;          /* 1 = per-surface depth STORE_OP_DONT_CARE liveness tracker */
    int32_t pp_dbg;               /* bitmask: 1=bypass VT, 2=bloom0, 4=grad0, 8=skipCompSmoke, 16=skipCompBlur, 32=skipSmoke */
    int32_t pp_dump_at;           /* 0=auto first race frame (f>=2400 && draws>=1500), >0=force frame */
    int32_t vk_pre_t;             /* 1 = preTransform=currentTransform + present_rot, 0 = IDENTITY */
    int32_t vk_dyn_db;            /* 1 = dynamic VK_DYNAMIC_STATE_DEPTH_BIAS (default), 0 = off (A/B) */
    int32_t vk_vvl;               /* 0 = off, 1 = enable VK_LAYER_KHRONOS_validation when present */
    int32_t cmd_queue;            /* 0 = sync inline vkCmd*, 1 = pinned ps_vk_worker packet queue */
} PsVkConfig;

typedef struct PsVkCallbacks {
    ps_vk_get_instance_proc_addr_fn get_instance_proc_addr;
    ps_vk_reg_set_res_fn            reg_set_res;
    ps_vk_get_rel_ar_fn             get_rel_ar;
    ps_vk_gfx_prefs_tick_fn         gfx_prefs_tick;
} PsVkCallbacks;

typedef struct PsVkStats {
    uint64_t frame_index;
    uint32_t width;
    uint32_t height;
    uint32_t shadow_extent;
    uint32_t active_passes;
    uint32_t skipped_prepass_07;
    uint32_t active_barriers;
    uint32_t bindless_active;
    uint32_t fp16_active;
    uint32_t multiview_active;
    uint32_t ring_ubo_bytes_last;
    uint32_t ring_vb_bytes_last;
    uint32_t overlay_quads_last;
    uint32_t fx_count;
    uint32_t shader_index_count;
    uint32_t pipeline_count;
    uint64_t pipeline_hits;
    uint64_t pipeline_misses;
    uint64_t pres_hits;
    uint64_t pres_runs;
    uint32_t sampler_count;
    int32_t  last_vk_result;
} PsVkStats;

typedef struct PsVkDisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refresh_hz;
} PsVkDisplayMode;

typedef struct PsVkContext PsVkContext;

void          ps_vk_default_config(PsVkConfig* out);
int32_t       ps_vk_parse_cfg_file(const char* path, PsVkConfig* cfg);

PsVkContext*  ps_vk_create(const PsVkConfig* cfg, const PsVkCallbacks* cb);
void          ps_vk_destroy(PsVkContext* ctx);

int32_t       ps_vk_set_shader_pack_dir(PsVkContext* ctx, const char* dir_path);
int32_t       ps_vk_set_asset_manager(PsVkContext* ctx, AAssetManager* mgr, const char* asset_subdir);
int32_t       ps_vk_init_device(PsVkContext* ctx, ANativeWindow* win, uint32_t w, uint32_t h);
int32_t       ps_vk_on_resize(PsVkContext* ctx, ANativeWindow* win, uint32_t w, uint32_t h);

int32_t       ps_vk_begin_frame(PsVkContext* ctx);
int32_t       ps_vk_end_frame_present(PsVkContext* ctx, uint32_t fps_value);

void          ps_vk_get_stats(const PsVkContext* ctx, PsVkStats* out);

/* Direct fx_2_0 -> ps_vk runtime API (bypasses d3dx_effect.c completely when vk_native=1) */
int32_t       ps_vk_fx_create(PsVkContext* ctx, const char* label, const uint8_t* fxo_data,
                              uint32_t fxo_size, uint32_t pool_id);
int32_t       ps_vk_fx_find_param(const PsVkContext* ctx, int32_t fx_idx, const char* name);
int32_t       ps_vk_fx_find_tech(const PsVkContext* ctx, int32_t fx_idx, const char* name);
int32_t       ps_vk_fx_set_matrix4(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* mat16_row);
int32_t       ps_vk_fx_set_matrices_colmajor(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* src, uint32_t count);
int32_t       ps_vk_fx_set_vec4(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* v4);
int32_t       ps_vk_fx_set_float(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, uint32_t fbits);
int32_t       ps_vk_fx_set_texture(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, uint32_t tex_handle);
int32_t       ps_vk_fx_set_technique(PsVkContext* ctx, int32_t fx_idx, uint32_t tech_idx);
int32_t       ps_vk_fx_begin(PsVkContext* ctx, int32_t fx_idx, uint32_t flags, uint32_t* out_passes);
int32_t       ps_vk_fx_begin_pass(PsVkContext* ctx, int32_t fx_idx, uint32_t pass_idx);
int32_t       ps_vk_fx_commit(PsVkContext* ctx, int32_t fx_idx);
int32_t       ps_vk_fx_end_pass(PsVkContext* ctx, int32_t fx_idx);
int32_t       ps_vk_fx_end(PsVkContext* ctx, int32_t fx_idx);

/* Historical parity helpers */
uint32_t      ps_vk_shadow_res(int32_t sh_res_opt);
int32_t       ps_vk_shadow_linear_allowed(void); /* always 0 (sh_lin=0) */
int32_t       ps_vk_fx_begin_saves_state(uint32_t d3dxfx_flags); /* Begin(&np, 1) = DONOTSAVESTATE */
uint32_t      ps_vk_adapter_modes(uint32_t native_w, uint32_t native_h,
                                  PsVkDisplayMode* out, uint32_t max_out);

#ifdef __cplusplus
}
#endif
