#include "ps_vk_staging.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace ps_vk {

static constexpr uint32_t fcc(char a, char b, char c, char d) {
    return uint32_t(a) | (uint32_t(b) << 8) | (uint32_t(c) << 16) | (uint32_t(d) << 24);
}

static uint32_t find_mem(const VkFuncs& vk, VkPhysicalDevice phys,
                         uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp{};
    vk.get_phys_mem_props(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    }
    return UINT32_MAX;
}

static void decode_block(uint32_t mode, const uint8_t* block, uint8_t tile[16][4]) {
    const uint8_t* colors = block + (mode == 1 ? 0 : 8);
    uint16_t ep[2]{};
    std::memcpy(ep, colors, 4);
    uint8_t pal[4][4]{};
    for (uint32_t i = 0; i < 2; ++i) {
        uint32_t r = (ep[i] >> 11) & 31u;
        uint32_t g = (ep[i] >> 5) & 63u;
        uint32_t b = ep[i] & 31u;
        pal[i][0] = uint8_t((r << 3) | (r >> 2));
        pal[i][1] = uint8_t((g << 2) | (g >> 4));
        pal[i][2] = uint8_t((b << 3) | (b >> 2));
        pal[i][3] = 255u;
    }
    if (mode != 1 || ep[0] > ep[1]) {
        for (uint32_t c = 0; c < 3; ++c) {
            pal[2][c] = uint8_t((2u * pal[0][c] + pal[1][c]) / 3u);
            pal[3][c] = uint8_t((pal[0][c] + 2u * pal[1][c]) / 3u);
        }
        pal[2][3] = 255u;
        pal[3][3] = 255u;
    } else {
        for (uint32_t c = 0; c < 3; ++c) {
            pal[2][c] = uint8_t((pal[0][c] + pal[1][c]) / 2u);
        }
        pal[2][3] = 255u;
        pal[3][3] = 0u;
    }
    uint32_t idx = 0;
    std::memcpy(&idx, colors + 4, 4);
    for (uint32_t p = 0; p < 16; ++p) {
        std::memcpy(tile[p], pal[(idx >> (p * 2u)) & 3u], 4);
    }
    if (mode == 2 || mode == 3) {
        for (uint32_t p = 0; p < 16; ++p) {
            tile[p][3] = uint8_t(((block[p / 2u] >> ((p & 1u) * 4u)) & 15u) * 17u);
        }
    } else if (mode == 4 || mode == 5) {
        uint8_t a[8]{};
        a[0] = block[0];
        a[1] = block[1];
        if (a[0] > a[1]) {
            for (uint32_t i = 1; i <= 6; ++i) a[i + 1] = uint8_t(((7u - i) * a[0] + i * a[1]) / 7u);
        } else {
            for (uint32_t i = 1; i <= 4; ++i) a[i + 1] = uint8_t(((5u - i) * a[0] + i * a[1]) / 5u);
            a[6] = 0;
            a[7] = 255;
        }
        uint64_t aidx = 0;
        for (uint32_t i = 0; i < 6; ++i) aidx |= uint64_t(block[2 + i]) << (8u * i);
        for (uint32_t p = 0; p < 16; ++p) tile[p][3] = a[(aidx >> (p * 3u)) & 7u];
    }
}

