#pragma once
/*
 * ps_vk_caps.h — Physical device capability probe for Turnip Mesa 27 vs Qualcomm 512.502.0.
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <string>
#include <vector>

#include "ps_vk.h"
#include "ps_vk_loader.h"

namespace ps_vk {

struct VertexFormatCaps {
    bool ubyte4_uscaled  = false; /* fails on Qualcomm 512.502.0 */
    bool short2_sscaled  = false;
    bool short4_sscaled  = false;
    bool udec3_uscaled   = false;
};

struct FormatCaps {
    bool bc1_rgba        = false;
    bool bc2_rgba        = false;
    bool bc3_rgba        = false;
    bool a4r4g4b4        = false;
    bool a1r5g5b5        = false;
    bool r32f_rt         = false;
    bool r32f_sampled    = false;
    bool bgra8_rt        = false;
    bool d24s8_ds        = false;
    bool d32s8_ds        = false;
    VkFormat preferred_ds = VK_FORMAT_D24_UNORM_S8_UINT;
};

struct DeviceCaps {
    uint32_t api_version     = 0;
    uint32_t vendor_id       = 0;
    uint32_t device_id       = 0;
    uint32_t driver_version  = 0;
    uint32_t min_ubo_align   = 256;
    uint32_t non_coherent_atom = 64;
    uint32_t max_push_const  = 128;
    uint32_t max_per_stage_sampled_images = 0;
    float    max_sampler_anisotropy = 1.0f;
    float    timestamp_period_ns = 1.0f;
    VkSampleCountFlags msaa_sample_counts = VK_SAMPLE_COUNT_1_BIT;
    uint8_t  pipeline_cache_uuid[VK_UUID_SIZE]{};
    char     device_name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE] = {};
    bool     is_turnip       = false;
    bool     is_qualcomm_prop = false;

    /* Extensions */
    bool has_push_descriptor       = false;
    bool has_descriptor_indexing   = false;
    bool has_multiview             = false;
    bool has_float16_int8          = false;
    bool has_16bit_storage         = false;
    bool has_custom_border_color   = false;
    bool has_depth_clip_enable     = false;
    bool has_demote_to_helper      = false;
    bool has_robustness2           = false;
    bool has_maintenance1          = false; /* negative viewport height */
    bool has_bc_compression        = false;

    /* Fine-grained features */
    bool feat_shader_float16                     = false;
    bool feat_desc_idx_sampled_nonuniform        = false;
    bool feat_desc_idx_partially_bound           = false;
    bool feat_desc_idx_update_after_bind         = false;
    bool feat_desc_idx_update_unused_pending     = false;
    bool feat_runtime_descriptor_array           = false;
    bool feat_multiview                          = false;
    bool feat_null_descriptor            = false;
    bool feat_custom_border_color        = false;
    bool feat_sampler_anisotropy         = false;

    FormatCaps       fmts;
    VertexFormatCaps vfmts;

    /* Resolved runtime policy */
    bool use_bindless    = false;
    bool use_fp16        = false;
    bool use_multiview   = false;
    bool use_bc_textures = false;
    bool use_cube_rgba8  = true;

    std::vector<const char*> enabled_extensions;

    void probe(const VkFuncs& vk, VkPhysicalDevice phys, const PsVkConfig& cfg);
    void log_summary() const;
    std::string cache_suffix() const;
};

} // namespace ps_vk
