#include "ps_vk_alloc.h"

#include <algorithm>

namespace ps_vk {

static inline VkDeviceSize align_up(VkDeviceSize v, VkDeviceSize a) {
    return (a <= 1u) ? v : ((v + a - 1u) & ~(a - 1u));
}

void MemoryAllocator::init(const VkFuncs& vk, VkPhysicalDevice phys, VkDeviceSize non_coherent_atom) {
    vk.get_phys_mem_props(phys, &mem_props_);
    non_coherent_atom_ = std::max<VkDeviceSize>(1u, non_coherent_atom);
}

uint32_t MemoryAllocator::find_mem_type(uint32_t type_bits, VkMemoryPropertyFlags want) const {
    for (uint32_t i = 0; i < mem_props_.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) && (mem_props_.memoryTypes[i].propertyFlags & want) == want) {
            return i;
        }
    }
    return UINT32_MAX;
}

bool MemoryAllocator::try_alloc_in_slab(Slab& s, VkDeviceSize size, VkDeviceSize align,
                                        VkDeviceSize& out_off) {
    for (size_t i = 0; i < s.free_list.size(); ++i) {
        FreeSpan sp = s.free_list[i];
        const VkDeviceSize aligned = align_up(sp.offset, align);
        if (aligned < sp.offset) continue;
        const VkDeviceSize pad = aligned - sp.offset;
        if (sp.size < pad + size) continue;

        const VkDeviceSize tail_off = aligned + size;
        const VkDeviceSize tail_sz  = sp.size - pad - size;
        if (pad > 0 && tail_sz > 0) {
            s.free_list[i] = {sp.offset, pad};
            s.free_list.insert(s.free_list.begin() + ptrdiff_t(i + 1), {tail_off, tail_sz});
        } else if (pad > 0) {
            s.free_list[i] = {sp.offset, pad};
        } else if (tail_sz > 0) {
            s.free_list[i] = {tail_off, tail_sz};
        } else {
            s.free_list.erase(s.free_list.begin() + ptrdiff_t(i));
        }
        s.used_bytes += size;
        bytes_used_ += size;
        out_off = aligned;
        return true;
    }
    return false;
}

uint32_t MemoryAllocator::create_slab(const VkFuncs& vk, VkDevice dev, uint32_t mem_type,
                                      bool is_image, bool host_visible, bool coherent,
                                      VkDeviceSize slab_size) {
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize  = slab_size;
    ai.memoryTypeIndex = mem_type;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    if (vk.alloc_memory(dev, &ai, nullptr, &mem) != VK_SUCCESS) return UINT32_MAX;

    void* mp = nullptr;
    if (host_visible) {
        if (vk.map_memory(dev, mem, 0, slab_size, 0, &mp) != VK_SUCCESS || !mp) {
            vk.free_memory(dev, mem, nullptr);
            return UINT32_MAX;
        }
    }

    uint32_t idx = UINT32_MAX;
    for (uint32_t i = 0; i < uint32_t(slabs_.size()); ++i) {
        if (!slabs_[i].alive) { idx = i; break; }
    }
    if (idx == UINT32_MAX) {
        idx = uint32_t(slabs_.size());
        slabs_.emplace_back();
    }
    Slab& s = slabs_[idx];
    s.alive        = true;
    s.mem_type     = mem_type;
    s.is_image     = is_image;
    s.host_visible = host_visible;
    s.coherent     = coherent;
    s.memory       = mem;
    s.size         = slab_size;
    s.used_bytes   = 0;
    s.mapped       = static_cast<uint8_t*>(mp);
    s.free_list.assign(1, FreeSpan{0, slab_size});

    ++slabs_alive_;
    bytes_alloc_ += slab_size;
    return idx;
}