bool StagingUploader::decode_dxt_rgba8(uint32_t fourcc,
                                       uint32_t w, uint32_t h,
                                       const uint8_t* src, size_t src_bytes,
                                       uint8_t* dst_rgba, size_t dst_pitch,
                                       bool* out_is_premult) {
    uint32_t mode = 0;
    bool premult = false;
    if (fourcc == fcc('D', 'X', 'T', '1')) mode = 1;
    else if (fourcc == fcc('D', 'X', 'T', '2')) { mode = 2; premult = true; }
    else if (fourcc == fcc('D', 'X', 'T', '3')) mode = 3;
    else if (fourcc == fcc('D', 'X', 'T', '4')) { mode = 4; premult = true; }
    else if (fourcc == fcc('D', 'X', 'T', '5')) mode = 5;
    else return false;
    if (out_is_premult) *out_is_premult = premult;

    const uint64_t bw = (uint64_t(w) + 3u) / 4u;
    const uint64_t bh = (uint64_t(h) + 3u) / 4u;
    const uint32_t bb = (mode == 1) ? 8u : 16u;
    if (!src || !dst_rgba || !w || !h || bw * bh * bb > src_bytes) return false;

    uint8_t tile[16][4];
    for (uint32_t by = 0; by < bh; ++by) {
        for (uint32_t bx = 0; bx < bw; ++bx) {
            decode_block(mode, src + (size_t(by) * bw + bx) * bb, tile);
            const uint32_t y_end = std::min<uint32_t>(4u, h - by * 4u);
            const uint32_t x_end = std::min<uint32_t>(4u, w - bx * 4u);
            for (uint32_t y = 0; y < y_end; ++y) {
                uint8_t* row = dst_rgba + size_t(by * 4u + y) * dst_pitch + size_t(bx * 4u) * 4u;
                std::memcpy(row, tile[y * 4u], size_t(x_end) * 4u);
            }
        }
    }
    return true;
}

void ImageLayoutTracker::register_image(VkImage img,
                                        VkImageAspectFlags aspect,
                                        uint32_t levels,
                                        uint32_t layers,
                                        VkImageLayout initial_layout) {
    if (!img) return;
    levels = std::max(1u, levels);
    layers = std::max(1u, layers);
    Entry e{};
    e.aspect = aspect;
    e.levels = levels;
    e.layers = layers;
    e.layouts.assign(size_t(levels) * size_t(layers), initial_layout);
    entries_[img] = std::move(e);
}

void ImageLayoutTracker::unregister_image(VkImage img) {
    if (!img) return;
    entries_.erase(img);
}

void ImageLayoutTracker::clear() {
    entries_.clear();
}

VkImageLayout ImageLayoutTracker::get(VkImage img, uint32_t mip, uint32_t layer) const {
    auto it = entries_.find(img);
    if (it == entries_.end()) return VK_IMAGE_LAYOUT_UNDEFINED;
    const auto& e = it->second;
    if (mip >= e.levels || layer >= e.layers) return VK_IMAGE_LAYOUT_UNDEFINED;
    return e.layouts[size_t(mip) * size_t(e.layers) + size_t(layer)];
}

bool ImageLayoutTracker::has_uniform_layout(VkImage img, VkImageLayout layout) const {
    auto it = entries_.find(img);
    if (it == entries_.end()) return false;
    for (VkImageLayout l : it->second.layouts) {
        if (l != layout) return false;
    }
    return true;
}

void ImageLayoutTracker::set_range(VkImage img,
                                   VkImageLayout layout,
                                   uint32_t base_mip, uint32_t mip_count,
                                   uint32_t base_layer, uint32_t layer_count) {
    if (!img) return;
    auto it = entries_.find(img);
    if (it == entries_.end()) return;
    auto& e = it->second;
    const uint32_t m_end = std::min(e.levels, base_mip + mip_count);
    const uint32_t l_end = std::min(e.layers, base_layer + layer_count);
    for (uint32_t m = base_mip; m < m_end; ++m) {
        for (uint32_t l = base_layer; l < l_end; ++l) {
            e.layouts[size_t(m) * size_t(e.layers) + size_t(l)] = layout;
        }
    }
}

