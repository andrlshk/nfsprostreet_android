#pragma once
/*
 * ps_vk_fx.h — Direct native fx_2_0 -> ps_vk runtime & pipeline-state emitter.
 * Completely bypasses d3dx_effect.c / d3d9_bridge.cpp when vk_native=1.
 *
 * Preserves verified invariants:
 *   - fx_is_colmajor_mat4 canonical column-major storage
 *   - shared parameter pool across effects (numeric + texture slots)
 *   - complete rs_of(0..102) table (fixes 89->186, 102->209)
 *   - exact preshader VM (all 17 opcodes + dot3/dot4/zero + version-stamped cache)
 *   - cfScaleUVs (PROSTREET_UVSCALE_FIX) & cvBlurParams / is_blur_tech skip
 *   - Begin(&np, 1) = D3DXFX_DONOTSAVESTATE (no broken global save/restore!)
 *   - SHADOW_SAMP forced POINT (sh_lin=0)
 *   - Zero-dep SHA-1 trimmed DXSO hash -> dense shader_id in ps_vk_shaders.bin
 */

#include <stdint.h>
#include <stddef.h>
#include <string>
#include <vector>

#include "ps_vk_pipeline.h"

namespace ps_vk {

class ResourceManager;

/* Emitted draw state consumed directly by ps_vk draw path (zero D3D9 intermediate calls) */
struct NativeDrawState {
    uint16_t vs_id          = 0;
    uint16_t ps_id          = 0;
    uint32_t vs_c_count     = 0;
    uint32_t ps_c_count     = 0;
    float    vs_const[256 * 4]{};
    float    ps_const[256 * 4]{};
    uint64_t vs_dirty_mask[4]{};
    uint64_t ps_dirty_mask[4]{};
    const void* vs_slot_pv[256]{};
    const void* ps_slot_pv[256]{};
    uint32_t vs_slot_ver[256]{};
    uint32_t ps_slot_ver[256]{};
    uint16_t vs_slot_base[256]{};
    uint16_t ps_slot_base[256]{};
    uint8_t  vs_slot_tag[256]{}; /* bit0=uv_fix applied, bit1=transpose */
    uint8_t  ps_slot_tag[256]{};

    uint32_t tex_handle[8]{};
    uint32_t samp_val[8][13]{};
    uint16_t samp_mask[8]{};
    uint8_t  samp_is_shadow[8]{};
    uint8_t  samp_used_mask = 0;
    uint8_t  fx_tex_set_mask = 0;
    uint8_t  fx_samp_emitted_mask = 0;

    PipelineKey pipe_key{};
    uint32_t stencil_ref = 0;
    uint32_t blend_factor_argb = 0xFFFFFFFFu;
    float    depth_bias = 0.0f;
    float    slope_scale_depth_bias = 0.0f;
    uint8_t  alpha_test_enable = 0;
    uint8_t  alpha_func = 8; /* D3DCMP_ALWAYS */
    uint8_t  alpha_ref = 0;
    bool     ps_null_explicit = false;
    bool     rs_dirty    = true;
};

class FxRuntime {
public:
    static constexpr uint32_t kMaxEffects = 64;

    using HandleAllocFn = uint32_t (*)(void* ctx, uint32_t kind, uint32_t fx_idx, uint32_t idx);
    using RsCallback    = void (*)(void* ctx, uint32_t d3drs, uint32_t val);

    /* Create effect directly from raw 0xFEFF0901 .fxo bytes in memory */
    int32_t create_effect(const char* label,
                          const uint8_t* fxo_data,
                          uint32_t fxo_size,
                          uint32_t pool_id,
                          const ResourceManager* res_for_shader_ids,
                          HandleAllocFn h_alloc = nullptr,
                          void* h_ctx = nullptr);

    void destroy_all();

    /* Fast parameter setters (return 1 if handled) */
    int32_t set_matrix4(int32_t fx_idx, uint32_t param_idx, const uint32_t* mat16_rowmajor);
    int32_t set_matrix4_colmajor(int32_t fx_idx, uint32_t param_idx, const uint32_t* mat16_colmajor);
    int32_t set_matrices_colmajor(int32_t fx_idx, uint32_t param_idx, const uint32_t* src, uint32_t count);
    int32_t set_vec4(int32_t fx_idx, uint32_t param_idx, const uint32_t* v4);
    int32_t set_float(int32_t fx_idx, uint32_t param_idx, uint32_t fbits);
    int32_t set_scalar_array(int32_t fx_idx, uint32_t param_idx, int kind, const uint32_t* src, uint32_t count);
    int32_t set_vector_array(int32_t fx_idx, uint32_t param_idx, const uint32_t* src, uint32_t count);
    int32_t set_matrix_generic(int32_t fx_idx, uint32_t param_idx, const uint8_t* guest_mem, uint32_t guest_va,
                               uint32_t guest_limit, uint32_t count, bool transpose, bool ptr_array);
    int32_t set_texture(int32_t fx_idx, uint32_t param_idx, uint32_t tex_handle);

