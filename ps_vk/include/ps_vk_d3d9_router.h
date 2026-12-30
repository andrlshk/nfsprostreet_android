#pragma once
/*
 * ps_vk_d3d9_router.h — Direct IDirect3D9 / IDirect3DDevice9 / ID3DXEffect COM router
 * inside ps_vk (completely bypasses d3dx_effect.c, d3d9_bridge.cpp & libdxvk_android.a
 * when vk_native=1 in /sdcard/nfsps/rt_cfg.txt).
 */

#include <stdint.h>
#include "ps_vk.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t (*ps_vk_guest_alloc_fn)(uint32_t size, int zero, uint32_t align);
typedef void     (*ps_vk_guest_free_fn)(uint32_t addr);
typedef int      (*ps_vk_mem_committed_fn)(uint32_t addr);
typedef void     (*ps_vk_log_fn)(const char* msg);

typedef struct PsVkTouchBtn {
    float x0, y0, x1, y1;
    uint32_t color_idle;
    uint32_t color_down;
    int pressed;
    int icon_id;
    char label[4];
} PsVkTouchBtn;

typedef void (*ps_vk_touch_set_bb_fn)(int w, int h);
typedef int  (*ps_vk_touch_get_ui_fn)(PsVkTouchBtn* out, int max_n);

typedef struct PsVkRouterEnv {
    uint8_t*               guest_mem;
    ps_vk_guest_alloc_fn   gh_alloc;
    ps_vk_guest_free_fn    gh_free;
    ps_vk_mem_committed_fn mem_committed;
    ps_vk_log_fn           log_fn;
    AAssetManager*         asset_mgr;
    PsVkCallbacks          vk_cb;
    ps_vk_touch_set_bb_fn  touch_set_bb;
    ps_vk_touch_get_ui_fn  touch_get_ui;
} PsVkRouterEnv;

int32_t  ps_vk_router_init(const PsVkConfig* cfg, const PsVkRouterEnv* env);
void     ps_vk_router_shutdown(void);
int32_t  ps_vk_router_is_active(void);
int32_t  ps_vk_router_prepass_opt_enabled(void);
void     ps_vk_router_set_window(ANativeWindow* win, uint32_t w, uint32_t h);

uint32_t ps_vk_router_create_d3d9(uint32_t sdk);
uint32_t ps_vk_router_get_device(void);

/* Handles 0x7e000000 + kind*4096 + method*16 dispatch when vk_native=1 */
uint32_t ps_vk_router_dispatch(uint32_t token, uint32_t* args, uint32_t* out_argc);

/* Direct ID3DXEffect replacement (completely bypasses d3dx_effect.c) */
int32_t  ps_vk_router_fx_create(uint32_t eff_obj, uint32_t name_va, uint32_t pool_va);
int32_t  ps_vk_router_fx_call(uint32_t eff_obj, uint32_t method, const uint32_t* args, uint32_t* out_ret);
int32_t  ps_vk_router_fx_set_raw_matrix4_ptr(uint32_t obj, uint32_t handle, const uint32_t* s);
int32_t  ps_vk_router_fx_set_raw_matrices(uint32_t obj, uint32_t handle, uint32_t src_va, uint32_t count);
int32_t  ps_vk_router_fx_set_raw_vec4_ptr(uint32_t obj, uint32_t handle, const uint32_t* s);
int32_t  ps_vk_router_fx_set_texture(uint32_t obj, uint32_t handle, uint32_t tex);
int32_t  ps_vk_router_fx_set_float(uint32_t obj, uint32_t handle, uint32_t fbits);
int32_t  ps_vk_router_fx_get_technique(uint32_t obj, uint32_t idx, uint32_t* out_h);
int32_t  ps_vk_router_fx_set_technique(uint32_t obj, uint32_t handle);
int32_t  ps_vk_router_fx_begin(uint32_t obj, uint32_t out_passes_va);
int32_t  ps_vk_router_fx_begin_pass(uint32_t obj, uint32_t pass);
int32_t  ps_vk_router_fx_commit_changes(uint32_t obj);
int32_t  ps_vk_router_fx_end_pass(uint32_t obj);
int32_t  ps_vk_router_fx_end(uint32_t obj);

/* Direct fast state/draw helpers matching ps_render_engine.c & shard_0054.c */
int32_t  ps_vk_router_try_fast_sm(uint32_t method, uint32_t a0, uint32_t a1, uint32_t a2, const float* const_src);
int32_t  ps_vk_router_set_vertex_decl(uint32_t decl);
int32_t  ps_vk_router_set_rs(uint32_t rs, uint32_t val);
int32_t  ps_vk_router_set_stream_source(uint32_t s, uint32_t vb, uint32_t off, uint32_t str);
int32_t  ps_vk_router_set_indices(uint32_t ib);
int32_t  ps_vk_router_draw_prim(uint32_t prim, uint32_t startV, uint32_t primCnt);
int32_t  ps_vk_router_draw_indexed(uint32_t prim, int32_t baseV, uint32_t minV, uint32_t numV, uint32_t startI, uint32_t primCnt);

/* Cube / Volume texture creation from memory (replaces dxvk_ps_create_*_dummy) */
uint32_t ps_vk_router_create_cube_in_mem(uint32_t src_va, uint32_t len);
uint32_t ps_vk_router_create_vol_in_mem(uint32_t src_va, uint32_t len);

#ifdef __cplusplus
}
#endif
