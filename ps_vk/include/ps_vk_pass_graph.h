#pragma once
/*
 * ps_vk_pass_graph.h — Declarative TBDR Frame-Graph reflecting manifest.json render_passes.
 *
 * Key Phase 1 architectural contracts:
 *   - prepass_opt=0/1: #07 (2400x1080 R32F+D24S8) skipped when =1; PrepSmokeBuffers reads #08 main_d24s8 (600x270).
 *   - Merged #08 + #12 (subpass continuation keeping scene_color + main_d24s8 on tile).
 *   - Merged #17 + #18 (post-FX/UI + native Touch/FPS overlay directly into swapchain, zero StateBlock).
 *   - cubeRT 6/6 faces preserved (optional VK_KHR_multiview viewMask=0x3F).
 *   - Phase 2-3 slot for #13 (PS_5923652b3203 13-tap texld_pp -> bilinear/compute float16_t).
 *   - Strict narrow barriers: ZERO 0->0 self-dependencies, ZERO ALL_COMMANDS_BIT, always STENCIL_BIT on DS.
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <vector>

#include "ps_vk.h"
#include "ps_vk_loader.h"

namespace ps_vk {

enum class PassId : uint8_t {
    ShadowLispsm = 0,       /* #00: 1600x1600 (sh_res=2) or 2048x2048 (sh_res=3) R32F + D24S8 */
    CubeEnv0,               /* #01..#06: 256x256 BGRA8 + D24S8 (all 6 faces kept!) */
    CubeEnv1,
    CubeEnv2,
    CubeEnv3,
    CubeEnv4,
    CubeEnv5,
    DepthPrepassR32f,       /* #07: 2400x1080 R32F + D24S8 (skipped when prepass_opt=1) */
    SceneMain,              /* #08: 2400x1080 BGRA8 + main_d24s8 */
    SceneOverlayPre,        /* #09..#12: merges into #08 subpass 1 when vk_merge_08_12=1 */
    BloomDownscale13,       /* #13: 1200x540 (PS_5923652b3203; Phase 2-3 bilinear/compute fp16 slot) */
    BloomBlurPyramid,       /* #14..#16: 600x270 */
    PostFxAndUi,            /* #17: 2400x1080 */
    PresentSwapchain,       /* #18: merges with #17 + native Touch/FPS overlay when vk_merge_17_18=1 */
    Count
};

enum class AttachmentId : uint8_t {
    ShadowR32f = 0,
    ShadowDs,
    CubeRt,
    CubeDs,
    SceneR32f,
    SceneDs,
    SceneColor,
    MainDs,
    SceneHalf,
    BloomA,
    BloomB,
    FinalColor,
    SwapchainColor,
    Count
};

struct PassAttachmentSpec {
    AttachmentId          id;
    VkFormat              format;
    VkAttachmentLoadOp    load_op;
    VkAttachmentStoreOp   store_color_or_depth;
    VkAttachmentStoreOp   store_stencil;
    VkImageLayout         initial_layout;
    VkImageLayout         final_layout;
    bool                  is_depth_stencil;
};

struct BarrierSpec {
    AttachmentId          att;
    VkPipelineStageFlags  src_stage;
    VkPipelineStageFlags  dst_stage;
    VkAccessFlags         src_access;
    VkAccessFlags         dst_access;
    VkImageLayout         old_layout;
    VkImageLayout         new_layout;
    VkImageAspectFlags    aspect_mask; /* MUST include STENCIL_BIT for D24S8/D32S8 */
};

struct PassNode {
    PassId                           id;
    const char*                      name;
    uint32_t                         width;
    uint32_t                         height;
    uint32_t                         layers;
    uint32_t                         subpass_count;
    uint32_t                         multiview_mask; /* 0 or 0x3F for cubeRT */
    bool                             enabled;
    bool                             merged_into_prev;
    bool                             uses_compute_bloom_slot; /* Phase 2-3 #13 hook */
    bool                             smoke_reads_main_d24s8;  /* prepass_opt=1 */
    std::vector<PassAttachmentSpec>  attachments;
    std::vector<BarrierSpec>         entry_barriers;
};

class FrameGraph {
public:
    void build(const PsVkConfig& cfg,
               uint32_t screen_w,
               uint32_t screen_h,
               VkFormat ds_format,
               VkFormat swap_format,
               bool can_multiview);

    const std::vector<PassNode>& nodes() const { return nodes_; }
    uint32_t active_pass_count() const { return active_passes_; }
    uint32_t barrier_count() const { return total_barriers_; }
    bool     prepass_07_skipped() const { return prepass_07_skipped_; }
    bool     multiview_cube_active() const { return multiview_cube_active_; }
    bool     validate_invariants() const; /* enforces no 0->0, no ALL_COMMANDS_BIT, STENCIL_BIT */

    /* Helper creating VkRenderPass honoring exact loadOp/storeOp and optional viewMask */
    static VkRenderPass create_render_pass(const VkFuncs& vk,
                                           VkDevice dev,
                                           const PassNode& node);

    /* Emits narrow VkImageMemoryBarrier for a validated BarrierSpec */
    static void emit_barrier(const VkFuncs& vk,
                             VkCommandBuffer cmd,
                             VkImage img,
                             const BarrierSpec& b,
                             uint32_t layer_count = 1);

private:
    std::vector<PassNode> nodes_;
    uint32_t active_passes_ = 0;
    uint32_t total_barriers_ = 0;
    bool     prepass_07_skipped_ = false;
    bool     multiview_cube_active_ = false;
};

} // namespace ps_vk
