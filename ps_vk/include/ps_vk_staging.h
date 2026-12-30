#pragma once
/*
 * ps_vk_staging.h — Real GPU image/buffer upload + exception-free DXT1/2/3/4/5 decoder.
 * Fixes DXT2/DXT4 premultiplied-alpha handling without C++ exceptions (-fno-exceptions).
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <stddef.h>
#include <unordered_map>
#include <vector>

#include "ps_vk_loader.h"
#include "ps_vk_resources.h"

namespace ps_vk {

/*
 * ImageLayoutTracker — Single source of truth for per-(VkImage, mip, layer)
 * VkImageLayout state. Emits narrow batched VkImageMemoryBarriers only when
 * oldLayout != newLayout (or force_barrier=true), preventing wrong-oldLayout
 * UBWC metadata corruption and R/W hazards on Adreno/Turnip.
 */
class ImageLayoutTracker {
public:
    void register_image(VkImage img,
                        VkImageAspectFlags aspect,
                        uint32_t levels,
                        uint32_t layers,
                        VkImageLayout initial_layout = VK_IMAGE_LAYOUT_UNDEFINED);
    void unregister_image(VkImage img);
    void clear();

    VkImageLayout get(VkImage img, uint32_t mip = 0, uint32_t layer = 0) const;
    bool has_uniform_layout(VkImage img, VkImageLayout layout) const;

    /* Update tracked layout without emitting a barrier (e.g. RenderPass finalLayout). */
    void set_range(VkImage img,
                   VkImageLayout layout,
                   uint32_t base_mip, uint32_t mip_count,
                   uint32_t base_layer, uint32_t layer_count);

    /* Emit batched narrow VkImageMemoryBarriers for every subresource whose
     * tracked layout differs from new_layout (or all in range if force_barrier). */
    uint32_t transition_range(const VkFuncs& vk,
                              VkCommandBuffer cmd,
                              VkImage img,
                              VkImageAspectFlags aspect,
                              VkImageLayout new_layout,
                              uint32_t base_mip, uint32_t mip_count,
                              uint32_t base_layer, uint32_t layer_count,
                              bool force_barrier = false);

    using BarrierEmitFn = void (*)(VkImage img, VkImageAspectFlags aspect,
                                   VkImageLayout old_layout, VkImageLayout new_layout,
                                   uint32_t base_mip, uint32_t mip_count,
                                   uint32_t base_layer, uint32_t layer_count,
                                   void* user);
    /* Race-free variant: updates tracked layouts on game thread and emits
     * barrier descriptors through callback (e.g. into CmdPacketQueue). */
    uint32_t transition_range_emit(VkImage img,
                                   VkImageAspectFlags aspect,
                                   VkImageLayout new_layout,
                                   uint32_t base_mip, uint32_t mip_count,
                                   uint32_t base_layer, uint32_t layer_count,
                                   BarrierEmitFn emit_fn, void* user,
                                   bool force_barrier = false);

    uint32_t total_barriers() const { return total_barriers_; }
    uint32_t skipped_redundant() const { return skipped_redundant_; }
    void reset_counters() { total_barriers_ = 0; skipped_redundant_ = 0; }

private:
    struct Entry {
        VkImageAspectFlags         aspect = VK_IMAGE_ASPECT_COLOR_BIT;
        uint32_t                   levels = 1;
        uint32_t                   layers = 1;
        std::vector<VkImageLayout> layouts; /* indexed by mip * layers + layer */
    };
    std::unordered_map<VkImage, Entry> entries_;
    uint32_t total_barriers_ = 0;
    uint32_t skipped_redundant_ = 0;
};

class StagingUploader {
public:
    /* Exception-free DXT1/2/3/4/5 block -> RGBA8 decoder.
     * For DXT2/DXT4 (premult=true), preserves alpha-premultiplied RGB flag clearly. */
    static bool decode_dxt_rgba8(uint32_t fourcc,
                                 uint32_t w, uint32_t h,
                                 const uint8_t* src, size_t src_bytes,
                                 uint8_t* dst_rgba, size_t dst_pitch,
                                 bool* out_is_premult = nullptr);

    /* Upload solid RGBA8 color into every face/depth texel of a 1x1 / 1x1x1 dummy image */
    static bool upload_solid_texture(const VkFuncs& vk,
                                     VkPhysicalDevice phys,
                                     VkDevice dev,
                                     VkCommandPool cmd_pool,
                                     VkQueue queue,
                                     const TextureEntry& tex,
                                     uint32_t rgba8);

    /* Upload full 3D DDS volume texture (32x32x32 mips=6/6 uncompressed or BCn/DXT) */
    static bool upload_dds_volume(const VkFuncs& vk,
                                  VkPhysicalDevice phys,
                                  VkDevice dev,
                                  VkCommandPool cmd_pool,
                                  VkQueue queue,
                                  const uint8_t* dds_bytes,
                                  size_t dds_size,
                                  bool allow_hw_bc,
                                  TextureEntry& out_tex);

    /* Fill a narrow VkImageMemoryBarrier + src/dst stage masks (no ALL_COMMANDS_BIT) */
    static void fill_layout_barrier(VkImageMemoryBarrier& bar,
                                    VkPipelineStageFlags& src_stage,
                                    VkPipelineStageFlags& dst_stage,
                                    VkImage img,
                                    VkImageAspectFlags aspect,
                                    VkImageLayout old_layout,
                                    VkImageLayout new_layout,
                                    uint32_t base_mip, uint32_t mip_count,
                                    uint32_t base_layer, uint32_t layer_count);

    /* Transition layout cleanly (never ALL_COMMANDS_BIT) */
    static void transition_image(const VkFuncs& vk,
                                 VkCommandBuffer cmd,
                                 VkImage img,
                                 VkImageAspectFlags aspect,
                                 VkImageLayout old_layout,
                                 VkImageLayout new_layout,
                                 uint32_t base_mip, uint32_t mip_count,
                                 uint32_t base_layer, uint32_t layer_count);
};

} // namespace ps_vk
