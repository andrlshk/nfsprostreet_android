#include "ps_vk_resources.h"
#include "ps_vk_staging.h"

#include <android/asset_manager.h>
#include <android/log.h>
#include <cstdio>
#include <cstring>

namespace ps_vk {

static constexpr uint32_t make_fourcc(char a, char b, char c, char d) {
    return static_cast<uint32_t>(a) |
           (static_cast<uint32_t>(b) << 8) |
           (static_cast<uint32_t>(c) << 16) |
           (static_cast<uint32_t>(d) << 24);
}

static uint32_t read_le32(const uint8_t* p) {
    uint32_t v = 0;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

static uint32_t find_mem_type(const VkFuncs& vk, VkPhysicalDevice phys,
                              uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp{};
    vk.get_phys_mem_props(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    }
    return UINT32_MAX;
}

bool ResourceManager::init(const VkFuncs& vk, VkPhysicalDevice /*phys*/, VkDevice dev,
                           const DeviceCaps& caps) {
    (void)caps;
    shadow_sampler_ = create_shadow_sampler(vk, dev, 0); /* sh_lin=0 forced */
    return shadow_sampler_ != VK_NULL_HANDLE;
}

void ResourceManager::destroy(const VkFuncs& vk, VkDevice dev) {
    for (auto& kv : shader_cache_noat_) {
        if (!kv.second) continue;
        auto it = shader_cache_.find(kv.first);
        if (it != shader_cache_.end() && it->second == kv.second) continue;
        vk.destroy_shader_module(dev, kv.second, nullptr);
    }
    shader_cache_noat_.clear();
    for (auto& kv : shader_cache_) {
        if (kv.second) vk.destroy_shader_module(dev, kv.second, nullptr);
    }
    shader_cache_.clear();

    if (shadow_sampler_) {
        vk.destroy_sampler(dev, shadow_sampler_, nullptr);
        shadow_sampler_ = VK_NULL_HANDLE;
    }
    auto kill_tex = [&](TextureEntry& t) {
        if (t.view)  vk.destroy_image_view(dev, t.view, nullptr);
        if (t.image) vk.destroy_image(dev, t.image, nullptr);
        if (t.mem)   vk.free_memory(dev, t.mem, nullptr);
        t = TextureEntry{};
    };
    kill_tex(dummy_2d_);
    kill_tex(dummy_cube_);
    kill_tex(dummy_volume_);
    shared_tex_pool_.clear();
}

bool ResourceManager::parse_dds_volume_header(const uint8_t* data, size_t size,
                                              DdsVolumeHeaderInfo& out) {
    /* DDS magic(4) + DDS_HEADER(124) = 128 bytes minimum */
    if (!data || size < 128) return false;
    if (read_le32(data) != make_fourcc('D', 'D', 'S', ' ')) return false;
    const uint32_t hdr_size = read_le32(data + 4);
    if (hdr_size != 124) return false;

    out.height = read_le32(data + 12);
    out.width  = read_le32(data + 16);
    out.depth  = read_le32(data + 24);
    out.mips   = read_le32(data + 28);
    if (out.mips == 0) out.mips = 1;

    const uint32_t pf_flags = read_le32(data + 80);
    out.fourcc = (pf_flags & 0x4u) ? read_le32(data + 84) : 0u;
    const uint32_t caps2 = read_le32(data + 112);
    out.is_volume = (caps2 & 0x00200000u) != 0 && out.depth > 1;
    /* Preserve audit finding from dxt_decode.h: DXT2/DXT4 carry premultiplied alpha */
    out.is_dxt2_or_4_premult = (out.fourcc == make_fourcc('D', 'X', 'T', '2')) ||
                               (out.fourcc == make_fourcc('D', 'X', 'T', '4'));
    out.data_offset = 128;
    return true;
}

VkSampler ResourceManager::create_shadow_sampler(const VkFuncs& vk, VkDevice dev,
                                                 int32_t sh_lin_forced_zero) {
    (void)sh_lin_forced_zero; /* Policy: sh_lin=0 (manual 5-tap binary PCF on raw R32F) */
    VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    ci.magFilter        = VK_FILTER_NEAREST;
    ci.minFilter        = VK_FILTER_NEAREST;
    ci.mipmapMode       = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    ci.addressModeU     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    ci.addressModeV     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    ci.addressModeW     = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    ci.borderColor      = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE; /* 0xFFFFFFFF parity */
    ci.compareEnable    = VK_FALSE;
    ci.maxLod           = 0.0f;
    VkSampler s = VK_NULL_HANDLE;
    vk.create_sampler(dev, &ci, nullptr, &s);
    return s;
}

bool ResourceManager::create_solid_image(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                                         VkCommandPool cmd_pool, VkQueue queue,
                                         uint32_t w, uint32_t h, uint32_t depth, uint32_t layers,
                                         bool is_cube, bool is_volume, uint32_t rgba8, TextureEntry& out) {
    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType     = is_volume ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
    ici.format        = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent        = {w, h, depth};
    ici.mipLevels     = 1;
    ici.arrayLayers   = layers;
    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (is_cube) ici.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

    if (vk.create_image(dev, &ici, nullptr, &out.image) != VK_SUCCESS) return false;
    VkMemoryRequirements mr{};
    vk.get_image_mem_reqs(dev, out.image, &mr);
    uint32_t mt = find_mem_type(vk, phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) return false;

    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &out.mem) != VK_SUCCESS) return false;
    if (vk.bind_image_mem(dev, out.image, out.mem, 0) != VK_SUCCESS) return false;

    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image    = out.image;
    vci.viewType = is_cube ? VK_IMAGE_VIEW_TYPE_CUBE : (is_volume ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D);
    vci.format   = ici.format;
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = layers;
    if (vk.create_image_view(dev, &vci, nullptr, &out.view) != VK_SUCCESS) return false;

