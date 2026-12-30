#pragma once
/*
 * ps_vk_pipeline.h — Direct VkGraphicsPipeline cache keyed by D3D9/fx_2_0 state.
 * Stores persistent VkPipelineCache on disk (/sdcard/nfsps/ps_vk_pipeline.cache).
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <unordered_map>
#include <vector>

#include "ps_vk_caps.h"
#include "ps_vk_loader.h"

namespace ps_vk {

struct D3D9VertexElement {
    uint16_t stream;
    uint16_t offset;
    uint8_t  type;        /* D3DDECLTYPE_* */
    uint8_t  method;
    uint8_t  usage;       /* D3DDECLUSAGE_* */
    uint8_t  usage_index;
};

struct VertexLayoutInfo {
    uint32_t id = 0;
    uint32_t stride[4]{};
    std::vector<VkVertexInputBindingDescription>   bindings;
    std::vector<VkVertexInputAttributeDescription> attrs;
};

/* Canonical packed pipeline key (zero uninitialized padding!) */
struct PipelineKey {
    uint64_t render_pass_id   = 0; /* compact reversible (c0, c1, d) format tags */
    uint16_t vs_id            = 0;
    uint16_t ps_id            = 0;
    uint16_t vtx_layout_id    = 0;
    uint16_t stride0          = 0;
    uint8_t  subpass          = 0;
    uint8_t  color_att_cnt    = 1;

    /* Blend state */
    uint8_t  blend_enable     = 0;
    uint8_t  src_blend        = 2; /* ONE */
    uint8_t  dst_blend        = 1; /* ZERO */
    uint8_t  blend_op         = 1; /* ADD */
    uint8_t  sep_alpha        = 0;
    uint8_t  src_blend_alpha  = 2;
    uint8_t  dst_blend_alpha  = 1;
    uint8_t  blend_op_alpha   = 1;
    uint8_t  color_write_mask  = 0xF;
    uint8_t  color_write_mask1 = 0xF;

    /* Depth / Stencil / Raster */
    uint8_t  z_enable         = 1;
    uint8_t  z_write_enable   = 1;
    uint8_t  z_func           = 4; /* D3DCMP_LESSEQUAL */
    uint8_t  cull_mode        = 3; /* D3DCULL_CCW */
    uint8_t  fill_mode        = 3; /* D3DFILL_SOLID */
    uint8_t  stencil_enable   = 0;
    uint8_t  stencil_func     = 8; /* ALWAYS */
    uint8_t  stencil_fail     = 1; /* KEEP */
    uint8_t  stencil_zfail    = 1;
    uint8_t  stencil_pass     = 1;
    uint8_t  stencil_mask     = 0xFF;
    uint8_t  stencil_wmask    = 0xFF;
    uint8_t  two_sided_stencil = 0;
    uint8_t  stencil_ccw_func  = 8; /* ALWAYS */
    uint8_t  stencil_ccw_fail  = 1; /* KEEP */
    uint8_t  stencil_ccw_zfail = 1;
    uint8_t  stencil_ccw_pass  = 1;
    uint8_t  prim_topology    = 4; /* D3DPT_TRIANGLELIST */
    uint8_t  alpha_test_en    = 0; /* 0 = ALPHATEST-free SPV (Early-Z/LRZ), 1 = AT SPV */
    uint8_t  sample_count     = 1; /* 1, 2, or 4 (on-tile TBDR MSAA) */

    bool operator==(const PipelineKey& o) const;
};
static_assert(sizeof(PipelineKey) == 48, "PipelineKey must stay tightly packed (48B)");

struct PipelineKeyHash {
    size_t operator()(const PipelineKey& k) const;
};

class ResourceManager;

class PipelineCache {
public:
    bool init(const VkFuncs& vk, VkDevice dev, const char* disk_cache_path);
    void set_dyn_depth_bias(bool en) { dyn_db_ = en; }
    void destroy(const VkFuncs& vk, VkDevice dev, const char* disk_cache_path,
                 const char* manifest_path = nullptr);

    /* Prewarm known pipelines from manifest during init (zero object skipping in race). */
    void prewarm_from_manifest(const VkFuncs& vk,
                               VkDevice dev,
                               VkPipelineLayout layout,
                               ResourceManager& res,
                               const char* manifest_path);

    /* Periodic atomic save of VkPipelineCache + key manifest if dirty. */
    void maybe_save_cache(const VkFuncs& vk,
                          VkDevice dev,
                          const char* disk_cache_path,
                          const char* manifest_path);

    /* Register canonical D3D9 vertex declaration mapped to VS_IN_LOC (0..15) */
    uint16_t register_vertex_decl(const D3D9VertexElement* elems, uint32_t count,
                                  const uint32_t stream_strides[4], const DeviceCaps& caps);

    VkPipeline get_or_create(const VkFuncs& vk,
                             VkDevice dev,
                             VkPipelineLayout layout,
                             VkRenderPass rp,
                             VkShaderModule vs_mod,
                             VkShaderModule ps_mod,
                             const PipelineKey& key);

    const VertexLayoutInfo* get_vertex_layout(uint16_t id) const {
        return (id == 0 || id > vtx_layouts_.size()) ? nullptr : &vtx_layouts_[id - 1u];
    }

    static uint64_t make_rp_compat_id(VkFormat c0_fmt, VkFormat d_fmt,
                                      VkFormat c1_fmt = VK_FORMAT_UNDEFINED);
    static void decode_rp_compat_id(uint64_t compat_id,
                                    VkFormat& out_c0, VkFormat& out_c1, VkFormat& out_d);

    uint32_t pipeline_count() const { return static_cast<uint32_t>(cache_.size()); }
    uint64_t hits() const { return hits_; }
    uint64_t misses() const { return misses_; }

    /* Shared D3D9 -> Vulkan state mapping helpers */
    static VkBlendFactor   map_blend(uint32_t d3d);
    static VkBlendOp       map_blend_op(uint32_t d3d);
    static VkCompareOp     map_cmp(uint32_t d3d);
    static VkStencilOp     map_stencil_op(uint32_t d3d);
    static VkCullModeFlags map_cull(uint32_t d3d);
    static VkPrimitiveTopology map_topology(uint32_t d3d);
    static VkFormat        map_decl_type(uint8_t decl_type, const DeviceCaps& caps);
    static uint32_t        map_vs_in_location(uint8_t usage, uint8_t usage_index);

private:
    void save_disk_cache(const VkFuncs& vk, VkDevice dev, const char* path) const;
    void save_manifest(const char* path) const;
    static uint64_t hash_vertex_layout(const VertexLayoutInfo& vl);

    VkPipelineCache vk_cache_ = VK_NULL_HANDLE;
    bool dyn_db_ = true;
    std::vector<VertexLayoutInfo> vtx_layouts_;
    std::unordered_map<uint64_t, uint16_t> vl_hash_to_id_;
    std::unordered_map<PipelineKey, VkPipeline, PipelineKeyHash> cache_;
    uint64_t hits_ = 0;
    uint64_t misses_ = 0;
    uint32_t last_saved_cnt_ = 0;
    uint64_t last_save_ms_ = 0;
    bool     dirty_ = false;
};

} // namespace ps_vk