uint32_t ImageLayoutTracker::transition_range(const VkFuncs& vk,
                                              VkCommandBuffer cmd,
                                              VkImage img,
                                              VkImageAspectFlags aspect,
                                              VkImageLayout new_layout,
                                              uint32_t base_mip, uint32_t mip_count,
                                              uint32_t base_layer, uint32_t layer_count,
                                              bool force_barrier) {
    if (!img || !cmd || mip_count == 0 || layer_count == 0) return 0;
    auto it = entries_.find(img);
    if (it == entries_.end()) {
        /* Fallback for unregistered image: emit once and start tracking it. */
        StagingUploader::transition_image(vk, cmd, img, aspect,
                                          VK_IMAGE_LAYOUT_UNDEFINED, new_layout,
                                          base_mip, mip_count, base_layer, layer_count);
        register_image(img, aspect, base_mip + mip_count, base_layer + layer_count,
                       VK_IMAGE_LAYOUT_UNDEFINED);
        set_range(img, new_layout, base_mip, mip_count, base_layer, layer_count);
        ++total_barriers_;
        return 1;
    }

    auto& e = it->second;
    const uint32_t m_end = std::min(e.levels, base_mip + mip_count);
    const uint32_t l_end = std::min(e.layers, base_layer + layer_count);
    if (base_mip >= m_end || base_layer >= l_end) return 0;

    static constexpr uint32_t kBatch = 32;
    VkImageMemoryBarrier bars[kBatch]{};
    uint32_t nb = 0;
    VkPipelineStageFlags union_src = 0;
    VkPipelineStageFlags union_dst = 0;
    uint32_t emitted = 0;

    auto flush = [&]() {
        if (nb == 0) return;
        vk.cmd_pipeline_barrier(cmd, union_src, union_dst, 0, 0, nullptr, 0, nullptr, nb, bars);
        emitted += nb;
        total_barriers_ += nb;
        nb = 0;
        union_src = 0;
        union_dst = 0;
    };

    for (uint32_t m = base_mip; m < m_end; ++m) {
        uint32_t l = base_layer;
        while (l < l_end) {
            const VkImageLayout old_l = e.layouts[size_t(m) * size_t(e.layers) + size_t(l)];
            uint32_t run = 1;
            while (l + run < l_end &&
                   e.layouts[size_t(m) * size_t(e.layers) + size_t(l + run)] == old_l) {
                ++run;
            }
            if (old_l != new_layout || force_barrier) {
                if (nb == kBatch) flush();
                VkPipelineStageFlags ss = 0, ds = 0;
                StagingUploader::fill_layout_barrier(bars[nb], ss, ds, img, aspect,
                                                     old_l, new_layout, m, 1, l, run);
                union_src |= ss;
                union_dst |= ds;
                ++nb;
                for (uint32_t k = 0; k < run; ++k) {
                    e.layouts[size_t(m) * size_t(e.layers) + size_t(l + k)] = new_layout;
                }
            } else {
                skipped_redundant_ += run;
            }
            l += run;
        }
    }
    flush();
    return emitted;
}

uint32_t ImageLayoutTracker::transition_range_emit(VkImage img,
                                                   VkImageAspectFlags aspect,
                                                   VkImageLayout new_layout,
                                                   uint32_t base_mip, uint32_t mip_count,
                                                   uint32_t base_layer, uint32_t layer_count,
                                                   BarrierEmitFn emit_fn, void* user,
                                                   bool force_barrier) {
    if (!img || !emit_fn || mip_count == 0 || layer_count == 0) return 0;
    auto it = entries_.find(img);
    if (it == entries_.end()) {
        emit_fn(img, aspect, VK_IMAGE_LAYOUT_UNDEFINED, new_layout,
                base_mip, mip_count, base_layer, layer_count, user);
        register_image(img, aspect, base_mip + mip_count, base_layer + layer_count,
                       VK_IMAGE_LAYOUT_UNDEFINED);
        set_range(img, new_layout, base_mip, mip_count, base_layer, layer_count);
        ++total_barriers_;
        return 1;
    }

    auto& e = it->second;
    const uint32_t m_end = std::min(e.levels, base_mip + mip_count);
    const uint32_t l_end = std::min(e.layers, base_layer + layer_count);
    if (base_mip >= m_end || base_layer >= l_end) return 0;

    uint32_t emitted = 0;
    for (uint32_t m = base_mip; m < m_end; ++m) {
        uint32_t l = base_layer;
        while (l < l_end) {
            const VkImageLayout old_l = e.layouts[size_t(m) * size_t(e.layers) + size_t(l)];
            uint32_t run = 1;
            while (l + run < l_end &&
                   e.layouts[size_t(m) * size_t(e.layers) + size_t(l + run)] == old_l) {
                ++run;
            }
            if (old_l != new_layout || force_barrier) {
                emit_fn(img, aspect, old_l, new_layout, m, 1, l, run, user);
                ++emitted;
                ++total_barriers_;
                for (uint32_t k = 0; k < run; ++k) {
                    e.layouts[size_t(m) * size_t(e.layers) + size_t(l + k)] = new_layout;
                }
            } else {
                skipped_redundant_ += run;
            }
            l += run;
        }
    }
    return emitted;
}

