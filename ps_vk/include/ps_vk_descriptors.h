#pragma once
/*
 * ps_vk_descriptors.h — Dual descriptor & sampler cache for ps_vk.
 *
 * Fast path (Turnip Mesa 27, bindless=1):
 *   set 0 (push_descriptor): binding 0 = VS UBO dynamic, binding 1 = PS UBO dynamic
 *   push_constant (96 B): uvec4 tex_idx[4]; uvec4 samp_idx[2];
 *   set 1 (UPDATE_AFTER_BIND): binding 0 = tex2d[1024], 1 = cube[64], 2 = 3d[16], 3 = sampler[32]
 *
 * Fallback path (Qualcomm 512.502.0 / fp32_fallback, bindless=0):
 *   set 0: binding 0 = VS UBO dynamic, binding 1 = PS UBO dynamic,
 *          binding 2..9 = COMBINED_IMAGE_SAMPLER (s0..s7)
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <unordered_map>
#include <vector>

#include "ps_vk_caps.h"
#include "ps_vk_loader.h"

namespace ps_vk {

class CmdPacketQueue;

struct DrawPushConstants {
    uint32_t tex_idx[16];  /* s0..s7 in [0..7], spare [8..15] */
    uint32_t samp_idx[8];  /* s0..s7 sampler indices */
    uint32_t alpha_cfg[4]; /* [0] = (en | (func<<1) | (ref<<8)) */
};
static_assert(sizeof(DrawPushConstants) == 112, "push_constant block must match GLSL DrawPC (112B)");

struct SamplerKey {
    uint8_t  addr_u      = 1; /* D3DTADDRESS_WRAP */
    uint8_t  addr_v      = 1;
    uint8_t  addr_w      = 1;
    uint8_t  mag_filter  = 2; /* D3DTEXF_LINEAR */
    uint8_t  min_filter  = 2;
    uint8_t  mip_filter  = 2;
    uint8_t  max_aniso   = 1;
    uint8_t  min_lod     = 0; /* D3DSAMP_MAXMIPLEVEL (9) */
    uint8_t  is_shadow   = 0; /* forces POINT + BORDER_WHITE when sh_lin==0 */
    uint32_t border_argb = 0;
    uint32_t lod_bias_bits = 0;

    bool operator==(const SamplerKey& o) const {
        return addr_u == o.addr_u && addr_v == o.addr_v && addr_w == o.addr_w &&
               mag_filter == o.mag_filter && min_filter == o.min_filter && mip_filter == o.mip_filter &&
               max_aniso == o.max_aniso && min_lod == o.min_lod && is_shadow == o.is_shadow &&
               border_argb == o.border_argb && lod_bias_bits == o.lod_bias_bits;
    }
};

struct SamplerKeyHash {
    size_t operator()(const SamplerKey& k) const;
};

class DescriptorSystem {
public:
    static constexpr uint32_t kMaxTex2d    = 4096;
    static constexpr uint32_t kMaxTexCube  = 256;
    static constexpr uint32_t kMaxTex3d    = 64;
    static constexpr uint32_t kMaxSamplers = 128;
    static constexpr uint32_t kMaxFrames   = 3;
    static constexpr uint32_t kPoolSetsPerFrame = 16384;

    bool init(const VkFuncs& vk, VkDevice dev, const DeviceCaps& caps);
    void destroy(const VkFuncs& vk, VkDevice dev);

    void begin_frame(const VkFuncs& vk, VkDevice dev, uint32_t frame_slot);
    void end_frame() { in_active_frame_ = false; }
    void flush_all_bindless(const VkFuncs& vk, VkDevice dev);
    void reset_cmd_cache() {
        set1_bound_ = false;
        pc_valid_ = false;
        ubo_bound_ = false;
        last_ubo_buf_ = VK_NULL_HANDLE;
        last_fb_set_ = VK_NULL_HANDLE;
        last_vs_off_ = 0; last_vs_sz_ = 0;
        last_ps_off_ = 0; last_ps_sz_ = 0;
    }

    /* Bindless slot registration (slot 0 reserved for dummy/shadow sampler) */
    void set_bindless_image_slot(const VkFuncs& vk, VkDevice dev,
                                 uint32_t binding /* 0=2d,1=cube,2=3d */,
                                 uint32_t slot, VkImageView view);
    void set_bindless_sampler_slot(const VkFuncs& vk, VkDevice dev,
                                   uint32_t slot, VkSampler sampler);
    uint32_t register_bindless_image(const VkFuncs& vk, VkDevice dev,
                                     uint32_t binding /* 0=2d,1=cube,2=3d */,
                                     VkImageView view);
    void release_bindless_image(uint32_t binding, uint32_t slot, uint64_t serial);
    void reclaim_slots(uint64_t completed_serial);
    uint32_t get_or_create_sampler(const VkFuncs& vk, VkDevice dev,
                                   const SamplerKey& key, VkSampler* out_sampler);

