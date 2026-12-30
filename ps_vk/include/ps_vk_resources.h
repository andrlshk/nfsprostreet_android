#pragma once
/*
 * ps_vk_resources.h — Resource policy, DDS Volume loader, dummy textures,
 * BCn/fallback decode notes, shader pack loader, and VP6 lock lifecycle.
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "ps_vk_caps.h"
#include "ps_vk_loader.h"

namespace ps_vk {

/* Preserved shared pool names from NFSPS_PORT_PLAN.md (0x6e000000 pool) */
static constexpr const char* kSharedTexHeadlight     = "HEADLIGHT_TEXTURE";
static constexpr const char* kSharedTexHeadlightClip = "HEADLIGHT_CLIP_TEXTURE";

struct DdsVolumeHeaderInfo {
    uint32_t width  = 0;
    uint32_t height = 0;
    uint32_t depth  = 0;
    uint32_t mips   = 0;
    uint32_t fourcc = 0;
    bool     is_volume = false;
    bool     is_dxt2_or_4_premult = false; /* note from dxt_decode.h audit */
    size_t   data_offset = 0;
};

struct TextureEntry {
    VkImage       image   = VK_NULL_HANDLE;
    VkImageView   view    = VK_NULL_HANDLE;
    VkDeviceMemory mem    = VK_NULL_HANDLE;
    VkFormat      format  = VK_FORMAT_UNDEFINED;
    uint32_t      width   = 0;
    uint32_t      height  = 0;
    uint32_t      depth   = 1;
    uint32_t      mips    = 1;
    uint32_t      layers  = 1;
    uint32_t      bindless_slot = 0;
    bool          is_cube   = false;
    bool          is_volume = false;
    bool          vp6_locked = false;
};

struct ShaderIndexEntry {
    uint64_t sha1_key = 0;
    char     file_stem[16]{};
    uint8_t  stage = 0;
    uint8_t  mrt_count = 0;
    uint8_t  flags = 0;
    uint8_t  sampler_mask = 0;
    uint16_t c_regs = 0;
    uint16_t sampler_types = 0;
};

class ResourceManager {
public:
    bool init(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev, const DeviceCaps& caps);
    void destroy(const VkFuncs& vk, VkDevice dev);

    /* Create 1x1 0xFF808080 cube dummy (6 faces) & 1x1x1 0xFF808080 volume fallback */
    bool create_default_dummies(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                                VkCommandPool cmd_pool, VkQueue queue);

    /* Parse DDS header for 32x32x32 mips=6/6 volume textures & DXT2/4 premult flag */
    static bool parse_dds_volume_header(const uint8_t* data, size_t size, DdsVolumeHeaderInfo& out);

    /* SHADOW_SAMP: locked POINT (VK_FILTER_NEAREST) + BORDER 0xFFFFFFFF when sh_lin==0 */
    VkSampler create_shadow_sampler(const VkFuncs& vk, VkDevice dev, int32_t sh_lin_forced_zero);

    /* VP6 decoder safety: always drop stale lock on Release() */
    void drop_stale_lock(TextureEntry& tex);

    /* Shared pool registration for HEADLIGHT_TEXTURE / HEADLIGHT_CLIP_TEXTURE */
    void register_shared_texture(const std::string& name, uint32_t handle_id);
    uint32_t lookup_shared_texture(const std::string& name) const;

    /* Shader pack loader (APK AAssetManager or filesystem dir) */
    void set_shader_pack_dir(const std::string& dir, bool bindless, bool fp16);
    void set_asset_manager(AAssetManager* mgr, const std::string& asset_subdir, bool bindless, bool fp16);
    bool load_shader_index();
    uint16_t lookup_shader_id_by_sha1(const uint8_t sha1_p8[8]) const;
    const ShaderIndexEntry* get_shader_entry(uint16_t shader_id) const {
        return (shader_id == 0 || shader_id > shader_index_.size()) ? nullptr : &shader_index_[shader_id - 1u];
    }
    VkShaderModule get_or_load_shader_by_id(const VkFuncs& vk, VkDevice dev, uint16_t shader_id,
                                            bool want_no_alpha_test = false);
    VkShaderModule get_or_load_shader(const VkFuncs& vk, VkDevice dev, const std::string& file_stem,
                                      bool want_no_alpha_test = false);
    uint32_t shader_index_count() const { return static_cast<uint32_t>(shader_index_.size()); }

    VkSampler shadow_sampler() const { return shadow_sampler_; }
    const TextureEntry& dummy_2d() const { return dummy_2d_; }
    const TextureEntry& dummy_cube() const { return dummy_cube_; }
    const TextureEntry& dummy_volume() const { return dummy_volume_; }

private:
    bool read_pack_file(const std::string& rel_path, std::vector<uint8_t>& out) const;
    bool create_solid_image(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                            VkCommandPool cmd_pool, VkQueue queue,
                            uint32_t w, uint32_t h, uint32_t depth, uint32_t layers,
                            bool is_cube, bool is_volume, uint32_t rgba8, TextureEntry& out);

    TextureEntry dummy_2d_;
    TextureEntry dummy_cube_;
    TextureEntry dummy_volume_;
    VkSampler    shadow_sampler_ = VK_NULL_HANDLE;

    AAssetManager*                                  asset_mgr_ = nullptr;
    std::string                                     pack_base_;
    const char*                                     pack_name_ = "spv_fp32_fallback";
    std::unordered_map<std::string, uint32_t>       shared_tex_pool_;
    std::string                                     shader_pack_subdir_;
    std::vector<ShaderIndexEntry>                   shader_index_;
    std::unordered_map<uint64_t, uint16_t>          sha1_to_id_;
    std::unordered_map<std::string, VkShaderModule> shader_cache_;
    std::unordered_map<std::string, VkShaderModule> shader_cache_noat_;
    bool                                            noat_found_any_ = false;
    bool                                            noat_missing_ = false;
    uint32_t                                        noat_miss_streak_ = 0;
};

} // namespace ps_vk