void StagingUploader::fill_layout_barrier(VkImageMemoryBarrier& bar,
                                          VkPipelineStageFlags& src_stage,
                                          VkPipelineStageFlags& dst_stage,
                                          VkImage img,
                                          VkImageAspectFlags aspect,
                                          VkImageLayout old_layout,
                                          VkImageLayout new_layout,
                                          uint32_t base_mip, uint32_t mip_count,
                                          uint32_t base_layer, uint32_t layer_count) {
    bar = VkImageMemoryBarrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    bar.oldLayout = old_layout;
    bar.newLayout = new_layout;
    bar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bar.image = img;
    bar.subresourceRange = {aspect, base_mip, mip_count, base_layer, layer_count};

    src_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    dst_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    bar.srcAccessMask = 0;
    bar.dstAccessMask = 0;

    switch (old_layout) {
    case VK_IMAGE_LAYOUT_UNDEFINED:
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        bar.srcAccessMask = 0;
        src_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        bar.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        bar.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        bar.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
        src_stage = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        break;
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        bar.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        src_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        break;
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        bar.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        src_stage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        break;
    default:
        bar.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
        src_stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        break;
    }

    switch (new_layout) {
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        bar.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        bar.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        bar.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        dst_stage = VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        break;
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        bar.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dst_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        break;
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        bar.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dst_stage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        break;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        bar.dstAccessMask = 0;
        dst_stage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        break;
    default:
        bar.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        dst_stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        break;
    }
}

void StagingUploader::transition_image(const VkFuncs& vk,
                                       VkCommandBuffer cmd,
                                       VkImage img,
                                       VkImageAspectFlags aspect,
                                       VkImageLayout old_layout,
                                       VkImageLayout new_layout,
                                       uint32_t base_mip, uint32_t mip_count,
                                       uint32_t base_layer, uint32_t layer_count) {
    VkImageMemoryBarrier bar{};
    VkPipelineStageFlags src_stage = 0, dst_stage = 0;
    fill_layout_barrier(bar, src_stage, dst_stage, img, aspect,
                        old_layout, new_layout, base_mip, mip_count, base_layer, layer_count);
    vk.cmd_pipeline_barrier(cmd, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1, &bar);
}