    /* Bind descriptors + dynamic UBO offsets (+ push constants on bindless) */
    bool bind_for_draw(const VkFuncs& vk,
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
                       CmdPacketQueue* cmd_q = nullptr);

    VkPipelineLayout pipeline_layout() const { return pipe_layout_; }
    bool is_bindless() const { return bindless_; }
    uint32_t sampler_count() const { return static_cast<uint32_t>(sampler_cache_.size()); }
    uint32_t desc_fail_count() const { return desc_fail_count_; }
    uint32_t desc_binds_frame() const { return desc_binds_frame_; }
    uint32_t fb_cache_hits_frame() const { return fb_cache_hits_frame_; }
    uint32_t fb_updates_frame() const { return fb_updates_frame_; }

private:
    struct CachedSampler {
        VkSampler sampler = VK_NULL_HANDLE;
        uint32_t  bindless_slot = 0;
    };

    bool                  bindless_ = false;
    bool                  aniso_enabled_ = false;
    float                 max_aniso_cap_ = 1.0f;
    bool                  set1_bound_ = false;
    bool                  pc_valid_ = false;
    bool                  ubo_bound_ = false;
    VkBuffer              last_ubo_buf_ = VK_NULL_HANDLE;
    uint32_t              last_vs_off_ = 0, last_vs_sz_ = 0;
    uint32_t              last_ps_off_ = 0, last_ps_sz_ = 0;
    uint32_t              desc_binds_frame_ = 0;
    uint32_t              fb_cache_hits_frame_ = 0;
    uint32_t              fb_updates_frame_ = 0;
    struct FbCacheEntry {
        uint64_t        hash = 0;
        VkDescriptorSet set = VK_NULL_HANDLE;
        uint8_t         mask = 0;
        bool            valid = false;
        VkImageView     views[8]{};
        VkSampler       samps[8]{};
    };
    static constexpr uint32_t kFbCacheSize = 1024;
    FbCacheEntry          fb_cache_[kFbCacheSize]{};
    VkDescriptorSet       last_fb_set_ = VK_NULL_HANDLE;
    DrawPushConstants     last_pc_{};
    uint32_t              last_fb_alpha_ = 0;
    VkDescriptorSetLayout set0_layout_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout set1_layout_ = VK_NULL_HANDLE;
    VkPipelineLayout      pipe_layout_ = VK_NULL_HANDLE;

    /* Persistent per-frame set 0 for bindless+UNIFORM_BUFFER_DYNAMIC (no push_descriptor overhead) */
    VkDescriptorPool      set0_pool_ = VK_NULL_HANDLE;
    VkDescriptorSet       set0_dyn_[kMaxFrames]{};
    VkBuffer              set0_buf_[kMaxFrames]{};

    /* Bindless triple-buffered globals (zero mid-flight mutation on in-flight GPU sets) */
    struct PendingWrite {
        uint32_t    binding = 0; /* 0=2d, 1=cube, 2=3d, 3=sampler */
        uint32_t    slot    = 0;
        VkImageView view    = VK_NULL_HANDLE;
        VkSampler   sampler = VK_NULL_HANDLE;
    };
    void enqueue_bindless_write(const VkFuncs& vk, VkDevice dev, const PendingWrite& pw);
    void flush_bindless_slot(const VkFuncs& vk, VkDevice dev, uint32_t slot_idx);

    VkDescriptorPool      bindless_pool_ = VK_NULL_HANDLE;
    VkDescriptorSet       bindless_set1_[kMaxFrames]{};
    std::vector<PendingWrite> pending_writes_[kMaxFrames];
    uint32_t              cur_slot_ = 0;
    bool                  in_active_frame_ = false;
    uint32_t              next_tex2d_ = 1;
    uint32_t              next_cube_  = 1;
    uint32_t              next_3d_    = 1;
    uint32_t              next_samp_  = 1;
    struct RetiredSlot { uint32_t binding; uint32_t slot; uint64_t serial; };
    std::vector<RetiredSlot> retired_slots_;
    std::vector<uint32_t>    free_tex2d_;
    std::vector<uint32_t>    free_cube_;
    std::vector<uint32_t>    free_3d_;

    /* Fallback rotating pools */
    VkDescriptorPool      frame_pools_[kMaxFrames]{};
    uint32_t              desc_fail_count_ = 0;

    std::unordered_map<SamplerKey, CachedSampler, SamplerKeyHash> sampler_cache_;
};

} // namespace ps_vk
