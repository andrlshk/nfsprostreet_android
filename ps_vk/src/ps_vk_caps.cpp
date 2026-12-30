#include "ps_vk_caps.h"

#include <android/log.h>
#include <cstdio>
#include <cstring>

namespace ps_vk {

static bool has_ext(const std::vector<VkExtensionProperties>& list, const char* name) {
    for (const auto& e : list) {
        if (std::strcmp(e.extensionName, name) == 0) return true;
    }
    return false;
}

void DeviceCaps::probe(const VkFuncs& vk, VkPhysicalDevice phys, const PsVkConfig& cfg) {
    enabled_extensions.clear();

    VkPhysicalDeviceProperties props{};
    vk.get_phys_props(phys, &props);
    api_version      = props.apiVersion;
    vendor_id        = props.vendorID;
    device_id        = props.deviceID;
    driver_version   = props.driverVersion;
    min_ubo_align    = static_cast<uint32_t>(props.limits.minUniformBufferOffsetAlignment);
    non_coherent_atom = static_cast<uint32_t>(props.limits.nonCoherentAtomSize);
    max_push_const   = props.limits.maxPushConstantsSize;
    max_per_stage_sampled_images = props.limits.maxPerStageDescriptorSampledImages;
    max_sampler_anisotropy = props.limits.maxSamplerAnisotropy;
    timestamp_period_ns = props.limits.timestampPeriod;
    msaa_sample_counts = props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts;
    std::memcpy(pipeline_cache_uuid, props.pipelineCacheUUID, VK_UUID_SIZE);
    std::strncpy(device_name, props.deviceName, sizeof(device_name) - 1);

    VkPhysicalDeviceFeatures base_feats{};
    vk.get_phys_features(phys, &base_feats);
    has_bc_compression = (base_feats.textureCompressionBC == VK_TRUE);
    feat_sampler_anisotropy = (base_feats.samplerAnisotropy == VK_TRUE) && (max_sampler_anisotropy > 1.0f);

    uint32_t ext_count = 0;
    vk.enum_dev_ext_props(phys, nullptr, &ext_count, nullptr);
    std::vector<VkExtensionProperties> exts(ext_count);
    if (ext_count > 0) {
        vk.enum_dev_ext_props(phys, nullptr, &ext_count, exts.data());
    }

    is_turnip = (std::strstr(device_name, "Turnip") != nullptr) ||
                has_ext(exts, "VK_VALVE_mutable_descriptor_type") ||
                (cfg.turnip != 0 && vendor_id == 0x5143 && api_version >= VK_API_VERSION_1_3);
    is_qualcomm_prop = (vendor_id == 0x5143) && !is_turnip;

    has_maintenance1        = (api_version >= VK_API_VERSION_1_1) || has_ext(exts, "VK_KHR_maintenance1");
    has_push_descriptor     = has_ext(exts, "VK_KHR_push_descriptor");
    has_descriptor_indexing = (api_version >= VK_API_VERSION_1_2) || has_ext(exts, "VK_EXT_descriptor_indexing");
    has_multiview           = (api_version >= VK_API_VERSION_1_1) || has_ext(exts, "VK_KHR_multiview");
    has_float16_int8        = (api_version >= VK_API_VERSION_1_2) || has_ext(exts, "VK_KHR_shader_float16_int8");
    has_16bit_storage       = (api_version >= VK_API_VERSION_1_1) || has_ext(exts, "VK_KHR_16bit_storage");
    has_custom_border_color = has_ext(exts, "VK_EXT_custom_border_color");
    has_depth_clip_enable   = has_ext(exts, "VK_EXT_depth_clip_enable");
    has_demote_to_helper    = (api_version >= VK_API_VERSION_1_3) || has_ext(exts, "VK_EXT_shader_demote_to_helper_invocation");
    has_robustness2         = has_ext(exts, "VK_EXT_robustness2");

    /* Query extended features cleanly via Vulkan 1.1+ pNext chain */
    if (vk.get_phys_features2 && api_version >= VK_API_VERSION_1_1) {
        VkPhysicalDeviceDescriptorIndexingFeatures di{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES};
        VkPhysicalDeviceShaderFloat16Int8Features f16{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
        VkPhysicalDeviceMultiviewFeatures mv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES};
        VkPhysicalDeviceCustomBorderColorFeaturesEXT cb{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT};
        VkPhysicalDeviceRobustness2FeaturesEXT rb{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};

        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.pNext = &di;
        di.pNext = &f16;
        f16.pNext = &mv;
        void** tail = &mv.pNext;
        if (has_custom_border_color) { *tail = &cb; tail = &cb.pNext; }
        if (has_robustness2)         { *tail = &rb; tail = &rb.pNext; }

        vk.get_phys_features2(phys, &f2);
        feat_desc_idx_sampled_nonuniform        = (di.shaderSampledImageArrayNonUniformIndexing == VK_TRUE);
        feat_desc_idx_partially_bound           = (di.descriptorBindingPartiallyBound == VK_TRUE);
        feat_desc_idx_update_after_bind         = (di.descriptorBindingSampledImageUpdateAfterBind == VK_TRUE);
        feat_desc_idx_update_unused_pending     = (di.descriptorBindingUpdateUnusedWhilePending == VK_TRUE);
        feat_runtime_descriptor_array           = (di.runtimeDescriptorArray == VK_TRUE);
        feat_shader_float16                     = (f16.shaderFloat16 == VK_TRUE);
        feat_multiview                   = (mv.multiview == VK_TRUE);
        feat_custom_border_color         = (cb.customBorderColors == VK_TRUE);
        feat_null_descriptor             = (rb.nullDescriptor == VK_TRUE);
    }

    /* Texture & RT format probes */
    auto check_opt = [&](VkFormat fmt, VkFormatFeatureFlags bits) {
        VkFormatProperties fp{};
        vk.get_phys_format_props(phys, fmt, &fp);
        return (fp.optimalTilingFeatures & bits) == bits;
    };
    fmts.bc1_rgba     = has_bc_compression && check_opt(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.bc2_rgba     = has_bc_compression && check_opt(VK_FORMAT_BC2_UNORM_BLOCK, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.bc3_rgba     = has_bc_compression && check_opt(VK_FORMAT_BC3_UNORM_BLOCK, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.a4r4g4b4     = check_opt(VK_FORMAT_A4R4G4B4_UNORM_PACK16, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.a1r5g5b5     = check_opt(VK_FORMAT_A1R5G5B5_UNORM_PACK16, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.r32f_rt      = check_opt(VK_FORMAT_R32_SFLOAT, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
    fmts.r32f_sampled = check_opt(VK_FORMAT_R32_SFLOAT, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
    fmts.bgra8_rt     = check_opt(VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
    fmts.d24s8_ds     = check_opt(VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
    fmts.d32s8_ds     = check_opt(VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
    fmts.preferred_ds = fmts.d24s8_ds ? VK_FORMAT_D24_UNORM_S8_UINT : VK_FORMAT_D32_SFLOAT_S8_UINT;

    /* Vertex format probes (UBYTE4/SHORT2/SHORT4/UDEC3 fail on Qualcomm 512.502.0) */
    auto check_buf = [&](VkFormat fmt) {
        VkFormatProperties fp{};
        vk.get_phys_format_props(phys, fmt, &fp);
        return (fp.bufferFeatures & VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT) != 0;
    };
    vfmts.ubyte4_uscaled = check_buf(VK_FORMAT_R8G8B8A8_USCALED);
    vfmts.short2_sscaled = check_buf(VK_FORMAT_R16G16_SSCALED);
    vfmts.short4_sscaled = check_buf(VK_FORMAT_R16G16B16A16_SSCALED);
    vfmts.udec3_uscaled  = check_buf(VK_FORMAT_A2B10G10R10_USCALED_PACK32);

    /* Resolve runtime policy (VkPhysicalDeviceDescriptorIndexingFeatures covers SAMPLER under SampledImageUpdateAfterBind) */
    bool bindless_hw = has_push_descriptor && has_descriptor_indexing &&
                       feat_desc_idx_sampled_nonuniform && feat_desc_idx_partially_bound &&
                       feat_desc_idx_update_after_bind && feat_runtime_descriptor_array &&
                       (max_per_stage_sampled_images >= (4096u + 256u + 64u));
    if (cfg.vk_bindless == 0) use_bindless = false;
    else                      use_bindless = bindless_hw;

    use_fp16        = (cfg.vk_fp16 != 0) && has_float16_int8 && feat_shader_float16 && use_bindless;
    use_multiview   = (cfg.vk_multiview_cube != 0) && has_multiview && feat_multiview;
    use_bc_textures = fmts.bc1_rgba && fmts.bc2_rgba && fmts.bc3_rgba;
    use_cube_rgba8  = (cfg.cube_rgba8 != 0) || !use_bc_textures;

    enabled_extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    if (api_version < VK_API_VERSION_1_1 && has_ext(exts, "VK_KHR_maintenance1"))
        enabled_extensions.push_back("VK_KHR_maintenance1");
    if (has_push_descriptor)
        enabled_extensions.push_back("VK_KHR_push_descriptor");
    if (api_version < VK_API_VERSION_1_2 && has_descriptor_indexing)
        enabled_extensions.push_back("VK_EXT_descriptor_indexing");
    if (api_version < VK_API_VERSION_1_2 && has_float16_int8)
        enabled_extensions.push_back("VK_KHR_shader_float16_int8");
    if (api_version < VK_API_VERSION_1_1 && has_multiview)
        enabled_extensions.push_back("VK_KHR_multiview");
    if (has_custom_border_color && feat_custom_border_color)
        enabled_extensions.push_back("VK_EXT_custom_border_color");
    if (has_robustness2 && feat_null_descriptor)
        enabled_extensions.push_back("VK_EXT_robustness2");
    if (has_depth_clip_enable)
        enabled_extensions.push_back("VK_EXT_depth_clip_enable");
    if (api_version < VK_API_VERSION_1_3 && has_demote_to_helper)
        enabled_extensions.push_back("VK_EXT_shader_demote_to_helper_invocation");
}

std::string DeviceCaps::cache_suffix() const {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < VK_UUID_SIZE; ++i) {
        h ^= pipeline_cache_uuid[i];
        h *= 1099511628211ull;
    }
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%04x_%04x_%x_%016llx",
                  vendor_id, device_id, driver_version, (unsigned long long)h);
    return std::string(buf);
}

void DeviceCaps::log_summary() const {
    __android_log_print(
        ANDROID_LOG_INFO, "ps_vk",
        "CAPS dev=\"%s\" api=%u.%u drv=0x%x turnip=%d bindless=%d fp16=%d mv=%d bc=%d cube_rgba8=%d "
        "push=%d di=%d max_samp=%u aniso=%.0f(%d) r32f_rt=%d d24s8=%d vfmt[u4=%d s2=%d s4=%d ud3=%d] ts_ns=%.2f",
        device_name,
        VK_API_VERSION_MAJOR(api_version), VK_API_VERSION_MINOR(api_version),
        driver_version,
        int(is_turnip), int(use_bindless), int(use_fp16), int(use_multiview),
        int(use_bc_textures), int(use_cube_rgba8),
        int(has_push_descriptor), int(has_descriptor_indexing),
        max_per_stage_sampled_images,
        static_cast<double>(max_sampler_anisotropy), int(feat_sampler_anisotropy),
        int(fmts.r32f_rt), int(fmts.d24s8_ds),
        int(vfmts.ubyte4_uscaled), int(vfmts.short2_sscaled),
        int(vfmts.short4_sscaled), int(vfmts.udec3_uscaled),
        static_cast<double>(timestamp_period_ns));
}

} // namespace ps_vk
