#include "ps_vk_ring.h"

#include <android/log.h>
#include <algorithm>

namespace ps_vk {

static VkDeviceSize align_up(VkDeviceSize v, VkDeviceSize a) {
    return (a > 1) ? ((v + a - 1) & ~(a - 1)) : v;
}

static uint32_t find_host_visible_mem(const VkFuncs& vk, VkPhysicalDevice phys,
                                      uint32_t type_bits, bool& out_coherent) {
    VkPhysicalDeviceMemoryProperties mp{};
    vk.get_phys_mem_props(phys, &mp);
    const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                       VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) {
            out_coherent = true;
            return i;
        }
    }
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) &&
            (mp.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
            out_coherent = false;
            return i;
        }
    }
    return UINT32_MAX;
}

bool RingArena::create_stream(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                              VkBufferUsageFlags usage, VkDeviceSize total_bytes, Stream& out) {
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = total_bytes;
    bi.usage = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vk.create_buffer(dev, &bi, nullptr, &out.buf) != VK_SUCCESS) return false;

    VkMemoryRequirements mr{};
    vk.get_buffer_mem_reqs(dev, out.buf, &mr);
    uint32_t mem_idx = find_host_visible_mem(vk, phys, mr.memoryTypeBits, out.coherent);
    if (mem_idx == UINT32_MAX) return false;

    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = mem_idx;
    if (vk.alloc_memory(dev, &ai, nullptr, &out.mem) != VK_SUCCESS) return false;
    if (vk.bind_buffer_mem(dev, out.buf, out.mem, 0) != VK_SUCCESS) return false;

    void* mapped = nullptr;
    if (vk.map_memory(dev, out.mem, 0, total_bytes, 0, &mapped) != VK_SUCCESS) return false;
    out.base = static_cast<uint8_t*>(mapped);
    out.cursor = 0;
    return true;
}

bool RingArena::init(const VkFuncs& vk,
                     VkPhysicalDevice phys,
                     VkDevice dev,
                     uint32_t frame_count,
                     VkDeviceSize ubo_bytes_per_frame,
                     VkDeviceSize vb_ib_bytes_per_frame,
                     uint32_t min_ubo_align,
                     uint32_t non_coherent_atom) {
    frame_count_ = std::clamp(frame_count, 1u, kMaxFrames);
    ubo_align_   = std::max(16u, min_ubo_align);
    atom_align_  = std::max(16u, non_coherent_atom);

    ubo_.per_frame   = align_up(ubo_bytes_per_frame, atom_align_);
    vb_ib_.per_frame = align_up(vb_ib_bytes_per_frame, atom_align_);

    /* +4096B trailing guard so UNIFORM_BUFFER_DYNAMIC with fixed 4096B range
     * stays strictly in-bounds for the final slice in the last frame slot. */
    if (!create_stream(vk, phys, dev, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                       ubo_.per_frame * frame_count_ + 4096u, ubo_)) {
        destroy(vk, dev);
        return false;
    }
    if (!create_stream(vk, phys, dev,
                       VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                           VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                           VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                       vb_ib_.per_frame * frame_count_, vb_ib_)) {
        destroy(vk, dev);
        return false;
    }
    __android_log_print(
        ANDROID_LOG_INFO, "ps_vk",
        "RING init frames=%u ubo_slice=%llu KB vb_ib_slice=%llu KB coherent=%d/%d",
        frame_count_,
        static_cast<unsigned long long>(ubo_.per_frame / 1024),
        static_cast<unsigned long long>(vb_ib_.per_frame / 1024),
        int(ubo_.coherent), int(vb_ib_.coherent));
    return true;
}

void RingArena::destroy(const VkFuncs& vk, VkDevice dev) {
    auto kill = [&](Stream& s) {
        if (s.mem && s.base) vk.unmap_memory(dev, s.mem);
        if (s.buf) vk.destroy_buffer(dev, s.buf, nullptr);
        if (s.mem) vk.free_memory(dev, s.mem, nullptr);
        s = Stream{};
    };
    kill(ubo_);
    kill(vb_ib_);
}

void RingArena::begin_frame(uint32_t frame_slot) {
    active_slot_ = frame_slot % frame_count_;
    last_ubo_used_ = static_cast<uint32_t>(ubo_.cursor);
    last_vb_used_  = static_cast<uint32_t>(vb_ib_.cursor);
    ubo_.cursor = 0;
    vb_ib_.cursor = 0;
}

RingAllocation RingArena::alloc_ubo(uint32_t bytes) {
    VkDeviceSize aligned = align_up(ubo_.cursor, ubo_align_);
    if (aligned + bytes > ubo_.per_frame) return {};
    VkDeviceSize abs_off = ubo_.per_frame * active_slot_ + aligned;
    ubo_.cursor = aligned + bytes;
    return {ubo_.buf, abs_off, ubo_.base + abs_off};
}

RingAllocation RingArena::alloc_vb_ib(uint32_t bytes, uint32_t align) {
    VkDeviceSize aligned = align_up(vb_ib_.cursor, std::max(align, 16u));
    if (aligned + bytes > vb_ib_.per_frame) return {};
    VkDeviceSize abs_off = vb_ib_.per_frame * active_slot_ + aligned;
    vb_ib_.cursor = aligned + bytes;
    return {vb_ib_.buf, abs_off, vb_ib_.base + abs_off};
}

void RingArena::flush_frame(const VkFuncs& vk, VkDevice dev) {
    VkMappedMemoryRange ranges[2]{};
    uint32_t n = 0;
    if (!ubo_.coherent && ubo_.cursor > 0) {
        ranges[n].sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        ranges[n].memory = ubo_.mem;
        ranges[n].offset = ubo_.per_frame * active_slot_;
        ranges[n].size   = align_up(ubo_.cursor, atom_align_);
        ++n;
    }
    if (!vb_ib_.coherent && vb_ib_.cursor > 0) {
        ranges[n].sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        ranges[n].memory = vb_ib_.mem;
        ranges[n].offset = vb_ib_.per_frame * active_slot_;
        ranges[n].size   = align_up(vb_ib_.cursor, atom_align_);
        ++n;
    }
    if (n > 0) {
        vk.flush_mapped_ranges(dev, n, ranges);
    }
}

} // namespace ps_vk