    out.format = ici.format;
    out.width  = w;
    out.height = h;
    out.depth  = depth;
    out.layers = layers;
    out.is_cube   = is_cube;
    out.is_volume = is_volume;
    return StagingUploader::upload_solid_texture(vk, phys, dev, cmd_pool, queue, out, rgba8);
}

bool ResourceManager::create_default_dummies(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                                             VkCommandPool cmd_pool, VkQueue queue) {
    /* 1x1 0xFF808080 2D dummy, 1x1x6 cube dummy, and 1x1x1 volume fallback */
    const bool ok_2d   = create_solid_image(vk, phys, dev, cmd_pool, queue, 1, 1, 1, 1, false, false, 0xFF808080u, dummy_2d_);
    const bool ok_cube = create_solid_image(vk, phys, dev, cmd_pool, queue, 1, 1, 1, 6, true, false, 0xFF808080u, dummy_cube_);
    const bool ok_vol  = create_solid_image(vk, phys, dev, cmd_pool, queue, 1, 1, 1, 1, false, true, 0xFF808080u, dummy_volume_);
    return ok_2d && ok_cube && ok_vol;
}

void ResourceManager::drop_stale_lock(TextureEntry& tex) {
    if (tex.vp6_locked) {
        tex.vp6_locked = false;
    }
}

void ResourceManager::register_shared_texture(const std::string& name, uint32_t handle_id) {
    shared_tex_pool_[name] = handle_id;
}

uint32_t ResourceManager::lookup_shared_texture(const std::string& name) const {
    auto it = shared_tex_pool_.find(name);
    return (it == shared_tex_pool_.end()) ? 0u : it->second;
}

void ResourceManager::set_shader_pack_dir(const std::string& dir, bool bindless, bool fp16) {
    pack_base_ = dir;
    pack_name_ = bindless ? (fp16 ? "spv_fp16_bindless" : "spv_fp32_bindless")
                          : "spv_fp32_fallback";
    shader_pack_subdir_ = dir + "/" + pack_name_;
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "SHADER_PACK fs=%s", shader_pack_subdir_.c_str());
}

void ResourceManager::set_asset_manager(AAssetManager* mgr, const std::string& asset_subdir,
                                        bool bindless, bool fp16) {
    asset_mgr_ = mgr;
    pack_base_ = asset_subdir;
    pack_name_ = bindless ? (fp16 ? "spv_fp16_bindless" : "spv_fp32_bindless")
                          : "spv_fp32_fallback";
    shader_pack_subdir_ = asset_subdir + "/" + pack_name_;
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "SHADER_PACK assets=%s mgr=%p",
                        shader_pack_subdir_.c_str(), static_cast<void*>(mgr));
}

