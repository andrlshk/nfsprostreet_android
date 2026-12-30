#include "ps_vk_pipeline.h"
#include "ps_vk_resources.h"

#include <android/log.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

namespace ps_vk {

static constexpr uint32_t kManifestMagic = 0x504B5650u; /* 'PVKP' */
static constexpr uint32_t kManifestVersion = 2u;

static uint8_t fmt_to_tag(VkFormat f) {
    switch (f) {
    case VK_FORMAT_UNDEFINED:             return 0;
    case VK_FORMAT_B8G8R8A8_UNORM:        return 1;
    case VK_FORMAT_R8G8B8A8_UNORM:        return 2;
    case VK_FORMAT_R5G6B5_UNORM_PACK16:   return 3;
    case VK_FORMAT_A1R5G5B5_UNORM_PACK16: return 4;
    case VK_FORMAT_A4R4G4B4_UNORM_PACK16: return 5;
    case VK_FORMAT_R8_UNORM:              return 6;
    case VK_FORMAT_R8G8_UNORM:            return 7;
    case VK_FORMAT_R32_SFLOAT:            return 8;
    case VK_FORMAT_D24_UNORM_S8_UINT:     return 9;
    case VK_FORMAT_D32_SFLOAT_S8_UINT:    return 10;
    case VK_FORMAT_D16_UNORM:             return 11;
    case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:  return 12;
    case VK_FORMAT_BC2_UNORM_BLOCK:       return 13;
    case VK_FORMAT_BC3_UNORM_BLOCK:       return 14;
    default:                              return 0;
    }
}

static VkFormat tag_to_fmt(uint8_t t) {
    switch (t) {
    case 1:  return VK_FORMAT_B8G8R8A8_UNORM;
    case 2:  return VK_FORMAT_R8G8B8A8_UNORM;
    case 3:  return VK_FORMAT_R5G6B5_UNORM_PACK16;
    case 4:  return VK_FORMAT_A1R5G5B5_UNORM_PACK16;
    case 5:  return VK_FORMAT_A4R4G4B4_UNORM_PACK16;
    case 6:  return VK_FORMAT_R8_UNORM;
    case 7:  return VK_FORMAT_R8G8_UNORM;
    case 8:  return VK_FORMAT_R32_SFLOAT;
    case 9:  return VK_FORMAT_D24_UNORM_S8_UINT;
    case 10: return VK_FORMAT_D32_SFLOAT_S8_UINT;
    case 11: return VK_FORMAT_D16_UNORM;
    case 12: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case 13: return VK_FORMAT_BC2_UNORM_BLOCK;
    case 14: return VK_FORMAT_BC3_UNORM_BLOCK;
    default: return VK_FORMAT_UNDEFINED;
    }
}

uint64_t PipelineCache::make_rp_compat_id(VkFormat c0_fmt, VkFormat d_fmt, VkFormat c1_fmt) {
    return uint64_t(fmt_to_tag(c0_fmt)) |
           (uint64_t(fmt_to_tag(c1_fmt)) << 8) |
           (uint64_t(fmt_to_tag(d_fmt)) << 16);
}

void PipelineCache::decode_rp_compat_id(uint64_t compat_id,
                                        VkFormat& out_c0, VkFormat& out_c1, VkFormat& out_d) {
    out_c0 = tag_to_fmt(uint8_t(compat_id & 0xFFu));
    out_c1 = tag_to_fmt(uint8_t((compat_id >> 8) & 0xFFu));
    out_d  = tag_to_fmt(uint8_t((compat_id >> 16) & 0xFFu));
}

struct ManifestHeader {
    uint32_t magic;
    uint32_t version;
    uint32_t key_size;
    uint32_t n_vls;
    uint32_t n_keys;
};

static uint64_t now_ms() {
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

bool PipelineKey::operator==(const PipelineKey& o) const {
    return std::memcmp(this, &o, sizeof(*this)) == 0;
}

size_t PipelineKeyHash::operator()(const PipelineKey& k) const {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&k);
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < sizeof(k); ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return static_cast<size_t>(h);
}

bool PipelineCache::init(const VkFuncs& vk, VkDevice dev, const char* disk_cache_path) {
    std::vector<uint8_t> init_data;
    if (disk_cache_path && *disk_cache_path) {
        FILE* f = std::fopen(disk_cache_path, "rb");
        if (f) {
            std::fseek(f, 0, SEEK_END);
            const long sz = std::ftell(f);
            std::fseek(f, 0, SEEK_SET);
            if (sz > 0) {
                init_data.resize(static_cast<size_t>(sz));
                const size_t nr = std::fread(init_data.data(), 1, init_data.size(), f);
                if (nr != init_data.size()) init_data.clear();
            }
            std::fclose(f);
        }
    }
    VkPipelineCacheCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    ci.initialDataSize = init_data.size();
    ci.pInitialData = init_data.empty() ? nullptr : init_data.data();
    if (vk.create_pipeline_cache(dev, &ci, nullptr, &vk_cache_) != VK_SUCCESS) return false;
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "PIPE_CACHE loaded=%zu B", init_data.size());
    return true;
}

