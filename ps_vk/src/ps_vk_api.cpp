#include "ps_vk.h"
#include "ps_vk_device.h"

#include <cstdlib>
#include <cstdio>
#include <cstring>

struct PsVkContext {
    ps_vk::Device dev;
    PsVkContext(const PsVkConfig& cfg, const PsVkCallbacks& cb) : dev(cfg, cb) {}
};

extern "C" {

void ps_vk_default_config(PsVkConfig* out) {
    if (!out) return;
    std::memset(out, 0, sizeof(*out));
    out->vk_native            = 1; /* Native ps_vk backend ON by default for v1.0+ */
    out->vk_fp16              = 1; /* FP16 shader path verified on device */
    out->vk_bindless          = -1; /* auto probe */
    out->vk_vol_guard         = 1;
    out->prepass_opt          = 1;
    out->vk_merge_08_12       = 1;
    out->vk_merge_17_18       = 1;
    out->vk_bloom_opt         = 0; /* Phase 2-3 slot */
    out->vk_motion_blur       = 1; /* Keep original #09/#12 motion blur ON! */
    out->vk_multiview_cube    = 0; /* opt-in after VS ViewIndex specialization */
    out->fix_allz_bone        = 1; /* Runtime toggle 0/1 pending bisect */
    out->turnip               = 0; /* System Vulkan driver by default (safe across Adreno 8xx / Mali / PowerVR) */
    out->sh_res               = 2; /* 1600x1600 */
    out->sh_lin               = 0; /* MUST stay 0 (manual 5-tap binary PCF) */
    out->cube_rgba8           = 1;
    out->max_frames_in_flight = 3;
    out->win_wait_ms          = 5000;
    out->pass_ts              = 0;
    out->vk_alpha_test        = 1;
    out->fg_liveness          = 1;
    out->pp_dbg               = 0;
    out->pp_dump_at           = 0;
    out->vk_pre_t             = 1;
    out->vk_dyn_db            = 1;
    out->vk_vvl               = 0;
    out->cmd_queue            = 0; /* Sync inline default: avoids random Turnip DEVICE_LOST (vc232/vc233) */
}

int32_t ps_vk_parse_cfg_file(const char* path, PsVkConfig* cfg) {
    if (!path || !cfg) return 0;
    FILE* f = std::fopen(path, "r");
    if (!f) return 0;
    char line[256];
    int32_t applied = 0;
    /* Handles missing trailing newline safely */
    while (std::fgets(line, sizeof(line), f)) {
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char* key = line;
        while (*key == ' ' || *key == '\t') ++key;
        if (*key == '#' || *key == ';') continue;
        const int32_t val = std::atoi(eq + 1);

        if      (std::strcmp(key, "vk_native") == 0)         cfg->vk_native = val;
        else if (std::strcmp(key, "vk_fp16") == 0)           cfg->vk_fp16 = val;
        else if (std::strcmp(key, "vk_bindless") == 0)       cfg->vk_bindless = val;
        else if (std::strcmp(key, "vk_vol_guard") == 0)      cfg->vk_vol_guard = val;
        else if (std::strcmp(key, "prepass_opt") == 0)       cfg->prepass_opt = val;
        else if (std::strcmp(key, "vk_merge_08_12") == 0)    cfg->vk_merge_08_12 = val;
        else if (std::strcmp(key, "vk_merge_17_18") == 0)    cfg->vk_merge_17_18 = val;
        else if (std::strcmp(key, "vk_bloom_opt") == 0)      cfg->vk_bloom_opt = val;
        else if (std::strcmp(key, "vk_motion_blur") == 0)    cfg->vk_motion_blur = val;
        else if (std::strcmp(key, "vk_multiview_cube") == 0) cfg->vk_multiview_cube = val;
        else if (std::strcmp(key, "fix_allz_bone") == 0)     cfg->fix_allz_bone = val;
        else if (std::strcmp(key, "turnip") == 0)            cfg->turnip = val;
        else if (std::strcmp(key, "sh_res") == 0)            cfg->sh_res = (val < 2) ? 2 : val;
        else if (std::strcmp(key, "sh_lin") == 0)            cfg->sh_lin = 0; /* hard policy lock */
        else if (std::strcmp(key, "cube_rgba8") == 0)        cfg->cube_rgba8 = val;
        else if (std::strcmp(key, "bb_count") == 0)          cfg->max_frames_in_flight = (val < 1) ? 1 : (val > 3 ? 3 : val);
        else if (std::strcmp(key, "pass_ts") == 0)           cfg->pass_ts = val;
        else if (std::strcmp(key, "vk_alpha_test") == 0)     cfg->vk_alpha_test = val;
        else if (std::strcmp(key, "fg_liveness") == 0)       cfg->fg_liveness = val;
        else if (std::strcmp(key, "pp_dbg") == 0)            cfg->pp_dbg = val;
        else if (std::strcmp(key, "pp_dump_at") == 0)        cfg->pp_dump_at = val;
        else if (std::strcmp(key, "vk_pre_t") == 0)          cfg->vk_pre_t = val;
        else if (std::strcmp(key, "vk_dyn_db") == 0)         cfg->vk_dyn_db = val;
        else if (std::strcmp(key, "vk_vvl") == 0)            cfg->vk_vvl = val;
        else if (std::strcmp(key, "cmd_queue") == 0)         cfg->cmd_queue = val;
        else continue;
        ++applied;
    }
    std::fclose(f);
    return applied;
}

PsVkContext* ps_vk_create(const PsVkConfig* cfg, const PsVkCallbacks* cb) {
    PsVkConfig eff{};
    if (cfg) eff = *cfg;
    else ps_vk_default_config(&eff);
    PsVkCallbacks eff_cb{};
    if (cb) eff_cb = *cb;
    return new (std::nothrow) PsVkContext(eff, eff_cb);
}

void ps_vk_destroy(PsVkContext* ctx) {
    delete ctx;
}

int32_t ps_vk_set_shader_pack_dir(PsVkContext* ctx, const char* dir_path) {
    return (ctx && ctx->dev.set_shader_pack_dir(dir_path)) ? 1 : 0;
}

int32_t ps_vk_set_asset_manager(PsVkContext* ctx, AAssetManager* mgr, const char* asset_subdir) {
    return (ctx && ctx->dev.set_asset_manager(mgr, asset_subdir)) ? 1 : 0;
}

int32_t ps_vk_init_device(PsVkContext* ctx, ANativeWindow* win, uint32_t w, uint32_t h) {
    return (ctx && ctx->dev.init(win, w, h)) ? 1 : 0;
}

int32_t ps_vk_on_resize(PsVkContext* ctx, ANativeWindow* win, uint32_t w, uint32_t h) {
    return (ctx && ctx->dev.resize(win, w, h)) ? 1 : 0;
}

int32_t ps_vk_begin_frame(PsVkContext* ctx) {
    return (ctx && ctx->dev.begin_frame()) ? 1 : 0;
}

int32_t ps_vk_end_frame_present(PsVkContext* ctx, uint32_t fps_value) {
    return (ctx && ctx->dev.end_frame_present(fps_value)) ? 1 : 0;
}

void ps_vk_get_stats(const PsVkContext* ctx, PsVkStats* out) {
    if (ctx && out) ctx->dev.fill_stats(out);
}

int32_t ps_vk_fx_create(PsVkContext* ctx, const char* label, const uint8_t* fxo_data,
                        uint32_t fxo_size, uint32_t pool_id) {
    return ctx ? ctx->dev.fx().create_effect(label, fxo_data, fxo_size, pool_id, &ctx->dev.resources()) : -1;
}
int32_t ps_vk_fx_find_param(const PsVkContext* ctx, int32_t fx_idx, const char* name) {
    return ctx ? ctx->dev.fx().find_param(fx_idx, name) : -1;
}
int32_t ps_vk_fx_find_tech(const PsVkContext* ctx, int32_t fx_idx, const char* name) {
    return ctx ? ctx->dev.fx().find_tech(fx_idx, name) : -1;
}
int32_t ps_vk_fx_set_matrix4(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* mat16_row) {
    return ctx ? ctx->dev.fx().set_matrix4(fx_idx, param_idx, mat16_row) : 0;
}
int32_t ps_vk_fx_set_matrices_colmajor(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* src, uint32_t count) {
    return ctx ? ctx->dev.fx().set_matrices_colmajor(fx_idx, param_idx, src, count) : 0;
}
int32_t ps_vk_fx_set_vec4(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, const uint32_t* v4) {
    return ctx ? ctx->dev.fx().set_vec4(fx_idx, param_idx, v4) : 0;
}
int32_t ps_vk_fx_set_float(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, uint32_t fbits) {
    return ctx ? ctx->dev.fx().set_float(fx_idx, param_idx, fbits) : 0;
}
int32_t ps_vk_fx_set_texture(PsVkContext* ctx, int32_t fx_idx, uint32_t param_idx, uint32_t tex_handle) {
    return ctx ? ctx->dev.fx().set_texture(fx_idx, param_idx, tex_handle) : 0;
}
int32_t ps_vk_fx_set_technique(PsVkContext* ctx, int32_t fx_idx, uint32_t tech_idx) {
    return ctx ? ctx->dev.fx().set_technique(fx_idx, tech_idx) : 0;
}
int32_t ps_vk_fx_begin(PsVkContext* ctx, int32_t fx_idx, uint32_t flags, uint32_t* out_passes) {
    return ctx ? ctx->dev.fx().begin(fx_idx, flags, out_passes) : 0;
}
int32_t ps_vk_fx_begin_pass(PsVkContext* ctx, int32_t fx_idx, uint32_t pass_idx) {
    return ctx ? ctx->dev.fx().begin_pass(fx_idx, pass_idx, ctx->dev.draw_state()) : 0;
}
int32_t ps_vk_fx_commit(PsVkContext* ctx, int32_t fx_idx) {
    return ctx ? ctx->dev.fx().commit_changes(fx_idx, ctx->dev.draw_state()) : 0;
}
int32_t ps_vk_fx_end_pass(PsVkContext* ctx, int32_t fx_idx) {
    return ctx ? ctx->dev.fx().end_pass(fx_idx) : 0;
}
int32_t ps_vk_fx_end(PsVkContext* ctx, int32_t fx_idx) {
    return ctx ? ctx->dev.fx().end(fx_idx) : 0;
}

uint32_t ps_vk_shadow_res(int32_t sh_res_opt) {
    /* ShadowDetail (opt 0x0e) = ps_sh_res(): 2 = 1600x1600, 3 = 2048x2048 */
    return (sh_res_opt >= 3) ? 2048u : 1600u;
}

int32_t ps_vk_shadow_linear_allowed(void) {
    return 0; /* sh_lin=0 enforced */
}

int32_t ps_vk_fx_begin_saves_state(uint32_t d3dxfx_flags) {
    /* D3DXFX_DONOTSAVESTATE = 1 -> Begin(&np, 1) does NOT save state */
    return (d3dxfx_flags & 1u) ? 0 : 1;
}

uint32_t ps_vk_adapter_modes(uint32_t native_w, uint32_t native_h,
                             PsVkDisplayMode* out, uint32_t max_out) {
    /* Use physical ANativeWindow dimensions from env so downscaled boot (e.g. 1600x720)
     * still advertises the full 480p..native ladder matching the device's exact AR.
     * Formula MUST match boot.c ResTab @ 0x00990540 1:1. */
    uint32_t nat_w = native_w, nat_h = native_h;
    const char* ew = std::getenv("PROSTREET_NATIVE_W");
    const char* eh = std::getenv("PROSTREET_NATIVE_H");
    if (ew && std::atoi(ew) >= 640 && eh && std::atoi(eh) >= 360) {
        nat_w = static_cast<uint32_t>(std::atoi(ew));
        nat_h = static_cast<uint32_t>(std::atoi(eh));
    }
    if (nat_h > nat_w) { uint32_t t = nat_w; nat_w = nat_h; nat_h = t; }
    if (nat_w < 640u || nat_h < 360u) { nat_w = 2400u; nat_h = 1080u; }
    double screen_ar = static_cast<double>(nat_w) / static_cast<double>(nat_h);
    const char* ea = std::getenv("PROSTREET_ASPECT");
    if (ea && std::atof(ea) > 1.0) screen_ar = std::atof(ea);

    static const uint32_t k_ref_h[11] = {
        480u, 540u, 576u, 600u, 648u, 720u, 768u, 810u, 864u, 960u, 1080u
    };
    const uint32_t rates[] = {60u, 90u, 120u};
    PsVkDisplayMode buf[64];
    uint32_t count = 0;
    auto push_unique = [&](uint32_t w, uint32_t h, uint32_t hz) {
        if (count >= 64u || w == 0u || h == 0u) return;
        for (uint32_t i = 0; i < count; ++i) {
            if (buf[i].width == w && buf[i].height == h && buf[i].refresh_hz == hz) return;
        }
        buf[count++] = {w, h, hz};
    };
    const double hs = (nat_h > 480u) ? (static_cast<double>(nat_h - 480u) / (1080.0 - 480.0)) : 0.0;
    for (int i = 0; i < 11; ++i) {
        uint32_t h, w;
        if (i == 10 || nat_h <= 480u) {
            h = nat_h;
            w = nat_w;
        } else if (i == 0) {
            h = 480u;
            w = static_cast<uint32_t>(static_cast<double>(h) * screen_ar + 0.5) & ~1u;
        } else {
            h = static_cast<uint32_t>(480.0 + static_cast<double>(k_ref_h[i] - 480u) * hs + 0.5) & ~1u;
            w = static_cast<uint32_t>(static_cast<double>(h) * screen_ar + 0.5) & ~1u;
        }
        if (w > nat_w) w = nat_w;
        if (h > nat_h) h = nat_h;
        for (uint32_t hz : rates) push_unique(w, h, hz);
    }
    if (!out || max_out == 0) return count;
    const uint32_t n = (count < max_out) ? count : max_out;
    for (uint32_t i = 0; i < n; ++i) out[i] = buf[i];
    return n;
}

} // extern "C"
