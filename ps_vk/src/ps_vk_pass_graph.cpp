#include "ps_vk_pass_graph.h"

#include <android/log.h>

namespace ps_vk {

static inline VkImageAspectFlags ds_aspect(VkFormat fmt) {
    if (fmt == VK_FORMAT_D24_UNORM_S8_UINT ||
        fmt == VK_FORMAT_D32_SFLOAT_S8_UINT ||
        fmt == VK_FORMAT_D16_UNORM_S8_UINT) {
        return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    }
    return VK_IMAGE_ASPECT_DEPTH_BIT;
}

void FrameGraph::build(const PsVkConfig& cfg,
                       uint32_t screen_w,
                       uint32_t screen_h,
                       VkFormat ds_format,
                       VkFormat swap_format,
                       bool can_multiview) {
    nodes_.clear();
    nodes_.reserve(static_cast<size_t>(PassId::Count));
    active_passes_ = 0;
    total_barriers_ = 0;

    const uint32_t sh_ext = ps_vk_shadow_res(cfg.sh_res);
    const VkImageAspectFlags kDsAsp = ds_aspect(ds_format);
    const bool use_mv = can_multiview && (cfg.vk_multiview_cube != 0);
    const bool skip_07 = (cfg.prepass_opt != 0);
    const bool merge_08_12 = (cfg.vk_merge_08_12 != 0);
    const bool merge_17_18 = (cfg.vk_merge_17_18 != 0);
    const bool compute_bloom = (cfg.vk_bloom_opt != 0);

    prepass_07_skipped_ = skip_07;
    multiview_cube_active_ = use_mv;

    /* #00 Shadow LiSPSM (1600x1600 sh_res=2 or 2048x2048 sh_res=3, raw R32F + POINT sh_lin=0) */
    {
        PassNode n{};
        n.id = PassId::ShadowLispsm;
        n.name = "shadow_lispsm";
        n.width = sh_ext;
        n.height = sh_ext;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = true;
        n.attachments = {
            {AttachmentId::ShadowR32f, VK_FORMAT_R32_SFLOAT, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
            {AttachmentId::ShadowDs, ds_format, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true},
        };
        nodes_.push_back(std::move(n));
    }

    /* #01..#06 Cube Env (all 6 faces 256x256 preserved! Optional VK_KHR_multiview 0x3F) */
    for (uint32_t f = 0; f < 6; ++f) {
        PassNode n{};
        n.id = static_cast<PassId>(static_cast<uint8_t>(PassId::CubeEnv0) + f);
        n.name = (f == 0 && use_mv) ? "cube_env_multiview_6" : "cube_env_face";
        n.width = 256;
        n.height = 256;
        n.layers = (f == 0 && use_mv) ? 6 : 1;
        n.subpass_count = 1;
        n.multiview_mask = (f == 0 && use_mv) ? 0x3Fu : 0u;
        n.enabled = use_mv ? (f == 0) : true;
        n.attachments = {
            {AttachmentId::CubeRt, VK_FORMAT_B8G8R8A8_UNORM, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
            {AttachmentId::CubeDs, ds_format, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true},
        };
        nodes_.push_back(std::move(n));
    }

    /* #07 Depth Prepass R32F (8.65ms wasted when prepass_opt=1! Skipped cleanly on prepass_opt=1) */
    {
        PassNode n{};
        n.id = PassId::DepthPrepassR32f;
        n.name = "depth_prepass_r32f";
        n.width = screen_w;
        n.height = screen_h;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = !skip_07;
        n.attachments = {
            {AttachmentId::SceneR32f, VK_FORMAT_R32_SFLOAT, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
            {AttachmentId::SceneDs, ds_format, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true},
        };
        nodes_.push_back(std::move(n));
    }

    /* #08 Scene Main (+ merged #09..#12 subpass 1 when vk_merge_08_12=1) */
    {
        PassNode n{};
        n.id = PassId::SceneMain;
        n.name = merge_08_12 ? "scene_main_merged_08_12" : "scene_main";
        n.width = screen_w;
        n.height = screen_h;
        n.layers = 1;
        n.subpass_count = merge_08_12 ? 2 : 1;
        n.enabled = true;
        n.smoke_reads_main_d24s8 = skip_07;
        n.attachments = {
            {AttachmentId::SceneColor, VK_FORMAT_B8G8R8A8_UNORM, VK_ATTACHMENT_LOAD_OP_CLEAR,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
            {AttachmentId::MainDs, ds_format, VK_ATTACHMENT_LOAD_OP_CLEAR,
             skip_07 ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_STORE,
             skip_07 ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED,
             skip_07 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                     : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
             true},
        };
        n.entry_barriers = {
            {AttachmentId::ShadowR32f,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT,
             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             VK_IMAGE_ASPECT_COLOR_BIT},
        };
        nodes_.push_back(std::move(n));
    }

    /* #09..#12 Smoke/Scene Overlay Pre (PrepSmokeBuffers 600x270 reads #08 main_d24s8 if prepass_opt=1) */
    {
        PassNode n{};
        n.id = PassId::SceneOverlayPre;
        n.name = "scene_overlay_pre_smoke";
        n.width = skip_07 ? (screen_w / 4) : screen_w;
        n.height = skip_07 ? (screen_h / 4) : screen_h;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = !merge_08_12;
        n.merged_into_prev = merge_08_12;
        n.smoke_reads_main_d24s8 = skip_07;
        if (skip_07) {
            n.entry_barriers.push_back({
                AttachmentId::MainDs,
                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_ACCESS_SHADER_READ_BIT,
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
                kDsAsp
            });
        }
        nodes_.push_back(std::move(n));
    }

    /* #13 Bloom Downscale (1200x540, PS_5923652b3203: 13 texld_pp -> Phase 2-3 bilinear/compute fp16 slot) */
    {
        PassNode n{};
        n.id = PassId::BloomDownscale13;
        n.name = compute_bloom ? "bloom_downscale_13_compute_fp16" : "bloom_downscale_13_ref";
        n.width = screen_w / 2;
        n.height = screen_h / 2;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = true;
        n.uses_compute_bloom_slot = compute_bloom;
        n.attachments = {
            {AttachmentId::SceneHalf, VK_FORMAT_B8G8R8A8_UNORM, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
        };
        nodes_.push_back(std::move(n));
    }

    /* #14..#16 Bloom Blur Pyramid (600x270) */
    {
        PassNode n{};
        n.id = PassId::BloomBlurPyramid;
        n.name = "bloom_blur_pyramid";
        n.width = screen_w / 4;
        n.height = screen_h / 4;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = true;
        n.attachments = {
            {AttachmentId::BloomB, VK_FORMAT_B8G8R8A8_UNORM, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
             VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false},
        };
        nodes_.push_back(std::move(n));
    }

    /* #17 Post FX & UI (merged directly into #18 swapchain + native Touch/FPS overlay when vk_merge_17_18=1) */
    {
        PassNode n{};
        n.id = PassId::PostFxAndUi;
        n.name = merge_17_18 ? "post_fx_ui_swapchain_merged" : "post_fx_and_ui";
        n.width = screen_w;
        n.height = screen_h;
        n.layers = 1;
        n.subpass_count = merge_17_18 ? 2 : 1;
        n.enabled = true;
        n.attachments = {
            {merge_17_18 ? AttachmentId::SwapchainColor : AttachmentId::FinalColor,
             merge_17_18 ? swap_format : VK_FORMAT_B8G8R8A8_UNORM,
             VK_ATTACHMENT_LOAD_OP_DONT_CARE,
             VK_ATTACHMENT_STORE_OP_STORE,
             VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED,
             merge_17_18 ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             false},
            {AttachmentId::MainDs, ds_format,
             VK_ATTACHMENT_LOAD_OP_LOAD,
             VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_ATTACHMENT_STORE_OP_DONT_CARE,
             skip_07 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                     : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
             VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
             true},
        };
        nodes_.push_back(std::move(n));
    }

    /* #18 Present Swapchain (skipped as separate pass when merged into #17) */
    {
        PassNode n{};
        n.id = PassId::PresentSwapchain;
        n.name = "present_swapchain_overlay";
        n.width = screen_w;
        n.height = screen_h;
        n.layers = 1;
        n.subpass_count = 1;
        n.enabled = !merge_17_18;
        n.merged_into_prev = merge_17_18;
        n.attachments = {
            {AttachmentId::SwapchainColor, swap_format,
             VK_ATTACHMENT_LOAD_OP_DONT_CARE,
             VK_ATTACHMENT_STORE_OP_STORE,
             VK_ATTACHMENT_STORE_OP_DONT_CARE,
             VK_IMAGE_LAYOUT_UNDEFINED,
             VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
             false},
        };
        nodes_.push_back(std::move(n));
    }

    for (const auto& n : nodes_) {
        if (n.enabled) {
            ++active_passes_;
            total_barriers_ += static_cast<uint32_t>(n.entry_barriers.size());
        }
    }

    const bool ok = validate_invariants();
    __android_log_print(
        ANDROID_LOG_INFO, "ps_vk",
        "FG built active_passes=%u barriers=%u prepass_opt=%d skip_07=%d merge08_12=%d merge17_18=%d "
        "cube_mv=%d bloom_opt=%d valid=%d",
        active_passes_, total_barriers_, cfg.prepass_opt, int(skip_07),
        int(merge_08_12), int(merge_17_18), int(use_mv), int(compute_bloom), int(ok));
}

bool FrameGraph::validate_invariants() const {
    for (const auto& n : nodes_) {
        for (const auto& b : n.entry_barriers) {
            if (b.src_stage == VK_PIPELINE_STAGE_ALL_COMMANDS_BIT ||
                b.dst_stage == VK_PIPELINE_STAGE_ALL_COMMANDS_BIT) {
                return false;
            }
            if (b.att == AttachmentId::MainDs || b.att == AttachmentId::ShadowDs ||
                b.att == AttachmentId::CubeDs || b.att == AttachmentId::SceneDs) {
                if ((b.aspect_mask & VK_IMAGE_ASPECT_STENCIL_BIT) == 0) {
                    return false;
                }
            }
        }
    }
    return true;
}

VkRenderPass FrameGraph::create_render_pass(const VkFuncs& vk,
                                            VkDevice dev,
                                            const PassNode& node) {
    if (!node.enabled || node.attachments.empty()) return VK_NULL_HANDLE;

    std::vector<VkAttachmentDescription> descs;
    std::vector<VkAttachmentReference> color_refs;
    VkAttachmentReference ds_ref{};
    bool has_ds = false;

    descs.reserve(node.attachments.size());
    for (uint32_t i = 0; i < node.attachments.size(); ++i) {
        const auto& a = node.attachments[i];
        VkAttachmentDescription d{};
        d.format         = a.format;
        d.samples        = VK_SAMPLE_COUNT_1_BIT;
        d.loadOp         = a.load_op;
        d.storeOp        = a.store_color_or_depth;
        d.stencilLoadOp  = a.is_depth_stencil ? a.load_op : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        d.stencilStoreOp = a.is_depth_stencil ? a.store_stencil : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        d.initialLayout  = a.initial_layout;
        d.finalLayout    = a.final_layout;
        descs.push_back(d);

        if (a.is_depth_stencil) {
            ds_ref = {i, (a.load_op == VK_ATTACHMENT_LOAD_OP_LOAD &&
                          a.initial_layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL)
                             ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                             : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
            has_ds = true;
        } else {
            color_refs.push_back({i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL});
        }
    }

    std::vector<VkSubpassDescription> subpasses(node.subpass_count);
    for (uint32_t s = 0; s < node.subpass_count; ++s) {
        subpasses[s].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpasses[s].colorAttachmentCount = static_cast<uint32_t>(color_refs.size());
        subpasses[s].pColorAttachments = color_refs.data();
        subpasses[s].pDepthStencilAttachment = (has_ds && s == 0) ? &ds_ref : nullptr;
    }

    /* Strictly NO 0->0 self-dependency and NO ALL_COMMANDS_BIT! */
    std::vector<VkSubpassDependency> deps;
    if (node.subpass_count > 1) {
        VkSubpassDependency dep{};
        dep.srcSubpass = 0;
        dep.dstSubpass = 1;
        dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                           VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                           VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dep.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                            VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dep.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
        deps.push_back(dep);
    }

    VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rpci.attachmentCount = static_cast<uint32_t>(descs.size());
    rpci.pAttachments    = descs.data();
    rpci.subpassCount    = static_cast<uint32_t>(subpasses.size());
    rpci.pSubpasses      = subpasses.data();
    rpci.dependencyCount = static_cast<uint32_t>(deps.size());
    rpci.pDependencies   = deps.empty() ? nullptr : deps.data();

    VkRenderPassMultiviewCreateInfo mvci{VK_STRUCTURE_TYPE_RENDER_PASS_MULTIVIEW_CREATE_INFO};
    uint32_t view_masks[2] = {node.multiview_mask, node.multiview_mask};
    uint32_t corr_masks[1] = {node.multiview_mask};
    if (node.multiview_mask != 0) {
        mvci.subpassCount = static_cast<uint32_t>(subpasses.size());
        mvci.pViewMasks = view_masks;
        mvci.correlationMaskCount = 1;
        mvci.pCorrelationMasks = corr_masks;
        rpci.pNext = &mvci;
    }

    VkRenderPass rp = VK_NULL_HANDLE;
    if (vk.create_render_pass(dev, &rpci, nullptr, &rp) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    return rp;
}

void FrameGraph::emit_barrier(const VkFuncs& vk,
                              VkCommandBuffer cmd,
                              VkImage img,
                              const BarrierSpec& b,
                              uint32_t layer_count) {
    VkImageMemoryBarrier bar{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    bar.srcAccessMask = b.src_access;
    bar.dstAccessMask = b.dst_access;
    bar.oldLayout     = b.old_layout;
    bar.newLayout     = b.new_layout;
    bar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bar.image = img;
    bar.subresourceRange.aspectMask = b.aspect_mask;
    bar.subresourceRange.baseMipLevel = 0;
    bar.subresourceRange.levelCount = 1;
    bar.subresourceRange.baseArrayLayer = 0;
    bar.subresourceRange.layerCount = layer_count;
    vk.cmd_pipeline_barrier(cmd, b.src_stage, b.dst_stage, 0, 0, nullptr, 0, nullptr, 1, &bar);
}

} // namespace ps_vk
