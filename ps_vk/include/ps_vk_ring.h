#pragma once
/*
 * ps_vk_ring.h — Triple-buffered persistent-mapped Ring Arena (replaces d3d9_locks.inc mirrors).
 * One linear slice per frame-in-flight; reset strictly after that frame's VkFence signals.
 */

#include <vulkan/vulkan.h>
#include <stdint.h>

#include "ps_vk_loader.h"

namespace ps_vk {

struct RingAllocation {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceSize offset = 0;
    uint8_t* ptr = nullptr;
};

class RingArena {
public:
    static constexpr uint32_t kMaxFrames = 3;

    bool init(const VkFuncs& vk,
              VkPhysicalDevice phys,
              VkDevice dev,
              uint32_t frame_count,
              VkDeviceSize ubo_bytes_per_frame,
              VkDeviceSize vb_ib_bytes_per_frame,
              uint32_t min_ubo_align,
              uint32_t non_coherent_atom);

    void destroy(const VkFuncs& vk, VkDevice dev);

    /* Call ONLY after frame_slot's VkFence has signaled */
    void begin_frame(uint32_t frame_slot);

    RingAllocation alloc_ubo(uint32_t bytes);
    RingAllocation alloc_vb_ib(uint32_t bytes, uint32_t align = 16);

    void flush_frame(const VkFuncs& vk, VkDevice dev);

    uint32_t last_ubo_bytes() const { return last_ubo_used_; }
    uint32_t last_vb_ib_bytes() const { return last_vb_used_; }

private:
    struct Stream {
        VkBuffer       buf  = VK_NULL_HANDLE;
        VkDeviceMemory mem  = VK_NULL_HANDLE;
        uint8_t*       base = nullptr;
        VkDeviceSize   per_frame = 0;
        VkDeviceSize   cursor    = 0;
        bool           coherent  = true;
    };

    bool create_stream(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                       VkBufferUsageFlags usage, VkDeviceSize total_bytes, Stream& out);

    uint32_t frame_count_   = kMaxFrames;
    uint32_t active_slot_   = 0;
    uint32_t ubo_align_     = 256;
    uint32_t atom_align_    = 64;
    uint32_t last_ubo_used_ = 0;
    uint32_t last_vb_used_  = 0;
    Stream   ubo_;
    Stream   vb_ib_;
};

} // namespace ps_vk