void PipelineCache::save_disk_cache(const VkFuncs& vk, VkDevice dev, const char* path) const {
    if (!vk_cache_ || !path || !*path || !vk.get_pipeline_cache_data) return;
    size_t sz = 0;
    if (vk.get_pipeline_cache_data(dev, vk_cache_, &sz, nullptr) != VK_SUCCESS || sz == 0) return;
    std::vector<uint8_t> buf(sz);
    if (vk.get_pipeline_cache_data(dev, vk_cache_, &sz, buf.data()) != VK_SUCCESS) return;
    const std::string tmp = std::string(path) + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return;
    const bool ok = (std::fwrite(buf.data(), 1, sz, f) == sz);
    std::fclose(f);
    if (ok) std::rename(tmp.c_str(), path);
    else    std::remove(tmp.c_str());
}

uint64_t PipelineCache::hash_vertex_layout(const VertexLayoutInfo& vl) {
    uint64_t h = 14695981039346656037ull;
    auto mix = [&](const void* p, size_t n) {
        const auto* b = reinterpret_cast<const uint8_t*>(p);
        for (size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 1099511628211ull; }
    };
    mix(vl.stride, sizeof(vl.stride));
    const uint32_t nb = uint32_t(vl.bindings.size());
    const uint32_t na = uint32_t(vl.attrs.size());
    mix(&nb, sizeof(nb));
    if (nb) mix(vl.bindings.data(), nb * sizeof(VkVertexInputBindingDescription));
    mix(&na, sizeof(na));
    if (na) mix(vl.attrs.data(), na * sizeof(VkVertexInputAttributeDescription));
    return h;
}

void PipelineCache::save_manifest(const char* path) const {
    if (!path || !*path || cache_.empty()) return;
    const std::string tmp = std::string(path) + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return;
    ManifestHeader hdr{kManifestMagic, kManifestVersion, uint32_t(sizeof(PipelineKey)),
                       uint32_t(vtx_layouts_.size()), uint32_t(cache_.size())};
    bool ok = (std::fwrite(&hdr, sizeof(hdr), 1, f) == 1);
    for (const auto& vl : vtx_layouts_) {
        if (!ok) break;
        const uint64_t h = hash_vertex_layout(vl);
        const uint32_t nb = uint32_t(vl.bindings.size());
        const uint32_t na = uint32_t(vl.attrs.size());
        ok = ok && (std::fwrite(&h, sizeof(h), 1, f) == 1);
        ok = ok && (std::fwrite(&vl.id, sizeof(vl.id), 1, f) == 1);
        ok = ok && (std::fwrite(vl.stride, sizeof(vl.stride), 1, f) == 1);
        ok = ok && (std::fwrite(&nb, sizeof(nb), 1, f) == 1);
        ok = ok && (std::fwrite(&na, sizeof(na), 1, f) == 1);
        if (nb) ok = ok && (std::fwrite(vl.bindings.data(), sizeof(VkVertexInputBindingDescription), nb, f) == nb);
        if (na) ok = ok && (std::fwrite(vl.attrs.data(), sizeof(VkVertexInputAttributeDescription), na, f) == na);
    }
    for (const auto& kv : cache_) {
        if (!ok) break;
        ok = (std::fwrite(&kv.first, sizeof(PipelineKey), 1, f) == 1);
    }
    std::fclose(f);
    if (ok) std::rename(tmp.c_str(), path);
    else    std::remove(tmp.c_str());
}

