#pragma once
/*
 * ps_vk_overlay.h — Native Touch Atlas (640x256, 5x2 icons, alpha*2 state=0)
 * and FPS overlay rendered inside merged #17+#18 swapchain pass with ZERO StateBlock.
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <vector>

#include "ps_vk_ring.h"

namespace ps_vk {

struct OverlayVertex {
    float x, y;
    float u, v;
    uint32_t abgr;
};

struct TouchIconSpec {
    uint8_t cell_x;  /* 0..4 */
    uint8_t cell_y;  /* 0..1 */
    float   px, py;
    float   pw, ph;
    uint8_t alpha;   /* state=0 applies alpha*2 clamped to 255 */
    uint8_t state;
};

class NativeOverlay {
public:
    static constexpr uint32_t kAtlasWidth  = 640;
    static constexpr uint32_t kAtlasHeight = 256;
    static constexpr uint32_t kAtlasCols   = 5;
    static constexpr uint32_t kAtlasRows   = 2;

    void set_icons(const std::vector<TouchIconSpec>& icons);

    /* Builds quad vertices directly in the per-frame RingArena (no D3D9 Get/StateBlock!) */
    uint32_t build_frame_quads(RingArena& ring,
                               uint32_t screen_w,
                               uint32_t screen_h,
                               uint32_t fps_value,
                               RingAllocation& out_vb);

    uint32_t last_quad_count() const { return last_quads_; }

private:
    std::vector<TouchIconSpec> icons_;
    uint32_t last_quads_ = 0;
};

} // namespace ps_vk