void MemoryAllocator::destroy_slab(const VkFuncs& vk, VkDevice dev, uint32_t idx) {
    if (idx >= uint32_t(slabs_.size())) return;
    Slab& s = slabs_[idx];
    if (!s.alive) return;
    if (s.mapped && s.memory) vk.unmap_memory(dev, s.memory);
    if (s.memory) vk.free_memory(dev, s.memory, nullptr);
    bytes_alloc_ = (bytes_alloc_ >= s.size) ? (bytes_alloc_ - s.size) : 0;
    bytes_used_  = (bytes_used_ >= s.used_bytes) ? (bytes_used_ - s.used_bytes) : 0;
    if (slabs_alive_ > 0) --slabs_alive_;
    s = Slab{};
}

void MemoryAllocator::release_in_slab(const VkFuncs& vk, VkDevice dev, uint32_t idx,
                                      VkDeviceSize off, VkDeviceSize size) {
    if (idx >= uint32_t(slabs_.size())) return;
    Slab& s = slabs_[idx];
    if (!s.alive) return;

    size_t pos = 0;
    while (pos < s.free_list.size() && s.free_list[pos].offset < off) ++pos;
    s.free_list.insert(s.free_list.begin() + ptrdiff_t(pos), FreeSpan{off, size});
    /* Coalesce with next and previous spans. */
    if (pos + 1 < s.free_list.size() &&
        s.free_list[pos].offset + s.free_list[pos].size == s.free_list[pos + 1].offset) {
        s.free_list[pos].size += s.free_list[pos + 1].size;
        s.free_list.erase(s.free_list.begin() + ptrdiff_t(pos + 1));
    }
    if (pos > 0 &&
        s.free_list[pos - 1].offset + s.free_list[pos - 1].size == s.free_list[pos].offset) {
        s.free_list[pos - 1].size += s.free_list[pos].size;
        s.free_list.erase(s.free_list.begin() + ptrdiff_t(pos));
    }
    s.used_bytes = (s.used_bytes >= size) ? (s.used_bytes - size) : 0;
    bytes_used_  = (bytes_used_ >= size) ? (bytes_used_ - size) : 0;

    /* Free completely empty slabs while keeping 1 warm slab per (mem_type, is_image) bucket. */
    if (s.used_bytes == 0) {
        uint32_t empty_siblings = 0;
        for (uint32_t i = 0; i < uint32_t(slabs_.size()); ++i) {
            if (i == idx || !slabs_[i].alive) continue;
            if (slabs_[i].mem_type == s.mem_type && slabs_[i].is_image == s.is_image &&
                slabs_[i].used_bytes == 0) {
                ++empty_siblings;
            }
        }
        if (empty_siblings >= 1u) destroy_slab(vk, dev, idx);
    }
}

bool MemoryAllocator::alloc_dedicated(const VkFuncs& vk, VkDevice dev, VkDeviceSize size,
                                      uint32_t mem_type, bool host_visible, bool coherent,
                                      Allocation& out_alloc) {
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize  = size;
    ai.memoryTypeIndex = mem_type;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    if (vk.alloc_memory(dev, &ai, nullptr, &mem) != VK_SUCCESS) return false;
    void* mp = nullptr;
    if (host_visible) {
        if (vk.map_memory(dev, mem, 0, size, 0, &mp) != VK_SUCCESS || !mp) {
            vk.free_memory(dev, mem, nullptr);
            return false;
        }
    }
    out_alloc = Allocation{};
    out_alloc.memory    = mem;
    out_alloc.offset    = 0;
    out_alloc.size      = size;
    out_alloc.mapped    = static_cast<uint8_t*>(mp);
    out_alloc.slab_idx  = UINT32_MAX;
    out_alloc.dedicated = true;
    out_alloc.coherent  = coherent;
    ++dedicated_alive_;
    bytes_alloc_ += size;
    bytes_used_  += size;
    return true;
}