static bool run_oneshot_copy(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                             VkCommandPool pool, VkQueue queue,
                             const uint8_t* payload, size_t payload_bytes,
                             VkImage dst_img, const VkBufferImageCopy* regions, uint32_t region_cnt,
                             uint32_t mip_cnt, uint32_t layer_cnt) {
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = payload_bytes;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vk.create_buffer(dev, &bi, nullptr, &buf) != VK_SUCCESS) return false;

    VkMemoryRequirements mr{};
    vk.get_buffer_mem_reqs(dev, buf, &mr);
    uint32_t mt = find_mem(vk, phys, mr.memoryTypeBits,
                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (mt == UINT32_MAX) { vk.destroy_buffer(dev, buf, nullptr); return false; }

    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &mem) != VK_SUCCESS) { vk.destroy_buffer(dev, buf, nullptr); return false; }
    vk.bind_buffer_mem(dev, buf, mem, 0);

    void* ptr = nullptr;
    vk.map_memory(dev, mem, 0, payload_bytes, 0, &ptr);
    std::memcpy(ptr, payload, payload_bytes);
    vk.unmap_memory(dev, mem);

    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool;
    cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbi.commandBufferCount = 1;
    if (vk.alloc_cmd_buffers(dev, &cbi, &cmd) != VK_SUCCESS) {
        vk.destroy_buffer(dev, buf, nullptr);
        vk.free_memory(dev, mem, nullptr);
        return false;
    }

    VkCommandBufferBeginInfo bgi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bgi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk.begin_cmd_buffer(cmd, &bgi);
    StagingUploader::transition_image(vk, cmd, dst_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                      0, mip_cnt, 0, layer_cnt);
    vk.cmd_copy_buffer_to_image(cmd, buf, dst_img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, region_cnt, regions);
    StagingUploader::transition_image(vk, cmd, dst_img, VK_IMAGE_ASPECT_COLOR_BIT,
                                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                      0, mip_cnt, 0, layer_cnt);
    vk.end_cmd_buffer(cmd);

    VkFence fence = VK_NULL_HANDLE;
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    vk.create_fence(dev, &fci, nullptr, &fence);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    vk.queue_submit(queue, 1, &si, fence);
    vk.wait_for_fences(dev, 1, &fence, VK_TRUE, UINT64_MAX);
    vk.destroy_fence(dev, fence, nullptr);
    vk.destroy_buffer(dev, buf, nullptr);
    vk.free_memory(dev, mem, nullptr);
    return true;
}

bool StagingUploader::upload_solid_texture(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                                           VkCommandPool cmd_pool, VkQueue queue,
                                           const TextureEntry& tex, uint32_t rgba8) {
    if (!tex.image || tex.width == 0 || tex.height == 0 || tex.depth == 0 || tex.layers == 0) return false;
    const size_t px_count = size_t(tex.width) * tex.height * tex.depth * tex.layers;
    std::vector<uint32_t> pixels(px_count, rgba8);

    VkBufferImageCopy r{};
    r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    r.imageSubresource.mipLevel = 0;
    r.imageSubresource.baseArrayLayer = 0;
    r.imageSubresource.layerCount = tex.layers;
    r.imageExtent = {tex.width, tex.height, tex.depth};
    return run_oneshot_copy(vk, phys, dev, cmd_pool, queue,
                            reinterpret_cast<const uint8_t*>(pixels.data()),
                            pixels.size() * sizeof(uint32_t),
                            tex.image, &r, 1, 1, tex.layers);
}