void PipelineCache::maybe_save_cache(const VkFuncs& vk,
                                     VkDevice dev,
                                     const char* disk_cache_path,
                                     const char* manifest_path) {
    if (!dirty_) return;
    const uint32_t cur = uint32_t(cache_.size());
    const uint64_t t = now_ms();
    if (cur < last_saved_cnt_ + 8u && (t - last_save_ms_) < 5000ull) return;
    save_disk_cache(vk, dev, disk_cache_path);
    save_manifest(manifest_path);
    last_saved_cnt_ = cur;
    last_save_ms_ = t;
    dirty_ = false;
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "PIPE_CACHE saved pipes=%u vls=%zu", cur, vtx_layouts_.size());
}

void PipelineCache::prewarm_from_manifest(const VkFuncs& vk,
                                          VkDevice dev,
                                          VkPipelineLayout layout,
                                          ResourceManager& res,
                                          const char* manifest_path) {
    if (!manifest_path || !*manifest_path || !vk_cache_) return;
    FILE* f = std::fopen(manifest_path, "rb");
    if (!f) return;
    ManifestHeader hdr{};
    if (std::fread(&hdr, sizeof(hdr), 1, f) != 1 ||
        hdr.magic != kManifestMagic || hdr.version != kManifestVersion ||
        hdr.key_size != sizeof(PipelineKey) || hdr.n_vls > 4096u || hdr.n_keys > 4096u) {
        std::fclose(f);
        return;
    }
    std::vector<VertexLayoutInfo> loaded_vls;
    std::unordered_map<uint64_t, uint16_t> loaded_map;
    loaded_vls.reserve(hdr.n_vls);
    bool ok = true;
    for (uint32_t i = 0; i < hdr.n_vls && ok; ++i) {
        uint64_t h = 0;
        uint32_t id = 0, nb = 0, na = 0;
        VertexLayoutInfo vl{};
        ok = ok && (std::fread(&h, sizeof(h), 1, f) == 1);
        ok = ok && (std::fread(&id, sizeof(id), 1, f) == 1);
        ok = ok && (std::fread(vl.stride, sizeof(vl.stride), 1, f) == 1);
        ok = ok && (std::fread(&nb, sizeof(nb), 1, f) == 1);
        ok = ok && (std::fread(&na, sizeof(na), 1, f) == 1);
        if (!ok || nb > 8u || na > 32u || id != i + 1u) { ok = false; break; }
        vl.id = id;
        vl.bindings.resize(nb);
        vl.attrs.resize(na);
        if (nb) ok = ok && (std::fread(vl.bindings.data(), sizeof(VkVertexInputBindingDescription), nb, f) == nb);
        if (na) ok = ok && (std::fread(vl.attrs.data(), sizeof(VkVertexInputAttributeDescription), na, f) == na);
        loaded_map.emplace(h, uint16_t(id));
        loaded_vls.push_back(std::move(vl));
    }
    std::vector<PipelineKey> keys(hdr.n_keys);
    if (ok && hdr.n_keys) {
        ok = (std::fread(keys.data(), sizeof(PipelineKey), hdr.n_keys, f) == hdr.n_keys);
    }
    std::fclose(f);
    if (!ok) return;

    vtx_layouts_ = std::move(loaded_vls);
    vl_hash_to_id_ = std::move(loaded_map);

    std::unordered_map<uint64_t, VkRenderPass> temp_rps;
    auto get_compat_rp = [&](uint64_t compat_id, uint8_t sample_count) -> VkRenderPass {
        const uint8_t sc_num = (sample_count > 1u) ? sample_count : 1u;
        const uint64_t cache_key = compat_id ^ (uint64_t(sc_num) << 40);
        auto it = temp_rps.find(cache_key);
        if (it != temp_rps.end()) return it->second;
        VkFormat c0_fmt = VK_FORMAT_UNDEFINED, c1_fmt = VK_FORMAT_UNDEFINED, d_fmt = VK_FORMAT_UNDEFINED;
        decode_rp_compat_id(compat_id, c0_fmt, c1_fmt, d_fmt);
        const bool has_c0 = (c0_fmt != VK_FORMAT_UNDEFINED);
        const bool has_c1 = (c1_fmt != VK_FORMAT_UNDEFINED);
        const bool has_d  = (d_fmt  != VK_FORMAT_UNDEFINED);
        if (!has_c0 && !has_c1 && !has_d) return VK_NULL_HANDLE;
        const VkSampleCountFlagBits sc = static_cast<VkSampleCountFlagBits>(sc_num);
        VkAttachmentDescription atts[3]{};
        VkAttachmentReference c_refs[2]{};
        VkAttachmentReference d_ref{};
        uint32_t na = 0, nc = 0;
        if (has_c0) {
            auto& a = atts[na];
            a.format = c0_fmt; a.samples = sc;
            a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            c_refs[nc++] = {na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
            ++na;
        }
        if (has_c1) {
            auto& a = atts[na];
            a.format = c1_fmt; a.samples = sc;
            a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            c_refs[nc++] = {na, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
            ++na;
        }
        if (has_d) {
            auto& a = atts[na];
            a.format = d_fmt; a.samples = sc;
            a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; a.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            d_ref = {na, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
            ++na;
        }
        VkSubpassDescription sp{};
        sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sp.colorAttachmentCount = nc;
        sp.pColorAttachments = nc ? c_refs : nullptr;
        sp.pDepthStencilAttachment = has_d ? &d_ref : nullptr;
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
        rpci.attachmentCount = na; rpci.pAttachments = atts;
        rpci.subpassCount = 1; rpci.pSubpasses = &sp;
        rpci.dependencyCount = 1; rpci.pDependencies = &dep;
        VkRenderPass rp = VK_NULL_HANDLE;
        vk.create_render_pass(dev, &rpci, nullptr, &rp);
        temp_rps.emplace(cache_key, rp);
        return rp;
    };

    const uint64_t t0 = now_ms();
    uint32_t built = 0;
    for (const auto& k : keys) {
        VkRenderPass rp = get_compat_rp(k.render_pass_id, k.sample_count);
        if (!rp) continue;
        VkShaderModule vs_mod = res.get_or_load_shader_by_id(vk, dev, k.vs_id, false);
        if (!vs_mod) continue;
        VkShaderModule ps_mod = VK_NULL_HANDLE;
        if (k.ps_id != 0) {
            ps_mod = res.get_or_load_shader_by_id(vk, dev, k.ps_id, k.alpha_test_en == 0);
            if (!ps_mod) continue;
        }
        if (get_or_create(vk, dev, layout, rp, vs_mod, ps_mod, k)) ++built;
    }
    for (auto& kv : temp_rps) {
        if (kv.second) vk.destroy_render_pass(dev, kv.second, nullptr);
    }
    dirty_ = false;
    last_saved_cnt_ = uint32_t(cache_.size());
    last_save_ms_ = now_ms();
    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "PIPE_PREWARM built=%u/%u vls=%zu dt=%llums",
                        built, hdr.n_keys, vtx_layouts_.size(), (unsigned long long)(last_save_ms_ - t0));
}

void PipelineCache::destroy(const VkFuncs& vk, VkDevice dev, const char* disk_cache_path,
                            const char* manifest_path) {
    save_disk_cache(vk, dev, disk_cache_path);
    if (manifest_path && *manifest_path) save_manifest(manifest_path);
    for (auto& kv : cache_) {
        if (kv.second) vk.destroy_pipeline(dev, kv.second, nullptr);
    }
    cache_.clear();
    if (vk_cache_) {
        vk.destroy_pipeline_cache(dev, vk_cache_, nullptr);
        vk_cache_ = VK_NULL_HANDLE;
    }
    vtx_layouts_.clear();
    vl_hash_to_id_.clear();
}

uint32_t PipelineCache::map_vs_in_location(uint8_t usage, uint8_t usage_index) {
    /* Exact match with dxso_to_glsl.py VS_IN_LOC */
    switch (usage) {
    case 0:  return 0; /* POSITION0 */
    case 1:  return 1; /* BLENDWEIGHT0 */
    case 2:  return 2; /* BLENDINDICES0 */
    case 3:  return 3; /* NORMAL0 */
    case 6:  return 4; /* TANGENT0 */
    case 10: return (usage_index == 0) ? 5u : 6u; /* COLOR0/1 */
    case 5:  return (usage_index <= 8) ? (7u + usage_index) : 7u; /* TEXCOORD0..8 */
    default: return 0;
    }
}

VkFormat PipelineCache::map_decl_type(uint8_t decl_type, const DeviceCaps& caps) {
    /* D3DDECLTYPE_* mapping with safe Qualcomm 512.502.0 fallbacks */
    switch (decl_type) {
    case 0:  return VK_FORMAT_R32_SFLOAT;                 /* FLOAT1 */
    case 1:  return VK_FORMAT_R32G32_SFLOAT;              /* FLOAT2 */
    case 2:  return VK_FORMAT_R32G32B32_SFLOAT;           /* FLOAT3 */
    case 3:  return VK_FORMAT_R32G32B32A32_SFLOAT;        /* FLOAT4 */
    case 4:  return VK_FORMAT_B8G8R8A8_UNORM;             /* D3DCOLOR */
    case 5:  return caps.vfmts.ubyte4_uscaled             /* UBYTE4 */
                    ? VK_FORMAT_R8G8B8A8_USCALED : VK_FORMAT_R8G8B8A8_UNORM;
    case 6:  return caps.vfmts.short2_sscaled             /* SHORT2 */
                    ? VK_FORMAT_R16G16_SSCALED : VK_FORMAT_R16G16_SNORM;
    case 7:  return caps.vfmts.short4_sscaled             /* SHORT4 */
                    ? VK_FORMAT_R16G16B16A16_SSCALED : VK_FORMAT_R16G16B16A16_SNORM;
    case 8:  return VK_FORMAT_R8G8B8A8_UNORM;             /* UBYTE4N */
    case 9:  return VK_FORMAT_R16G16_SNORM;               /* SHORT2N */
    case 10: return VK_FORMAT_R16G16B16A16_SNORM;         /* SHORT4N */
    case 11: return VK_FORMAT_R16G16_UNORM;               /* USHORT2N */
    case 12: return VK_FORMAT_R16G16B16A16_UNORM;         /* USHORT4N */
    case 13: return caps.vfmts.udec3_uscaled              /* UDEC3 */
                    ? VK_FORMAT_A2B10G10R10_USCALED_PACK32 : VK_FORMAT_A2B10G10R10_UNORM_PACK32;
    case 14: return VK_FORMAT_A2B10G10R10_SNORM_PACK32;   /* DEC3N */
    case 15: return VK_FORMAT_R16G16_SFLOAT;              /* FLOAT16_2 */
    case 16: return VK_FORMAT_R16G16B16A16_SFLOAT;        /* FLOAT16_4 */
    default: return VK_FORMAT_R32G32B32A32_SFLOAT;
    }
}

uint16_t PipelineCache::register_vertex_decl(const D3D9VertexElement* elems, uint32_t count,
                                             const uint32_t stream_strides[4], const DeviceCaps& caps) {
    VertexLayoutInfo info{};
    info.id = static_cast<uint32_t>(vtx_layouts_.size() + 1);
    uint32_t used_streams = 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (elems[i].stream >= 4 || elems[i].type == 17 /* UNUSED */) continue;
        used_streams |= (1u << elems[i].stream);
        VkVertexInputAttributeDescription attr{};
        attr.location = map_vs_in_location(elems[i].usage, elems[i].usage_index);
        attr.binding  = elems[i].stream;
        attr.format   = map_decl_type(elems[i].type, caps);
        attr.offset   = elems[i].offset;
        info.attrs.push_back(attr);
    }
    for (uint32_t s = 0; s < 4; ++s) {
        info.stride[s] = stream_strides ? stream_strides[s] : 0u;
        if (used_streams & (1u << s)) {
            info.bindings.push_back({s, info.stride[s], VK_VERTEX_INPUT_RATE_VERTEX});
        }
    }
    const uint64_t h = hash_vertex_layout(info);
    auto it = vl_hash_to_id_.find(h);
    if (it != vl_hash_to_id_.end()) return it->second;
    info.id = static_cast<uint32_t>(vtx_layouts_.size() + 1);
    const uint16_t id = static_cast<uint16_t>(info.id);
    vl_hash_to_id_.emplace(h, id);
    vtx_layouts_.push_back(std::move(info));
    return id;
}

VkBlendFactor PipelineCache::map_blend(uint32_t d3d) {
    switch (d3d) {
    case 1:  return VK_BLEND_FACTOR_ZERO;
    case 2:  return VK_BLEND_FACTOR_ONE;
    case 3:  return VK_BLEND_FACTOR_SRC_COLOR;
    case 4:  return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case 5:  return VK_BLEND_FACTOR_SRC_ALPHA;
    case 6:  return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case 7:  return VK_BLEND_FACTOR_DST_ALPHA;
    case 8:  return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case 9:  return VK_BLEND_FACTOR_DST_COLOR;
    case 10: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case 11: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    case 14: return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case 15: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    default: return VK_BLEND_FACTOR_ONE;
    }
}

VkBlendOp PipelineCache::map_blend_op(uint32_t d3d) {
    switch (d3d) {
    case 2:  return VK_BLEND_OP_SUBTRACT;
    case 3:  return VK_BLEND_OP_REVERSE_SUBTRACT;
    case 4:  return VK_BLEND_OP_MIN;
    case 5:  return VK_BLEND_OP_MAX;
    default: return VK_BLEND_OP_ADD;
    }
}

VkCompareOp PipelineCache::map_cmp(uint32_t d3d) {
    switch (d3d) {
    case 1:  return VK_COMPARE_OP_NEVER;
    case 2:  return VK_COMPARE_OP_LESS;
    case 3:  return VK_COMPARE_OP_EQUAL;
    case 4:  return VK_COMPARE_OP_LESS_OR_EQUAL;
    case 5:  return VK_COMPARE_OP_GREATER;
    case 6:  return VK_COMPARE_OP_NOT_EQUAL;
    case 7:  return VK_COMPARE_OP_GREATER_OR_EQUAL;
    default: return VK_COMPARE_OP_ALWAYS;
    }
}

VkStencilOp PipelineCache::map_stencil_op(uint32_t d3d) {
    switch (d3d) {
    case 2:  return VK_STENCIL_OP_ZERO;
    case 3:  return VK_STENCIL_OP_REPLACE;
    case 4:  return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
    case 5:  return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
    case 6:  return VK_STENCIL_OP_INVERT;
    case 7:  return VK_STENCIL_OP_INCREMENT_AND_WRAP;
    case 8:  return VK_STENCIL_OP_DECREMENT_AND_WRAP;
    default: return VK_STENCIL_OP_KEEP;
    }
}

VkCullModeFlags PipelineCache::map_cull(uint32_t d3d) {
    switch (d3d) {
    case 2:  return VK_CULL_MODE_FRONT_BIT; /* CW */
    case 3:  return VK_CULL_MODE_BACK_BIT;  /* CCW */
    default: return VK_CULL_MODE_NONE;
    }
}

VkPrimitiveTopology PipelineCache::map_topology(uint32_t d3d) {
    switch (d3d) {
    case 1:  return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    case 2:  return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case 3:  return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
    case 5:  return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    case 6:  return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
    default: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    }
}

VkPipeline PipelineCache::get_or_create(const VkFuncs& vk,
                                        VkDevice dev,
                                        VkPipelineLayout layout,
                                        VkRenderPass rp,
                                        VkShaderModule vs_mod,
                                        VkShaderModule ps_mod,
                                        const PipelineKey& raw_key) {
    PipelineKey key = raw_key;
    const bool has_ps = (key.ps_id != 0 && ps_mod != VK_NULL_HANDLE);
    if (!has_ps) {
        key.ps_id = 0;
        key.alpha_test_en = 0;
    }
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        ++hits_;
        return it->second;
    }
    ++misses_;
    if (!rp || !vs_mod || (raw_key.ps_id != 0 && !ps_mod)) return VK_NULL_HANDLE;

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vs_mod;
    stages[0].pName = "main";
    if (has_ps) {
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = ps_mod;
        stages[1].pName = "main";
    }

    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    std::vector<VkVertexInputBindingDescription> dyn_bindings;
    if (key.vtx_layout_id > 0 && key.vtx_layout_id <= vtx_layouts_.size()) {
        const auto& vl = vtx_layouts_[key.vtx_layout_id - 1];
        dyn_bindings = vl.bindings;
        for (auto& b : dyn_bindings) {
            if (b.binding == 0 && key.stride0 > 0) b.stride = key.stride0;
        }
        vi.vertexBindingDescriptionCount = static_cast<uint32_t>(dyn_bindings.size());
        vi.pVertexBindingDescriptions = dyn_bindings.data();
        vi.vertexAttributeDescriptionCount = static_cast<uint32_t>(vl.attrs.size());
        vi.pVertexAttributeDescriptions = vl.attrs.data();
    }

    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = map_topology(key.prim_topology);

    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = 1;
    vp.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = (key.fill_mode == 2) ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
    rs.cullMode    = map_cull(key.cull_mode);
    rs.frontFace   = VK_FRONT_FACE_CLOCKWISE; /* Matches D3D9 negative viewport parity */
    rs.depthBiasEnable = dyn_db_ ? VK_TRUE : VK_FALSE;
    rs.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = static_cast<VkSampleCountFlagBits>(key.sample_count ? key.sample_count : 1u);

    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable  = key.z_enable ? VK_TRUE : VK_FALSE;
    ds.depthWriteEnable = key.z_write_enable ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp   = map_cmp(key.z_func);
    ds.stencilTestEnable = key.stencil_enable ? VK_TRUE : VK_FALSE;
    VkStencilOpState sop{};
    sop.failOp      = map_stencil_op(key.stencil_fail);
    sop.depthFailOp = map_stencil_op(key.stencil_zfail);
    sop.passOp      = map_stencil_op(key.stencil_pass);
    sop.compareOp   = map_cmp(key.stencil_func);
    sop.compareMask = key.stencil_mask;
    sop.writeMask   = key.stencil_wmask;
    ds.front = sop;
    if (key.two_sided_stencil) {
        VkStencilOpState sop_b{};
        sop_b.failOp      = map_stencil_op(key.stencil_ccw_fail);
        sop_b.depthFailOp = map_stencil_op(key.stencil_ccw_zfail);
        sop_b.passOp      = map_stencil_op(key.stencil_ccw_pass);
        sop_b.compareOp   = map_cmp(key.stencil_ccw_func);
        sop_b.compareMask = key.stencil_mask;
        sop_b.writeMask   = key.stencil_wmask;
        ds.back = sop_b;
    } else {
        ds.back = sop;
    }

    VkPipelineColorBlendAttachmentState atts[2]{};
    const uint32_t att_cnt = (key.color_att_cnt > 2) ? 2u : key.color_att_cnt;
    uint32_t sb = key.src_blend, db = key.dst_blend;
    if (sb == 12u) { sb = 5u; db = 6u; }      /* D3DBLEND_BOTHSRCALPHA */
    else if (sb == 13u) { sb = 6u; db = 5u; } /* D3DBLEND_BOTHINVSRCALPHA */
    uint32_t sba = key.src_blend_alpha, dba = key.dst_blend_alpha;
    if (sba == 12u) { sba = 5u; dba = 6u; }
    else if (sba == 13u) { sba = 6u; dba = 5u; }
    for (uint32_t i = 0; i < att_cnt; ++i) {
        auto& a = atts[i];
        a.blendEnable         = key.blend_enable ? VK_TRUE : VK_FALSE;
        a.srcColorBlendFactor = map_blend(sb);
        a.dstColorBlendFactor = map_blend(db);
        a.colorBlendOp        = map_blend_op(key.blend_op);
        a.srcAlphaBlendFactor = key.sep_alpha ? map_blend(sba) : a.srcColorBlendFactor;
        a.dstAlphaBlendFactor = key.sep_alpha ? map_blend(dba) : a.dstColorBlendFactor;
        a.alphaBlendOp        = key.sep_alpha ? map_blend_op(key.blend_op_alpha) : a.colorBlendOp;
        a.colorWriteMask      = static_cast<VkColorComponentFlags>(
            (i == 0 ? key.color_write_mask : key.color_write_mask1) & 0xFu);
    }
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = att_cnt;
    cb.pAttachments    = (att_cnt > 0) ? atts : nullptr;

    const VkDynamicState dyn_states[5] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_STENCIL_REFERENCE,
        VK_DYNAMIC_STATE_BLEND_CONSTANTS,
        VK_DYNAMIC_STATE_DEPTH_BIAS,
    };
    VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dyn.dynamicStateCount = dyn_db_ ? 5u : 4u;
    dyn.pDynamicStates = dyn_states;

    VkGraphicsPipelineCreateInfo pci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pci.stageCount = has_ps ? 2u : 1u;
    pci.pStages = stages;
    pci.pVertexInputState = &vi;
    pci.pInputAssemblyState = &ia;
    pci.pViewportState = &vp;
    pci.pRasterizationState = &rs;
    pci.pMultisampleState = &ms;
    pci.pDepthStencilState = &ds;
    pci.pColorBlendState = &cb;
    pci.pDynamicState = &dyn;
    pci.layout = layout;
    pci.renderPass = rp;
    pci.subpass = key.subpass;

    VkPipeline pipe = VK_NULL_HANDLE;
    if (vk.create_graphics_pipelines(dev, vk_cache_, 1, &pci, nullptr, &pipe) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    cache_.emplace(key, pipe);
    dirty_ = true;
    return pipe;
}

} // namespace ps_vk