bool MemoryAllocator::suballoc(const VkFuncs& vk, VkDevice dev, const VkMemoryRequirements& mr,
                               uint32_t mem_type, bool is_image, bool host_visible, bool coherent,
                               Allocation& out_alloc) {
    const VkDeviceSize align = host_visible
        ? std::max<VkDeviceSize>(mr.alignment, non_coherent_atom_)
        : std::max<VkDeviceSize>(mr.alignment, 1u);
    const VkDeviceSize req_sz = host_visible ? align_up(mr.size, non_coherent_atom_) : mr.size;
    const VkDeviceSize slab_sz = host_visible ? kHostSlabSize : kDeviceSlabSize;

    if (req_sz > kDedicatedThresh || req_sz > slab_sz) {
        return alloc_dedicated(vk, dev, mr.size, mem_type, host_visible, coherent, out_alloc);
    }
    for (uint32_t i = 0; i < uint32_t(slabs_.size()); ++i) {
        Slab& s = slabs_[i];
        if (!s.alive || s.mem_type != mem_type || s.is_image != is_image) continue;
        VkDeviceSize off = 0;
        if (try_alloc_in_slab(s, req_sz, align, off)) {
            out_alloc = Allocation{};
            out_alloc.memory    = s.memory;
            out_alloc.offset    = off;
            out_alloc.size      = req_sz;
            out_alloc.mapped    = s.mapped ? (s.mapped + off) : nullptr;
            out_alloc.slab_idx  = i;
            out_alloc.dedicated = false;
            out_alloc.coherent  = s.coherent;
            return true;
        }
    }
    const uint32_t new_idx = create_slab(vk, dev, mem_type, is_image, host_visible, coherent, slab_sz);
    if (new_idx != UINT32_MAX) {
        VkDeviceSize off = 0;
        if (try_alloc_in_slab(slabs_[new_idx], req_sz, align, off)) {
            Slab& s = slabs_[new_idx];
            out_alloc = Allocation{};
            out_alloc.memory    = s.memory;
            out_alloc.offset    = off;
            out_alloc.size      = req_sz;
            out_alloc.mapped    = s.mapped ? (s.mapped + off) : nullptr;
            out_alloc.slab_idx  = new_idx;
            out_alloc.dedicated = false;
            out_alloc.coherent  = s.coherent;
            return true;
        }
    }
    return alloc_dedicated(vk, dev, mr.size, mem_type, host_visible, coherent, out_alloc);
}

