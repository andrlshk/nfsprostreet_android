#pragma once
/*
 * ps_vk_alloc.h — Unified VkDeviceMemory slab sub-allocator + frame-serial
 * deferred destroy queue for ps_vk.
 *
 * Design:
 *   - DEVICE_LOCAL slabs: 32 MB
 *   - HOST_VISIBLE slabs: 16 MB (persistently mapped)
 *   - Separate buckets per (memory_type_index, is_image) to eliminate
 *     bufferImageGranularity overlap hazards.
 *   - Allocations > 16 MB (or slab-create fallback) use dedicated VkDeviceMemory.
 *   - Deferred destroy queue reclaims resources only after the GPU submit fence
 *     carrying >= retire_serial has signaled (or flush_all() after device_wait_idle).
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <vector>

#include "ps_vk_loader.h"

namespace ps_vk {

struct Allocation {
    VkDeviceMemory memory    = VK_NULL_HANDLE;
    VkDeviceSize   offset    = 0;
    VkDeviceSize   size      = 0;
    uint8_t*       mapped    = nullptr; /* slab_mapped + offset when HOST_VISIBLE */
    uint32_t       slab_idx  = UINT32_MAX;
    bool           dedicated = false;
    bool           coherent  = true;

    bool valid() const { return memory != VK_NULL_HANDLE; }
};

struct AllocStats {
    uint32_t vk_allocs       = 0; /* total live vkAllocateMemory calls (slabs + dedicated) */
    uint32_t slabs_alive     = 0;
    uint32_t dedicated_alive = 0;
    uint32_t deferred_count  = 0;
    uint64_t bytes_used      = 0;
    uint64_t bytes_alloc     = 0;
};

class MemoryAllocator {
public:
    static constexpr VkDeviceSize kDeviceSlabSize = 32ull * 1024u * 1024u;
    static constexpr VkDeviceSize kHostSlabSize   = 16ull * 1024u * 1024u;
    static constexpr VkDeviceSize kDedicatedThresh = 16ull * 1024u * 1024u;

    using GuestFreeFn = void (*)(uint32_t va);

    void init(const VkFuncs& vk, VkPhysicalDevice phys, VkDeviceSize non_coherent_atom);
    void set_guest_free_fn(GuestFreeFn fn) { gh_free_fn_ = fn; }

    uint32_t find_mem_type(uint32_t type_bits, VkMemoryPropertyFlags want) const;

    bool alloc_buffer(const VkFuncs& vk, VkDevice dev, VkDeviceSize size,
                      VkBufferUsageFlags usage,
                      VkMemoryPropertyFlags pref_flags,
                      VkMemoryPropertyFlags fallback_flags,
                      VkBuffer& out_buf, Allocation& out_alloc);

    bool alloc_image(const VkFuncs& vk, VkDevice dev, const VkImageCreateInfo& ici,
                     VkMemoryPropertyFlags want_flags,
                     VkImage& out_img, Allocation& out_alloc);

    void flush_range(const VkFuncs& vk, VkDevice dev, const Allocation& a,
                     VkDeviceSize rel_off = 0, VkDeviceSize len = VK_WHOLE_SIZE) const;

    /* Immediate free (caller must guarantee GPU idle / never submitted). */
    void free_buffer(const VkFuncs& vk, VkDevice dev, VkBuffer buf, Allocation& a);
    void free_image(const VkFuncs& vk, VkDevice dev, VkImage img, Allocation& a,
                    VkDeviceMemory raw_mem = VK_NULL_HANDLE);
    void free_alloc_only(const VkFuncs& vk, VkDevice dev, Allocation& a);

    /* Deferred destroy (safe while GPU work referencing handle may still be in flight). */
    void defer_destroy_buffer(VkBuffer buf, const Allocation& a, uint64_t retire_serial);
    void defer_destroy_image(VkImage img, const Allocation& a, VkDeviceMemory raw_mem,
                             uint64_t retire_serial);
    void defer_destroy_image_view(VkImageView view, uint64_t retire_serial);
    void defer_destroy_framebuffer(VkFramebuffer fb, uint64_t retire_serial);
    void defer_free_guest_va(uint32_t va, uint64_t retire_serial);

    void reclaim(const VkFuncs& vk, VkDevice dev, uint64_t completed_serial);
    void flush_all(const VkFuncs& vk, VkDevice dev);

    AllocStats stats() const;

private:
    struct FreeSpan {
        VkDeviceSize offset = 0;
        VkDeviceSize size   = 0;
    };

    struct Slab {
        bool           alive        = false;
        uint32_t       mem_type     = 0;
        bool           is_image     = false;
        bool           host_visible = false;
        bool           coherent     = true;
        VkDeviceMemory memory       = VK_NULL_HANDLE;
        VkDeviceSize   size         = 0;
        VkDeviceSize   used_bytes   = 0;
        uint8_t*       mapped       = nullptr;
        std::vector<FreeSpan> free_list;
    };

    enum class DeferredKind : uint8_t {
        Framebuffer = 0,
        ImageView   = 1,
        Buffer      = 2,
        Image       = 3,
        GuestVa     = 4,
    };

    struct DeferredItem {
        uint64_t       retire_serial = 0;
        DeferredKind   kind          = DeferredKind::Buffer;
        VkBuffer       buf           = VK_NULL_HANDLE;
        VkImage        img           = VK_NULL_HANDLE;
        VkImageView    view          = VK_NULL_HANDLE;
        VkFramebuffer  fb            = VK_NULL_HANDLE;
        VkDeviceMemory raw_mem       = VK_NULL_HANDLE;
        Allocation     alloc{};
        uint32_t       guest_va      = 0;
    };

    bool suballoc(const VkFuncs& vk, VkDevice dev, const VkMemoryRequirements& mr,
                  uint32_t mem_type, bool is_image, bool host_visible, bool coherent,
                  Allocation& out_alloc);
    bool alloc_dedicated(const VkFuncs& vk, VkDevice dev, VkDeviceSize size,
                         uint32_t mem_type, bool host_visible, bool coherent,
                         Allocation& out_alloc);
    uint32_t create_slab(const VkFuncs& vk, VkDevice dev, uint32_t mem_type,
                         bool is_image, bool host_visible, bool coherent, VkDeviceSize slab_size);
    void destroy_slab(const VkFuncs& vk, VkDevice dev, uint32_t idx);
    bool try_alloc_in_slab(Slab& s, VkDeviceSize size, VkDeviceSize align, VkDeviceSize& out_off);
    void release_in_slab(const VkFuncs& vk, VkDevice dev, uint32_t idx,
                         VkDeviceSize off, VkDeviceSize size);
    void destroy_item(const VkFuncs& vk, VkDevice dev, DeferredItem& it);

    VkPhysicalDeviceMemoryProperties mem_props_{};
    VkDeviceSize                     non_coherent_atom_ = 64;
    GuestFreeFn                      gh_free_fn_        = nullptr;

    std::vector<Slab>         slabs_;
    std::vector<DeferredItem> deferred_;

    uint32_t slabs_alive_     = 0;
    uint32_t dedicated_alive_ = 0;
    uint64_t bytes_used_      = 0;
    uint64_t bytes_alloc_     = 0;
};

} // namespace ps_vk