bool ResourceManager::read_pack_file(const std::string& rel_path, std::vector<uint8_t>& out) const {
    out.clear();
    if (asset_mgr_) {
        const std::string full = pack_base_.empty() ? rel_path : (pack_base_ + "/" + rel_path);
        AAsset* a = AAssetManager_open(asset_mgr_, full.c_str(), AASSET_MODE_BUFFER);
        if (a) {
            const off_t sz = AAsset_getLength(a);
            if (sz > 0) {
                out.resize(static_cast<size_t>(sz));
                const int nr = AAsset_read(a, out.data(), static_cast<size_t>(sz));
                AAsset_close(a);
                if (nr == sz) return true;
                out.clear();
            } else {
                AAsset_close(a);
            }
        }
    }
    const std::string full = pack_base_.empty() ? rel_path : (pack_base_ + "/" + rel_path);
    FILE* f = std::fopen(full.c_str(), "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    const long sz = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (sz <= 0) { std::fclose(f); return false; }
    out.resize(static_cast<size_t>(sz));
    const size_t nr = std::fread(out.data(), 1, static_cast<size_t>(sz), f);
    std::fclose(f);
    return nr == static_cast<size_t>(sz);
}

bool ResourceManager::load_shader_index() {
    std::vector<uint8_t> data;
    if (!read_pack_file("ps_vk_shaders.bin", data) || data.size() < 16) return false;
    uint32_t magic = 0, ver = 0, count = 0;
    std::memcpy(&magic, data.data(), 4);
    std::memcpy(&ver, data.data() + 4, 4);
    std::memcpy(&count, data.data() + 8, 4);
    if (magic != 0x4B565350u || ver != 1u || 16u + size_t(count) * 32u > data.size()) return false;

    shader_index_.clear();
    sha1_to_id_.clear();
    shader_index_.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* p = data.data() + 16u + size_t(i) * 32u;
        ShaderIndexEntry e{};
        std::memcpy(&e.sha1_key, p, 8);
        std::memcpy(e.file_stem, p + 8, 16);
        e.file_stem[15] = '\0';
        e.stage = p[24];
        e.mrt_count = p[25];
        e.flags = p[26];
        e.sampler_mask = p[27];
        std::memcpy(&e.c_regs, p + 28, 2);
        std::memcpy(&e.sampler_types, p + 30, 2);
        shader_index_.push_back(e);
        sha1_to_id_[e.sha1_key] = static_cast<uint16_t>(i + 1u);
    }
    noat_found_any_ = false;
    noat_missing_ = false;
    noat_miss_streak_ = 0;
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "SHADER_INDEX loaded=%u pack=%s", count, pack_name_);
    return true;
}

uint16_t ResourceManager::lookup_shader_id_by_sha1(const uint8_t sha1_p8[8]) const {
    uint64_t k = 0;
    std::memcpy(&k, sha1_p8, 8);
    auto it = sha1_to_id_.find(k);
    return (it == sha1_to_id_.end()) ? 0u : it->second;
}

VkShaderModule ResourceManager::get_or_load_shader_by_id(const VkFuncs& vk, VkDevice dev,
                                                         uint16_t shader_id, bool want_no_alpha_test) {
    if (shader_id == 0 || shader_id > shader_index_.size()) return VK_NULL_HANDLE;
    return get_or_load_shader(vk, dev, shader_index_[shader_id - 1u].file_stem, want_no_alpha_test);
}

VkShaderModule ResourceManager::get_or_load_shader(const VkFuncs& vk, VkDevice dev,
                                                   const std::string& file_stem,
                                                   bool want_no_alpha_test) {
    if (want_no_alpha_test) {
        auto itn = shader_cache_noat_.find(file_stem);
        if (itn != shader_cache_noat_.end()) return itn->second;
        if (!noat_missing_) {
            std::vector<uint8_t> bytes;
            const std::string rel = std::string(pack_name_) + "_noat/" + file_stem + ".spv";
            if (read_pack_file(rel, bytes) && !bytes.empty() && (bytes.size() % 4) == 0) {
                VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
                ci.codeSize = bytes.size();
                ci.pCode    = reinterpret_cast<const uint32_t*>(bytes.data());
                VkShaderModule mod = VK_NULL_HANDLE;
                if (vk.create_shader_module(dev, &ci, nullptr, &mod) == VK_SUCCESS) {
                    noat_found_any_ = true;
                    noat_miss_streak_ = 0;
                    shader_cache_noat_[file_stem] = mod;
                    return mod;
                }
            } else if (!noat_found_any_ && ++noat_miss_streak_ >= 16u) {
                noat_missing_ = true;
            }
        }
        /* Fallback to standard module if noat variant is absent */
        VkShaderModule fb = get_or_load_shader(vk, dev, file_stem, false);
        shader_cache_noat_[file_stem] = fb;
        return fb;
    }

    auto it = shader_cache_.find(file_stem);
    if (it != shader_cache_.end()) return it->second;

    std::vector<uint8_t> bytes;
    const std::string rel = std::string(pack_name_) + "/" + file_stem + ".spv";
    if (!read_pack_file(rel, bytes) || bytes.empty() || (bytes.size() % 4) != 0) return VK_NULL_HANDLE;

    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = bytes.size();
    ci.pCode    = reinterpret_cast<const uint32_t*>(bytes.data());
    VkShaderModule mod = VK_NULL_HANDLE;
    if (vk.create_shader_module(dev, &ci, nullptr, &mod) != VK_SUCCESS) return VK_NULL_HANDLE;
    shader_cache_[file_stem] = mod;
    return mod;
}

} // namespace ps_vk