bool MemoryAllocator::alloc_buffer(const VkFuncs& vk, VkDevice dev, VkDeviceSize size,
                                   VkBufferUsageFlags usage,
                                   VkMemoryPropertyFlags pref_flags,
                                   VkMemoryPropertyFlags fallback_flags,
                                   VkBuffer& out_buf, Allocation& out_alloc) {
    out_buf = VK_NULL_HANDLE;
    out_alloc = Allocation{};
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size        = std::max<VkDeviceSize>(16u, size);
    bi.usage       = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vk.create_buffer(dev, &bi, nullptr, &out_buf) != VK_SUCCESS) return false;

    VkMemoryRequirements mr{};
    vk.get_buffer_mem_reqs(dev, out_buf, &mr);
    uint32_t mt = find_mem_type(mr.memoryTypeBits, pref_flags);
    VkMemoryPropertyFlags chosen = pref_flags;
    if (mt == UINT32_MAX && fallback_flags != 0) {
        mt = find_mem_type(mr.memoryTypeBits, fallback_flags);
        chosen = fallback_flags;
    }
    if (mt == UINT32_MAX) {
        vk.destroy_buffer(dev, out_buf, nullptr);
        out_buf = VK_NULL_HANDLE;
        return false;
    }
    const VkMemoryPropertyFlags mp = mem_props_.memoryTypes[mt].propertyFlags;
    const bool host_vis = ((mp & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0) ||
                          ((chosen & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0);
    const bool coherent = (mp & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    if (!suballoc(vk, dev, mr, mt, false, host_vis, coherent, out_alloc)) {
        vk.destroy_buffer(dev, out_buf, nullptr);
        out_buf = VK_NULL_HANDLE;
        return false;
    }
    if (vk.bind_buffer_mem(dev, out_buf, out_alloc.memory, out_alloc.offset) != VK_SUCCESS) {
        free_buffer(vk, dev, out_buf, out_alloc);
        out_buf = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

bool MemoryAllocator::alloc_image(const VkFuncs& vk, VkDevice dev, const VkImageCreateInfo& ici,
                                  VkMemoryPropertyFlags want_flags,
                                  VkImage& out_img, Allocation& out_alloc) {
    out_img = VK_NULL_HANDLE;
    out_alloc = Allocation{};
    if (vk.create_image(dev, &ici, nullptr, &out_img) != VK_SUCCESS) return false;

    VkMemoryRequirements mr{};
    vk.get_image_mem_reqs(dev, out_img, &mr);
    const uint32_t mt = find_mem_type(mr.memoryTypeBits, want_flags);
    if (mt == UINT32_MAX) {
        vk.destroy_image(dev, out_img, nullptr);
        out_img = VK_NULL_HANDLE;
        return false;
    }
    const VkMemoryPropertyFlags mp = mem_props_.memoryTypes[mt].propertyFlags;
    const bool host_vis = (mp & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0 &&
                          (want_flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0;
    const bool coherent = (mp & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    if (!suballoc(vk, dev, mr, mt, ici.tiling == VK_IMAGE_TILING_OPTIMAL, host_vis, coherent, out_alloc)) {
        vk.destroy_image(dev, out_img, nullptr);
        out_img = VK_NULL_HANDLE;
        return false;
    }
    if (vk.bind_image_mem(dev, out_img, out_alloc.memory, out_alloc.offset) != VK_SUCCESS) {
        free_image(vk, dev, out_img, out_alloc);
        out_img = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

void MemoryAllocator::flush_range(const VkFuncs& vk, VkDevice dev, const Allocation& a,
                                  VkDeviceSize rel_off, VkDeviceSize len) const {
    if (!a.valid() || a.coherent || !vk.flush_mapped_ranges) return;
    const VkDeviceSize atom = non_coherent_atom_;
    VkDeviceSize start = (a.offset + rel_off) & ~(atom - 1u);
    VkDeviceSize end_raw = (len == VK_WHOLE_SIZE) ? (a.offset + a.size) : (a.offset + rel_off + len);
    VkDeviceSize end = align_up(end_raw, atom);
    VkDeviceSize max_end = a.dedicated ? a.size : slabs_[a.slab_idx].size;
    if (end > max_end) end = max_end;
    if (start >= end) return;
    VkMappedMemoryRange rg{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
    rg.memory = a.memory;
    rg.offset = start;
    rg.size   = (a.dedicated && end == a.size) ? VK_WHOLE_SIZE : (end - start);
    vk.flush_mapped_ranges(dev, 1, &rg);
}

void MemoryAllocator::free_alloc_only(const VkFuncs& vk, VkDevice dev, Allocation& a) {
    if (!a.valid()) return;
    if (a.dedicated) {
        if (a.mapped) vk.unmap_memory(dev, a.memory);
        vk.free_memory(dev, a.memory, nullptr);
        bytes_alloc_ = (bytes_alloc_ >= a.size) ? (bytes_alloc_ - a.size) : 0;
        bytes_used_  = (bytes_used_ >= a.size) ? (bytes_used_ - a.size) : 0;
        if (dedicated_alive_ > 0) --dedicated_alive_;
    } else {
        release_in_slab(vk, dev, a.slab_idx, a.offset, a.size);
    }
    a = Allocation{};
}

void MemoryAllocator::free_buffer(const VkFuncs& vk, VkDevice dev, VkBuffer buf, Allocation& a) {
    if (buf) vk.destroy_buffer(dev, buf, nullptr);
    free_alloc_only(vk, dev, a);
}

void MemoryAllocator::free_image(const VkFuncs& vk, VkDevice dev, VkImage img, Allocation& a,
                                 VkDeviceMemory raw_mem) {
    if (img) vk.destroy_image(dev, img, nullptr);
    if (a.valid()) free_alloc_only(vk, dev, a);
    else if (raw_mem) vk.free_memory(dev, raw_mem, nullptr);
}

void MemoryAllocator::defer_destroy_buffer(VkBuffer buf, const Allocation& a, uint64_t retire_serial) {
    if (!buf && !a.valid()) return;
    DeferredItem it{};
    it.retire_serial = retire_serial;
    it.kind          = DeferredKind::Buffer;
    it.buf           = buf;
    it.alloc         = a;
    deferred_.push_back(it);
}

void MemoryAllocator::defer_destroy_image(VkImage img, const Allocation& a, VkDeviceMemory raw_mem,
                                          uint64_t retire_serial) {
    if (!img && !a.valid() && !raw_mem) return;
    DeferredItem it{};
    it.retire_serial = retire_serial;
    it.kind          = DeferredKind::Image;
    it.img           = img;
    it.alloc         = a;
    it.raw_mem       = raw_mem;
    deferred_.push_back(it);
}

void MemoryAllocator::defer_destroy_image_view(VkImageView view, uint64_t retire_serial) {
    if (!view) return;
    DeferredItem it{};
    it.retire_serial = retire_serial;
    it.kind          = DeferredKind::ImageView;
    it.view          = view;
    deferred_.push_back(it);
}

void MemoryAllocator::defer_destroy_framebuffer(VkFramebuffer fb, uint64_t retire_serial) {
    if (!fb) return;
    DeferredItem it{};
    it.retire_serial = retire_serial;
    it.kind          = DeferredKind::Framebuffer;
    it.fb            = fb;
    deferred_.push_back(it);
}

void MemoryAllocator::defer_free_guest_va(uint32_t va, uint64_t retire_serial) {
    if (!va) return;
    DeferredItem it{};
    it.retire_serial = retire_serial;
    it.kind          = DeferredKind::GuestVa;
    it.guest_va      = va;
    deferred_.push_back(it);
}

void MemoryAllocator::destroy_item(const VkFuncs& vk, VkDevice dev, DeferredItem& it) {
    switch (it.kind) {
    case DeferredKind::Framebuffer:
        if (it.fb) vk.destroy_framebuffer(dev, it.fb, nullptr);
        break;
    case DeferredKind::ImageView:
        if (it.view) vk.destroy_image_view(dev, it.view, nullptr);
        break;
    case DeferredKind::Buffer:
        free_buffer(vk, dev, it.buf, it.alloc);
        break;
    case DeferredKind::Image:
        free_image(vk, dev, it.img, it.alloc, it.raw_mem);
        break;
    case DeferredKind::GuestVa:
        if (it.guest_va && gh_free_fn_) gh_free_fn_(it.guest_va);
        break;
    }
}

void MemoryAllocator::reclaim(const VkFuncs& vk, VkDevice dev, uint64_t completed_serial) {
    if (deferred_.empty()) return;
    size_t write = 0;
    for (size_t i = 0; i < deferred_.size(); ++i) {
        if (deferred_[i].retire_serial <= completed_serial) {
            destroy_item(vk, dev, deferred_[i]);
        } else {
            if (write != i) deferred_[write] = deferred_[i];
            ++write;
        }
    }
    deferred_.resize(write);
}

void MemoryAllocator::flush_all(const VkFuncs& vk, VkDevice dev) {
    /* Destroy views/framebuffers before images/buffers/memory. */
    for (int pass = 0; pass < 3; ++pass) {
        for (auto& it : deferred_) {
            const int p = (it.kind == DeferredKind::Framebuffer || it.kind == DeferredKind::ImageView) ? 0
                        : (it.kind == DeferredKind::Buffer || it.kind == DeferredKind::Image) ? 1 : 2;
            if (p == pass) destroy_item(vk, dev, it);
        }
    }
    deferred_.clear();
    for (uint32_t i = 0; i < uint32_t(slabs_.size()); ++i) {
        if (slabs_[i].alive) destroy_slab(vk, dev, i);
    }
    slabs_.clear();
}

AllocStats MemoryAllocator::stats() const {
    AllocStats st{};
    st.vk_allocs       = slabs_alive_ + dedicated_alive_;
    st.slabs_alive     = slabs_alive_;
    st.dedicated_alive = dedicated_alive_;
    st.deferred_count  = uint32_t(deferred_.size());
    st.bytes_used      = bytes_used_;
    st.bytes_alloc     = bytes_alloc_;
    return st;
}

} // namespace ps_vk
