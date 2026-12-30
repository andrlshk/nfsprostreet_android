#include "ps_vk_descriptors.h"
#include "ps_vk_cmd_queue.h"

#include <android/log.h>
#include <algorithm>
#include <cstring>

namespace ps_vk {

size_t SamplerKeyHash::operator()(const SamplerKey& k) const {
    uint64_t h = 14695981039346656037ull;
    auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ull; };
    mix((k.addr_u | (uint64_t(k.addr_v) << 8) | (uint64_t(k.addr_w) << 16) |
         (uint64_t(k.mag_filter) << 24) | (uint64_t(k.min_filter) << 32) |
         (uint64_t(k.mip_filter) << 40) | (uint64_t(k.max_aniso) << 48) |
         (uint64_t(k.min_lod) << 56)) ^ (uint64_t(k.is_shadow) << 63));
    mix(k.border_argb | (uint64_t(k.lod_bias_bits) << 32));
    return static_cast<size_t>(h);
}

static VkSamplerAddressMode map_addr(uint8_t a) {
    switch (a) {
    case 2:  return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case 3:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case 4:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    case 5:  return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;
    default: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }
}

static VkFilter map_filter(uint8_t f) {
    return (f == 2 || f == 3) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
}

static VkSamplerMipmapMode map_mip(uint8_t f) {
    return (f == 2 || f == 3) ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
}