    int32_t find_param(int32_t fx_idx, const char* name) const;
    int32_t find_param_by_semantic(int32_t fx_idx, const char* sem) const;
    int32_t find_tech(int32_t fx_idx, const char* name) const;
    int32_t find_pass(int32_t fx_idx, uint32_t tech_idx, const char* name) const;
    int32_t set_technique(int32_t fx_idx, uint32_t tech_idx);

    struct ParamDescInfo {
        const char* name = "";
        const char* sem  = "";
        uint32_t type = 0, cls = 0, rows = 0, cols = 0, elements = 0, flags = 0, n = 0, nanns = 0;
    };
    struct TechDescInfo {
        const char* name = "";
        uint32_t npasses = 0, nanns = 0;
    };
    struct PassDescInfo {
        const char* name = "";
        uint32_t nanns = 0;
    };
    uint32_t get_param_count(int32_t fx_idx) const;
    uint32_t get_tech_count(int32_t fx_idx) const;
    int32_t  get_current_tech(int32_t fx_idx) const;
    bool     get_param_desc(int32_t fx_idx, uint32_t pid, ParamDescInfo* out) const;
    bool     get_ann_desc(int32_t fx_idx, uint32_t aid, ParamDescInfo* out) const;
    bool     get_tech_desc(int32_t fx_idx, uint32_t tid, TechDescInfo* out) const;
    bool     get_pass_desc(int32_t fx_idx, uint32_t tid, uint32_t pass_idx, PassDescInfo* out) const;
    bool     is_colmajor_mat4(int32_t fx_idx, uint32_t pid) const;
    uint32_t get_texture(int32_t fx_idx, uint32_t pid) const;
    bool     set_raw_value(int32_t fx_idx, uint32_t pid, const void* data, uint32_t off, uint32_t bytes);

    /* Cached handle lookup (O(1), zero guest heap allocs in render loop) */
    uint32_t get_param_handle(int32_t fx_idx, uint32_t pid) const;
    uint32_t get_tech_handle(int32_t fx_idx, uint32_t tid) const;
    uint32_t get_pass_handle(int32_t fx_idx, uint32_t tid, uint32_t pass_idx) const;
    uint32_t get_annotation_handle(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx, uint32_t ann_idx) const;
    uint32_t get_annotation_by_name(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx, const char* name) const;
    bool     get_scalar(int32_t fx_idx, uint32_t kind, uint32_t idx, int dst_kind, uint32_t* out_val) const;
    uint32_t get_param_elem_handle(int32_t fx_idx, uint32_t pid, uint32_t elem, HandleAllocFn h_alloc, void* h_ctx);

    /* Respects D3DXFX_DONOTSAVESTATE (flags & 1) */
    int32_t begin(int32_t fx_idx, uint32_t flags, uint32_t* out_passes);
    int32_t begin_pass(int32_t fx_idx, uint32_t pass_idx, NativeDrawState& state,
                       RsCallback rs_cb = nullptr, void* rs_ctx = nullptr);
    int32_t commit_changes(int32_t fx_idx, NativeDrawState& state);
    int32_t end_pass(int32_t fx_idx);
    int32_t end(int32_t fx_idx);

    void set_motion_blur_enabled(bool en) { motion_blur_enabled_ = en; }
    void set_fix_allz_bone(bool en) { fix_allz_bone_ = en; }
    uint32_t effect_count() const { return static_cast<uint32_t>(effects_.size()); }
    uint64_t pres_cache_hits() const { return pres_hits_; }
    uint64_t pres_cache_runs() const { return pres_runs_; }

    /* Complete fx_2_0 render-state opcode -> D3DRS_* table (0..102) */
    static int32_t rs_of(uint32_t op);

    /* Zero-dep FIPS 180-4 SHA-1 helper (computes first 8 bytes matching ps_vk_shaders.bin) */
    static void sha1_prefix8(const uint8_t* data, size_t len, uint8_t out8[8]);

