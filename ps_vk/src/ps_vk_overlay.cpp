#include "ps_vk_overlay.h"

#include <algorithm>
#include <cstring>

namespace ps_vk {

void NativeOverlay::set_icons(const std::vector<TouchIconSpec>& icons) {
    icons_ = icons;
}

uint32_t NativeOverlay::build_frame_quads(RingArena& ring,
                                          uint32_t screen_w,
                                          uint32_t screen_h,
                                          uint32_t fps_value,
                                          RingAllocation& out_vb) {
    /* 1 quad per touch icon + up to 4 digit quads for FPS counter (0..9999) */
    uint32_t digits = 1;
    uint32_t tmp = fps_value;
    while (tmp >= 10 && digits < 4) { tmp /= 10; ++digits; }
    const uint32_t total_quads = static_cast<uint32_t>(icons_.size()) + digits;
    if (total_quads == 0 || screen_w == 0 || screen_h == 0) {
        last_quads_ = 0;
        out_vb = {};
        return 0;
    }

    const uint32_t bytes = total_quads * 6u * static_cast<uint32_t>(sizeof(OverlayVertex));
    out_vb = ring.alloc_vb_ib(bytes, 16);
    if (!out_vb.ptr) {
        last_quads_ = 0;
        return 0;
    }

    auto* v = reinterpret_cast<OverlayVertex*>(out_vb.ptr);
    const float inv_w = 2.0f / static_cast<float>(screen_w);
    const float inv_h = 2.0f / static_cast<float>(screen_h);
    const float du = 1.0f / static_cast<float>(kAtlasCols);
    const float dv = 1.0f / static_cast<float>(kAtlasRows);

    auto emit_quad = [&](float x0, float y0, float x1, float y1,
                         float u0, float v0, float u1, float v1, uint32_t abgr) {
        const float nx0 = x0 * inv_w - 1.0f;
        const float nx1 = x1 * inv_w - 1.0f;
        const float ny0 = y0 * inv_h - 1.0f;
        const float ny1 = y1 * inv_h - 1.0f;
        v[0] = {nx0, ny0, u0, v0, abgr};
        v[1] = {nx1, ny0, u1, v0, abgr};
        v[2] = {nx1, ny1, u1, v1, abgr};
        v[3] = {nx0, ny0, u0, v0, abgr};
        v[4] = {nx1, ny1, u1, v1, abgr};
        v[5] = {nx0, ny1, u0, v1, abgr};
        v += 6;
    };

    for (const auto& ic : icons_) {
        /* Preserve alpha*2 brightness parity when state == 0 */
        const uint32_t a = (ic.state == 0)
                               ? std::min<uint32_t>(static_cast<uint32_t>(ic.alpha) * 2u, 255u)
                               : static_cast<uint32_t>(ic.alpha);
        const uint32_t abgr = (a << 24) | 0x00FFFFFFu;
        const float u0 = static_cast<float>(ic.cell_x) * du;
        const float v0 = static_cast<float>(ic.cell_y) * dv;
        emit_quad(ic.px, ic.py, ic.px + ic.pw, ic.py + ic.ph, u0, v0, u0 + du, v0 + dv, abgr);
    }

    /* Emit top-right FPS digit placeholders (sampled from 5x7 font strip in Phase 2) */
    const float gw = 20.0f;
    const float gh = 30.0f;
    float x = static_cast<float>(screen_w) - 18.0f - gw;
    uint32_t val = fps_value;
    for (uint32_t i = 0; i < digits; ++i) {
        const uint32_t d = val % 10;
        val /= 10;
        const float u0 = static_cast<float>(d) * 0.1f;
        emit_quad(x, 16.0f, x + gw, 16.0f + gh, u0, 0.0f, u0 + 0.1f, 1.0f, 0xFF00FF66u);
        x -= (gw + 4.0f);
    }

    last_quads_ = total_quads;
    return total_quads * 6u;
}

} // namespace ps_vk