bool DescriptorSystem::init(const VkFuncs& vk, VkDevice dev, const DeviceCaps& caps) {
    bindless_ = caps.use_bindless;
    aniso_enabled_ = caps.feat_sampler_anisotropy;
    max_aniso_cap_ = caps.max_sampler_anisotropy;

    if (bindless_) {
        VkDescriptorSetLayoutBinding b0[2]{};
        b0[0].binding = 0;
        b0[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        b0[0].descriptorCount = 1;
        b0[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        b0[1].binding = 1;
        b0[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        b0[1].descriptorCount = 1;
        b0[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo s0{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        s0.bindingCount = 2;
        s0.pBindings = b0;
        if (vk.create_desc_set_layout(dev, &s0, nullptr, &set0_layout_) != VK_SUCCESS) return false;

        VkDescriptorPoolSize s0_psize = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, kMaxFrames * 2u};
        VkDescriptorPoolCreateInfo s0_pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        s0_pci.maxSets = kMaxFrames;
        s0_pci.poolSizeCount = 1;
        s0_pci.pPoolSizes = &s0_psize;
        if (vk.create_desc_pool(dev, &s0_pci, nullptr, &set0_pool_) != VK_SUCCESS) return false;
        VkDescriptorSetLayout s0_layouts[kMaxFrames] = {set0_layout_, set0_layout_, set0_layout_};
        VkDescriptorSetAllocateInfo s0_ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        s0_ai.descriptorPool = set0_pool_;
        s0_ai.descriptorSetCount = kMaxFrames;
        s0_ai.pSetLayouts = s0_layouts;
        if (vk.alloc_desc_sets(dev, &s0_ai, set0_dyn_) != VK_SUCCESS) return false;

        VkDescriptorSetLayoutBinding b1[4]{};
        b1[0] = {0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, kMaxTex2d,    VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        b1[1] = {1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, kMaxTexCube,  VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        b1[2] = {2, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, kMaxTex3d,    VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        b1[3] = {3, VK_DESCRIPTOR_TYPE_SAMPLER,       kMaxSamplers, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};

        const VkDescriptorBindingFlags common_flags =
            VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
            VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
            (caps.feat_desc_idx_update_unused_pending ? VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT : 0u);
        const VkDescriptorBindingFlags bflags[4] = {
            common_flags, common_flags, common_flags, common_flags,
        };
        VkDescriptorSetLayoutBindingFlagsCreateInfo bfci{
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
        bfci.bindingCount = 4;
        bfci.pBindingFlags = bflags;

        VkDescriptorSetLayoutCreateInfo s1{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        s1.pNext = &bfci;
        s1.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
        s1.bindingCount = 4;
        s1.pBindings = b1;
        if (vk.create_desc_set_layout(dev, &s1, nullptr, &set1_layout_) != VK_SUCCESS) return false;

        VkDescriptorPoolSize psizes[2] = {
            {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, (kMaxTex2d + kMaxTexCube + kMaxTex3d) * kMaxFrames},
            {VK_DESCRIPTOR_TYPE_SAMPLER, kMaxSamplers * kMaxFrames},
        };
        VkDescriptorPoolCreateInfo pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pci.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
        pci.maxSets = kMaxFrames;
        pci.poolSizeCount = 2;
        pci.pPoolSizes = psizes;
        if (vk.create_desc_pool(dev, &pci, nullptr, &bindless_pool_) != VK_SUCCESS) return false;

        VkDescriptorSetLayout s1_layouts[kMaxFrames] = {set1_layout_, set1_layout_, set1_layout_};
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = bindless_pool_;
        ai.descriptorSetCount = kMaxFrames;
        ai.pSetLayouts = s1_layouts;
        if (vk.alloc_desc_sets(dev, &ai, bindless_set1_) != VK_SUCCESS) return false;

        VkDescriptorSetLayout layouts[2] = {set0_layout_, set1_layout_};
        VkPushConstantRange pcr{};
        pcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        pcr.offset = 0;
        pcr.size = sizeof(DrawPushConstants);
        VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        plci.setLayoutCount = 2;
        plci.pSetLayouts = layouts;
        plci.pushConstantRangeCount = 1;
        plci.pPushConstantRanges = &pcr;
        if (vk.create_pipeline_layout(dev, &plci, nullptr, &pipe_layout_) != VK_SUCCESS) return false;
    } else {
        VkDescriptorSetLayoutBinding b0[10]{};
        b0[0] = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
        b0[1] = {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        for (uint32_t i = 0; i < 8; ++i) {
            b0[2 + i] = {2 + i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        }
        VkDescriptorSetLayoutCreateInfo s0{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        s0.bindingCount = 10;
        s0.pBindings = b0;
        if (vk.create_desc_set_layout(dev, &s0, nullptr, &set0_layout_) != VK_SUCCESS) return false;

        VkDescriptorPoolSize psizes[2] = {
            {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, kPoolSetsPerFrame * 2u},
            {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kPoolSetsPerFrame * 8u},
        };
        for (uint32_t i = 0; i < kMaxFrames; ++i) {
            VkDescriptorPoolCreateInfo pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
            pci.maxSets = kPoolSetsPerFrame;
            pci.poolSizeCount = 2;
            pci.pPoolSizes = psizes;
            if (vk.create_desc_pool(dev, &pci, nullptr, &frame_pools_[i]) != VK_SUCCESS) return false;
        }

        VkPushConstantRange pcr{};
        pcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        pcr.offset = 0;
        pcr.size = 16; /* uvec4 alpha_cfg */
        VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        plci.setLayoutCount = 1;
        plci.pSetLayouts = &set0_layout_;
        plci.pushConstantRangeCount = 1;
        plci.pPushConstantRanges = &pcr;
        if (vk.create_pipeline_layout(dev, &plci, nullptr, &pipe_layout_) != VK_SUCCESS) return false;
    }

    __android_log_print(ANDROID_LOG_INFO, "ps_vk", "DESC init mode=%s", bindless_ ? "bindless+dyn_ubo" : "fallback_pool");
    return true;
}

void DescriptorSystem::destroy(const VkFuncs& vk, VkDevice dev) {
    for (auto& kv : sampler_cache_) {
        if (kv.second.sampler) vk.destroy_sampler(dev, kv.second.sampler, nullptr);
    }
    sampler_cache_.clear();
    if (pipe_layout_) { vk.destroy_pipeline_layout(dev, pipe_layout_, nullptr); pipe_layout_ = VK_NULL_HANDLE; }
    if (set0_pool_) { vk.destroy_desc_pool(dev, set0_pool_, nullptr); set0_pool_ = VK_NULL_HANDLE; }
    if (bindless_pool_) { vk.destroy_desc_pool(dev, bindless_pool_, nullptr); bindless_pool_ = VK_NULL_HANDLE; }
    for (uint32_t i = 0; i < kMaxFrames; ++i) {
        set0_dyn_[i] = VK_NULL_HANDLE;
        set0_buf_[i] = VK_NULL_HANDLE;
        if (frame_pools_[i]) { vk.destroy_desc_pool(dev, frame_pools_[i], nullptr); frame_pools_[i] = VK_NULL_HANDLE; }
    }
    if (set1_layout_) { vk.destroy_desc_set_layout(dev, set1_layout_, nullptr); set1_layout_ = VK_NULL_HANDLE; }
    if (set0_layout_) { vk.destroy_desc_set_layout(dev, set0_layout_, nullptr); set0_layout_ = VK_NULL_HANDLE; }
    for (uint32_t i = 0; i < kMaxFrames; ++i) {
        bindless_set1_[i] = VK_NULL_HANDLE;
        pending_writes_[i].clear();
    }
    retired_slots_.clear();
    free_tex2d_.clear();
    free_cube_.clear();
    free_3d_.clear();
    next_tex2d_ = 1; next_cube_ = 1; next_3d_ = 1; next_samp_ = 1;
    in_active_frame_ = false;
}

void DescriptorSystem::begin_frame(const VkFuncs& vk, VkDevice dev, uint32_t frame_slot) {
    set1_bound_ = false;
    pc_valid_ = false;
    ubo_bound_ = false;
    desc_binds_frame_ = 0;
    fb_cache_hits_frame_ = 0;
    fb_updates_frame_ = 0;
    last_fb_set_ = VK_NULL_HANDLE;
    cur_slot_ = frame_slot % kMaxFrames;
    in_active_frame_ = true;
    if (bindless_) {
        /* Safe: fence for cur_slot_ was already waited in Device::begin_frame(). */
        flush_bindless_slot(vk, dev, cur_slot_);
    } else {
        VkDescriptorPool pool = frame_pools_[cur_slot_];
        if (pool) vk.reset_desc_pool(dev, pool, 0);
        for (uint32_t i = 0; i < kFbCacheSize; ++i) fb_cache_[i].valid = false;
    }
}

void DescriptorSystem::flush_bindless_slot(const VkFuncs& vk, VkDevice dev, uint32_t slot_idx) {
    slot_idx %= kMaxFrames;
    VkDescriptorSet dst = bindless_set1_[slot_idx];
    auto& q = pending_writes_[slot_idx];
    if (!dst || q.empty()) return;

    static constexpr size_t kBatch = 64;
    VkDescriptorImageInfo iis[kBatch]{};
    VkWriteDescriptorSet ws[kBatch]{};
    size_t i = 0;
    while (i < q.size()) {
        const size_t n = std::min(kBatch, q.size() - i);
        for (size_t k = 0; k < n; ++k) {
            const auto& pw = q[i + k];
            iis[k] = VkDescriptorImageInfo{};
            ws[k] = VkWriteDescriptorSet{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            ws[k].dstSet = dst;
            ws[k].dstBinding = pw.binding;
            ws[k].dstArrayElement = pw.slot;
            ws[k].descriptorCount = 1;
            if (pw.binding == 3u) {
                iis[k].sampler = pw.sampler;
                ws[k].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
            } else {
                iis[k].imageView = pw.view;
                iis[k].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                ws[k].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
            }
            ws[k].pImageInfo = &iis[k];
        }
        vk.update_desc_sets(dev, static_cast<uint32_t>(n), ws, 0, nullptr);
        i += n;
    }
    q.clear();
}

void DescriptorSystem::flush_all_bindless(const VkFuncs& vk, VkDevice dev) {
    if (!bindless_) return;
    for (uint32_t i = 0; i < kMaxFrames; ++i) {
        flush_bindless_slot(vk, dev, i);
    }
}

void DescriptorSystem::enqueue_bindless_write(const VkFuncs& vk, VkDevice dev, const PendingWrite& pw) {
    if (!bindless_) return;
    for (uint32_t i = 0; i < kMaxFrames; ++i) {
        pending_writes_[i].push_back(pw);
    }
    /* Only flush immediately into cur_slot_ (fence already signaled); other slots
     * stay queued until their own begin_frame() after wait_for_fences. */
    if (in_active_frame_) {
        flush_bindless_slot(vk, dev, cur_slot_);
    } else {
        flush_all_bindless(vk, dev);
    }
}

void DescriptorSystem::set_bindless_image_slot(const VkFuncs& vk, VkDevice dev,
                                               uint32_t binding, uint32_t slot, VkImageView view) {
    if (!bindless_ || !view) return;
    enqueue_bindless_write(vk, dev, PendingWrite{binding, slot, view, VK_NULL_HANDLE});
}

void DescriptorSystem::set_bindless_sampler_slot(const VkFuncs& vk, VkDevice dev,
                                                 uint32_t slot, VkSampler sampler) {
    if (!bindless_ || !sampler) return;
    enqueue_bindless_write(vk, dev, PendingWrite{3u, slot, VK_NULL_HANDLE, sampler});
}

uint32_t DescriptorSystem::register_bindless_image(const VkFuncs& vk, VkDevice dev,
                                                   uint32_t binding, VkImageView view) {
    if (!bindless_ || !view) return 0;
    uint32_t slot = 0;
    if (binding == 0) {
        if (!free_tex2d_.empty()) { slot = free_tex2d_.back(); free_tex2d_.pop_back(); }
        else if (next_tex2d_ < kMaxTex2d) slot = next_tex2d_++;
        else return 0;
    } else if (binding == 1) {
        if (!free_cube_.empty()) { slot = free_cube_.back(); free_cube_.pop_back(); }
        else if (next_cube_ < kMaxTexCube) slot = next_cube_++;
        else return 0;
    } else if (binding == 2) {
        if (!free_3d_.empty()) { slot = free_3d_.back(); free_3d_.pop_back(); }
        else if (next_3d_ < kMaxTex3d) slot = next_3d_++;
        else return 0;
    } else {
        return 0;
    }
    set_bindless_image_slot(vk, dev, binding, slot, view);
    return slot;
}

void DescriptorSystem::release_bindless_image(uint32_t binding, uint32_t slot, uint64_t serial) {
    if (!bindless_ || slot == 0u) return;
    if (binding > 2u) return;
    retired_slots_.push_back(RetiredSlot{binding, slot, serial});
}

void DescriptorSystem::reclaim_slots(uint64_t completed_serial) {
    if (retired_slots_.empty()) return;
    size_t write = 0;
    for (size_t i = 0; i < retired_slots_.size(); ++i) {
        const auto& rs = retired_slots_[i];
        if (rs.serial <= completed_serial) {
            if (rs.binding == 0u && rs.slot > 0u && rs.slot < kMaxTex2d) free_tex2d_.push_back(rs.slot);
            else if (rs.binding == 1u && rs.slot > 0u && rs.slot < kMaxTexCube) free_cube_.push_back(rs.slot);
            else if (rs.binding == 2u && rs.slot > 0u && rs.slot < kMaxTex3d) free_3d_.push_back(rs.slot);
        } else {
            retired_slots_[write++] = rs;
        }
    }
    retired_slots_.resize(write);
}

uint32_t DescriptorSystem::get_or_create_sampler(const VkFuncs& vk, VkDevice dev,
                                                 const SamplerKey& raw_key, VkSampler* out_sampler) {
    SamplerKey key = raw_key;
    /* Hard invariant: sh_lin=0 -> SHADOW_SAMP ALWAYS POINT + BORDER_WHITE */
    if (key.is_shadow) {
        key.mag_filter = 1;
        key.min_filter = 1;
        key.mip_filter = 0;
        key.addr_u = 4;
        key.addr_v = 4;
        key.addr_w = 4;
        key.max_aniso = 1;
        key.min_lod = 0;
        key.border_argb = 0xFFFFFFFFu;
    }

    auto it = sampler_cache_.find(key);
    if (it != sampler_cache_.end()) {
        if (out_sampler) *out_sampler = it->second.sampler;
        return it->second.bindless_slot;
    }

    float lod_bias = 0.0f;
    std::memcpy(&lod_bias, &key.lod_bias_bits, sizeof(float));

    VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    ci.magFilter    = map_filter(key.mag_filter);
    ci.minFilter    = map_filter(key.min_filter);
    ci.mipmapMode   = map_mip(key.mip_filter);
    ci.addressModeU = map_addr(key.addr_u);
    ci.addressModeV = map_addr(key.addr_v);
    ci.addressModeW = map_addr(key.addr_w);
    ci.mipLodBias   = lod_bias;
    ci.minLod       = (key.mip_filter == 0) ? 0.0f : float(key.min_lod);
    ci.maxLod       = (key.mip_filter == 0) ? 0.0f : VK_LOD_CLAMP_NONE;
    if (aniso_enabled_ && key.max_aniso > 1u &&
        (key.min_filter == 3u || key.mag_filter == 3u)) {
        ci.anisotropyEnable = VK_TRUE;
        ci.maxAnisotropy = std::min(float(key.max_aniso), max_aniso_cap_);
    }
    ci.borderColor  = (key.border_argb == 0xFFFFFFFFu)
                          ? VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE
                          : VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;

    VkSampler s = VK_NULL_HANDLE;
    if (vk.create_sampler(dev, &ci, nullptr, &s) != VK_SUCCESS) {
        if (out_sampler) *out_sampler = VK_NULL_HANDLE;
        return 0;
    }

    uint32_t slot = 0;
    if (bindless_ && next_samp_ < kMaxSamplers) {
        slot = next_samp_++;
        set_bindless_sampler_slot(vk, dev, slot, s);
    }

    sampler_cache_.emplace(key, CachedSampler{s, slot});
    if (out_sampler) *out_sampler = s;
    return slot;
}

bool DescriptorSystem::bind_for_draw(const VkFuncs& vk,
                                     VkDevice dev,
                                     VkCommandBuffer cmd,
                                     uint32_t frame_slot,
                                     VkBuffer ubo_buf,
                                     uint32_t vs_ubo_off, uint32_t vs_ubo_size,
                                     uint32_t ps_ubo_off, uint32_t ps_ubo_size,
                                     const uint32_t tex_slots[8],
                                     const uint32_t samp_slots[8],
                                     const VkImageView tex_views[8],
                                     const VkSampler samplers[8],
                                     uint8_t sampler_mask,
                                     uint32_t alpha_cfg,
                                     CmdPacketQueue* cmd_q) {
    if (bindless_) {
        const uint32_t slot = frame_slot % kMaxFrames;
        VkDescriptorSet s0 = set0_dyn_[slot];
        if (set0_buf_[slot] != ubo_buf && s0 && ubo_buf) {
            /* Updated once per frame slot when ring buffer handle changes; range 4096B covers c[0..255]. */
            VkDescriptorBufferInfo bi[2] = {
                {ubo_buf, 0, 4096u},
                {ubo_buf, 0, 4096u},
            };
            VkWriteDescriptorSet ws[2]{};
            ws[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            ws[0].dstSet = s0; ws[0].dstBinding = 0; ws[0].descriptorCount = 1;
            ws[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
            ws[0].pBufferInfo = &bi[0];
            ws[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            ws[1].dstSet = s0; ws[1].dstBinding = 1; ws[1].descriptorCount = 1;
            ws[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
            ws[1].pBufferInfo = &bi[1];
            vk.update_desc_sets(dev, 2, ws, 0, nullptr);
            set0_buf_[slot] = ubo_buf;
        }
        const bool use_q = (cmd_q && cmd_q->is_running());
        if (!ubo_bound_ || ubo_buf != last_ubo_buf_ ||
            vs_ubo_off != last_vs_off_ || ps_ubo_off != last_ps_off_) {
            if (use_q) {
                CmdBindDescUboPayload bp{uint64_t(uintptr_t(s0)), vs_ubo_off, 0u, ps_ubo_off, 0u};
                cmd_q->enqueue(CmdType::BindDescUbo, bp);
            } else {
                const uint32_t dyn_offs[2] = {vs_ubo_off, ps_ubo_off};
                vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_layout_, 0, 1, &s0, 2, dyn_offs);
            }
            ++desc_binds_frame_;
            ubo_bound_ = true;
            last_ubo_buf_ = ubo_buf;
            last_vs_off_ = vs_ubo_off; last_vs_sz_ = vs_ubo_size;
            last_ps_off_ = ps_ubo_off; last_ps_sz_ = ps_ubo_size;
        }
        if (!set1_bound_) {
            VkDescriptorSet s1 = bindless_set1_[slot];
            if (use_q) {
                CmdBindDescSet1Payload sp{uint64_t(uintptr_t(s1))};
                cmd_q->enqueue(CmdType::BindDescSet1, sp);
            } else {
                vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_layout_, 1, 1, &s1, 0, nullptr);
            }
            ++desc_binds_frame_;
            set1_bound_ = true;
        }

        DrawPushConstants pc{};
        for (uint32_t i = 0; i < 8; ++i) {
            pc.tex_idx[i]  = tex_slots ? tex_slots[i] : 0u;
            pc.samp_idx[i] = samp_slots ? samp_slots[i] : 0u;
        }
        pc.alpha_cfg[0] = alpha_cfg;
        if (!pc_valid_ || std::memcmp(&last_pc_, &pc, sizeof(pc)) != 0) {
            if (use_q) {
                uint8_t* raw = static_cast<uint8_t*>(
                    cmd_q->enqueue_raw(CmdType::PushConstants, uint32_t(sizeof(CmdPushConstPayload) + sizeof(pc))));
                if (raw) {
                    CmdPushConstPayload ph{0u, uint32_t(sizeof(pc)), uint32_t(VK_SHADER_STAGE_FRAGMENT_BIT), 0u};
                    std::memcpy(raw, &ph, sizeof(ph));
                    std::memcpy(raw + sizeof(ph), &pc, sizeof(pc));
                }
            } else {
                vk.cmd_push_constants(cmd, pipe_layout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), &pc);
            }
            last_pc_ = pc;
            pc_valid_ = true;
        }
        return true;
    }

    /* Per-frame descriptor set cache for fallback_pool (bindless=0):
     * binding 0/1 use UNIFORM_BUFFER_DYNAMIC so draws with identical textures/samplers
     * reuse the same VkDescriptorSet with updated dynamic offsets (0 alloc / 0 update). */
    uint64_t fh = 14695981039346656037ull;
    auto fmix = [&](uint64_t v) { fh ^= v; fh *= 1099511628211ull; };
    fmix(uint64_t(uintptr_t(ubo_buf)));
    fmix(sampler_mask);
    for (uint32_t i = 0; i < 8; ++i) {
        if ((sampler_mask & (1u << i)) == 0) continue;
        fmix(tex_views ? uint64_t(uintptr_t(tex_views[i])) : 0ull);
        fmix(samplers ? uint64_t(uintptr_t(samplers[i])) : 0ull);
    }
    FbCacheEntry& ce = fb_cache_[fh & (kFbCacheSize - 1u)];
    bool hit = ce.valid && ce.hash == fh && ce.mask == sampler_mask && ce.set != VK_NULL_HANDLE;
    if (hit) {
        for (uint32_t i = 0; i < 8; ++i) {
            if ((sampler_mask & (1u << i)) == 0) continue;
            const VkImageView tv = tex_views ? tex_views[i] : VK_NULL_HANDLE;
            const VkSampler ts = samplers ? samplers[i] : VK_NULL_HANDLE;
            if (ce.views[i] != tv || ce.samps[i] != ts) { hit = false; break; }
        }
    }

    VkDescriptorSet set = VK_NULL_HANDLE;
    if (hit) {
        set = ce.set;
        ++fb_cache_hits_frame_;
    } else {
        VkDescriptorPool pool = frame_pools_[frame_slot % kMaxFrames];
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool;
        ai.descriptorSetCount = 1;
        ai.pSetLayouts = &set0_layout_;
        if (vk.alloc_desc_sets(dev, &ai, &set) != VK_SUCCESS) {
            ++desc_fail_count_;
            return false;
        }

        VkDescriptorBufferInfo bi[2] = {
            {ubo_buf, 0, 4096u},
            {ubo_buf, 0, 4096u},
        };
        VkDescriptorImageInfo ii[8]{};
        VkWriteDescriptorSet ws[10]{};
        uint32_t wn = 0;
        ws[wn].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[wn].dstSet = set; ws[wn].dstBinding = 0; ws[wn].descriptorCount = 1;
        ws[wn].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        ws[wn].pBufferInfo = &bi[0]; ++wn;
        ws[wn].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[wn].dstSet = set; ws[wn].dstBinding = 1; ws[wn].descriptorCount = 1;
        ws[wn].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        ws[wn].pBufferInfo = &bi[1]; ++wn;

        for (uint32_t i = 0; i < 8; ++i) {
            if ((sampler_mask & (1u << i)) == 0 || !tex_views || !samplers || !tex_views[i] || !samplers[i]) continue;
            ii[i].imageView = tex_views[i];
            ii[i].sampler = samplers[i];
            ii[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            ws[wn].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            ws[wn].dstSet = set; ws[wn].dstBinding = 2 + i; ws[wn].descriptorCount = 1;
            ws[wn].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            ws[wn].pImageInfo = &ii[i];
            ++wn;
        }
        vk.update_desc_sets(dev, wn, ws, 0, nullptr);
        ++fb_updates_frame_;

        ce.hash = fh;
        ce.set = set;
        ce.mask = sampler_mask;
        ce.valid = true;
        for (uint32_t i = 0; i < 8; ++i) {
            ce.views[i] = ((sampler_mask & (1u << i)) != 0 && tex_views) ? tex_views[i] : VK_NULL_HANDLE;
            ce.samps[i] = ((sampler_mask & (1u << i)) != 0 && samplers) ? samplers[i] : VK_NULL_HANDLE;
        }
    }

    if (set != last_fb_set_ || vs_ubo_off != last_vs_off_ || ps_ubo_off != last_ps_off_) {
        const uint32_t dyn_offs[2] = {vs_ubo_off, ps_ubo_off};
        vk.cmd_bind_desc_sets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_layout_, 0, 1, &set, 2, dyn_offs);
        last_fb_set_ = set;
        last_vs_off_ = vs_ubo_off;
        last_ps_off_ = ps_ubo_off;
        ++desc_binds_frame_;
    }
    if (!pc_valid_ || last_fb_alpha_ != alpha_cfg) {
        const uint32_t ac[4] = {alpha_cfg, 0u, 0u, 0u};
        vk.cmd_push_constants(cmd, pipe_layout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, ac);
        last_fb_alpha_ = alpha_cfg;
        pc_valid_ = true;
    }
    return true;
}

} // namespace ps_vk