    /* Trims DXSO bytecode to the 0x0000FFFF end token matching DXVK/export_fxo.py SHA-1 */
    static size_t trim_dxso_len(const uint8_t* data, size_t max_len);

private:
    struct ParamVal {
        std::vector<uint32_t> val;
        uint32_t ver = 1;
    };
    struct TexSlot {
        uint32_t tex_handle = 0;
    };
    struct ConstBind {
        char     name[64]{};
        uint16_t regset = 0;
        uint16_t reg    = 0;
        uint16_t count  = 0;
        uint16_t cls    = 0;
        int32_t  param_idx = -1;
        uint8_t  is_uv_scale = 0;
        uint8_t  has_default = 0;
        uint32_t def_val[4]{};
    };
    struct PresInstrState {
        std::vector<ConstBind> inputs;
        std::vector<float>     literals;
        std::vector<uint32_t>  code;
        int32_t                nins = 0;
        bool                   cache_valid = false;
        std::vector<uint32_t>  cache_in_ver;
        std::vector<std::pair<uint16_t, uint16_t>> cache_ranges;
        float                  cache_out[256 * 4]{};
    };
    struct Shader {
        bool                   is_ps = false;
        uint16_t               shader_id = 0;
        uint8_t                sha1_p8[8]{};
        std::vector<ConstBind> consts;
        std::vector<ConstBind> samplers;
        bool                   has_pres = false;
        PresInstrState         pres;
    };
    struct StateEntry {
        uint32_t op = 0, index = 0, type = 0, cls = 0, val = 0;
        uint8_t  kind = 0; /* 0=const,1=shader,2=expr,3=ref,4=param */
        int32_t  ref  = -1;
        int32_t  shader_idx = -1;
    };
    struct Annotation {
        std::string name;
        uint32_t type = 0, cls = 0, rows = 1, cols = 1, elements = 0, n = 0;
        std::vector<uint32_t> val;
        std::string str_val;
        uint32_t handle = 0;
    };
    struct Param {
        std::string name, sem;
        uint32_t type = 0, cls = 0, rows = 0, cols = 0, elements = 0, flags = 0, n = 0;
        uint32_t ann_begin = 0, ann_count = 0, handle = 0;
        bool     is_blur = false, is_colmajor_mat4 = false, is_shared = false, is_shadow = false;
        ParamVal* pv = nullptr;
        TexSlot*  ts = nullptr;
        std::vector<StateEntry> states;
        std::vector<uint32_t>   elem_handles;
    };
    struct CompRS {
        uint16_t rs = 0;
        uint8_t  kind = 0; /* 0=const,1=param */
        uint32_t val = 0;
        int32_t  param_idx = -1;
    };
    struct Pass {
        std::string name;
        uint32_t ann_begin = 0, ann_count = 0, handle = 0;
        std::vector<StateEntry> states;
        std::vector<CompRS>     comp_rs;
        int32_t vs_idx = -1;
        int32_t ps_idx = -1;
        bool    has_ps_null = false;
    };
    struct Tech {
        std::string name;
        uint32_t ann_begin = 0, ann_count = 0, handle = 0;
        bool is_blur_tech = false;
        std::vector<Pass> passes;
    };
    struct Effect {
        std::string name;
        uint32_t pool_id = 0;
        int32_t  cur_tech = 0;
        int32_t  cur_pass = -1;
        std::vector<Param>      params;
        std::vector<Tech>       techs;
        std::vector<Annotation> anns;
        std::vector<Shader>     shaders;
        std::vector<ParamVal*>  owned_pvs;
        std::vector<TexSlot*>   owned_tss;
    };

    void apply_pass_state(Effect& fx, const Pass& ps, bool apply_rs, NativeDrawState& out,
                          RsCallback rs_cb = nullptr, void* rs_ctx = nullptr);
    bool get_ann_range(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx,
                       uint32_t& out_begin, uint32_t& out_count) const;
    void upload_shader(Effect& fx, Shader& sh, NativeDrawState& out);
    bool run_preshader(Effect& fx, Shader& sh, NativeDrawState& out);
    static void apply_rs_to_state(uint32_t d3drs, uint32_t val, NativeDrawState& out);

    std::vector<Effect> effects_;
    uint64_t pres_hits_ = 0;
    uint64_t pres_runs_ = 0;
    bool     motion_blur_enabled_ = true;
    bool     fix_allz_bone_ = true;
};

} // namespace ps_vk