bool StagingUploader::upload_dds_volume(const VkFuncs& vk, VkPhysicalDevice phys, VkDevice dev,
                                        VkCommandPool cmd_pool, VkQueue queue,
                                        const uint8_t* dds_bytes, size_t dds_size,
                                        bool allow_hw_bc, TextureEntry& out_tex) {
    DdsVolumeHeaderInfo hdr{};
    if (!ResourceManager::parse_dds_volume_header(dds_bytes, dds_size, hdr) || !hdr.is_volume) return false;

    const bool is_dxt = (hdr.fourcc == fcc('D', 'X', 'T', '1') ||
                         hdr.fourcc == fcc('D', 'X', 'T', '2') ||
                         hdr.fourcc == fcc('D', 'X', 'T', '3') ||
                         hdr.fourcc == fcc('D', 'X', 'T', '4') ||
                         hdr.fourcc == fcc('D', 'X', 'T', '5'));
    VkFormat vk_fmt = VK_FORMAT_R8G8B8A8_UNORM;
    bool use_hw_bc = false;
    if (is_dxt && allow_hw_bc) {
        use_hw_bc = true;
        if (hdr.fourcc == fcc('D', 'X', 'T', '1')) vk_fmt = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
        else if (hdr.fourcc == fcc('D', 'X', 'T', '2') || hdr.fourcc == fcc('D', 'X', 'T', '3')) vk_fmt = VK_FORMAT_BC2_UNORM_BLOCK;
        else vk_fmt = VK_FORMAT_BC3_UNORM_BLOCK;
    }

    VkImageCreateInfo ici{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType = VK_IMAGE_TYPE_3D;
    ici.format = vk_fmt;
    ici.extent = {hdr.width, hdr.height, hdr.depth};
    ici.mipLevels = hdr.mips;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vk.create_image(dev, &ici, nullptr, &out_tex.image) != VK_SUCCESS) return false;

    VkMemoryRequirements mr{};
    vk.get_image_mem_reqs(dev, out_tex.image, &mr);
    uint32_t mt = find_mem(vk, phys, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) return false;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = mt;
    if (vk.alloc_memory(dev, &ai, nullptr, &out_tex.mem) != VK_SUCCESS) return false;
    vk.bind_image_mem(dev, out_tex.image, out_tex.mem, 0);

    std::vector<uint8_t> staging;
    std::vector<VkBufferImageCopy> regions;
    regions.reserve(hdr.mips);
    size_t src_off = hdr.data_offset;
    uint32_t mw = hdr.width, mh = hdr.height, md = hdr.depth;

    for (uint32_t mip = 0; mip < hdr.mips; ++mip) {
        VkBufferImageCopy r{};
        r.bufferOffset = staging.size();
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, mip, 0, 1};
        r.imageExtent = {mw, mh, md};

        if (is_dxt) {
            const uint32_t bb = (hdr.fourcc == fcc('D', 'X', 'T', '1')) ? 8u : 16u;
            const size_t slice_src = size_t((mw + 3u) / 4u) * size_t((mh + 3u) / 4u) * bb;
            const size_t level_src = slice_src * md;
            if (src_off + level_src > dds_size) break;
            if (use_hw_bc) {
                staging.insert(staging.end(), dds_bytes + src_off, dds_bytes + src_off + level_src);
            } else {
                const size_t dst_slice = size_t(mw) * mh * 4u;
                const size_t base = staging.size();
                staging.resize(base + dst_slice * md);
                for (uint32_t z = 0; z < md; ++z) {
                    decode_dxt_rgba8(hdr.fourcc, mw, mh,
                                     dds_bytes + src_off + z * slice_src, slice_src,
                                     staging.data() + base + z * dst_slice, size_t(mw) * 4u);
                }
            }
            src_off += level_src;
        } else {
            const size_t level_bytes = size_t(mw) * mh * md * 4u;
            if (src_off + level_bytes > dds_size) break;
            staging.insert(staging.end(), dds_bytes + src_off, dds_bytes + src_off + level_bytes);
            src_off += level_bytes;
        }
        regions.push_back(r);
        mw = std::max(1u, mw >> 1);
        mh = std::max(1u, mh >> 1);
        md = std::max(1u, md >> 1);
    }

    if (regions.empty() ||
        !run_oneshot_copy(vk, phys, dev, cmd_pool, queue,
                          staging.data(), staging.size(),
                          out_tex.image, regions.data(), static_cast<uint32_t>(regions.size()),
                          hdr.mips, 1)) {
        return false;
    }

    VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image = out_tex.image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_3D;
    vci.format = vk_fmt;
    vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, hdr.mips, 0, 1};
    if (vk.create_image_view(dev, &vci, nullptr, &out_tex.view) != VK_SUCCESS) return false;

    out_tex.format = vk_fmt;
    out_tex.width = hdr.width;
    out_tex.height = hdr.height;
    out_tex.depth = hdr.depth;
    out_tex.mips = hdr.mips;
    out_tex.layers = 1;
    out_tex.is_volume = true;
    return true;
}

} // namespace ps_vk
