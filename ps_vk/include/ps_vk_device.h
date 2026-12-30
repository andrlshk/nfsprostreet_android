#pragma once
/*
 * ps_vk_device.h — Core Vulkan instance/device/swapchain/sync manager for ps_vk.
 * Preserves g_live_win 5s wait, gfx_prefs_tick(), ps_reg_set_res(), ps_get_rel_ar(),
 * max_frames_in_flight=3, and negative viewport height (VK_KHR_maintenance1).
 */

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <string>
#include <vector>

#include "ps_vk.h"
#include "ps_vk_alloc.h"
#include "ps_vk_caps.h"
#include "ps_vk_descriptors.h"
#include "ps_vk_fx.h"
#include "ps_vk_loader.h"
#include "ps_vk_overlay.h"
#include "ps_vk_pass_graph.h"
#include "ps_vk_pipeline.h"
#include "ps_vk_resources.h"
#include "ps_vk_ring.h"
#include "ps_vk_staging.h"

namespace ps_vk {

enum class PresentTransform : uint8_t {
    Identity  = 0,
    Rotate90  = 1,
    Rotate180 = 2,
    Rotate270 = 3,
};

inline PresentTransform present_transform_from_vk(VkSurfaceTransformFlagBitsKHR t) {
    switch (t) {
    case VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR:  return PresentTransform::Rotate90;
    case VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR: return PresentTransform::Rotate180;
    case VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR: return PresentTransform::Rotate270;
    default:                                      return PresentTransform::Identity;
    }
}

inline bool present_transform_swaps_extent(PresentTransform t) {
    return t == PresentTransform::Rotate90 || t == PresentTransform::Rotate270;
}

inline void present_transform_apply_ndc(PresentTransform t, float nx, float ny, float& rx, float& ry) {
    switch (t) {
    case PresentTransform::Rotate90:  rx = -ny; ry =  nx; break;
    case PresentTransform::Rotate180: rx = -nx; ry = -ny; break;
    case PresentTransform::Rotate270: rx =  ny; ry = -nx; break;
    default:                          rx =  nx; ry =  ny; break;
    }
}

struct FrameSyncSlot {
    VkCommandPool   cmd_pool       = VK_NULL_HANDLE;
    VkCommandBuffer cmd            = VK_NULL_HANDLE;
    VkSemaphore     sem_acquire    = VK_NULL_HANDLE;
    VkSemaphore     sem_render     = VK_NULL_HANDLE;
    VkFence         fence_inflight = VK_NULL_HANDLE;
    bool            fence_submitted = false;
    uint64_t        submit_serial  = 0;
};

class Device {
public:
    static constexpr uint32_t kMaxFrames = 3;

    explicit Device(const PsVkConfig& cfg, const PsVkCallbacks& cb);
    ~Device();

    bool set_shader_pack_dir(const char* path);
    bool set_asset_manager(AAssetManager* mgr, const char* asset_subdir);
    bool init(ANativeWindow* win, uint32_t w, uint32_t h);
    bool resize(ANativeWindow* win, uint32_t w, uint32_t h);
    void on_window_lost();
    bool on_window_created(ANativeWindow* win, uint32_t w, uint32_t h);
    bool recreate_swapchain(uint32_t w, uint32_t h);
    void shutdown();

    void set_log_fn(void (*fn)(const char*)) { log_fn_ = fn; }
    void set_swapchain_invalidate_cb(void (*fn)()) { swap_invalidate_cb_ = fn; }
    bool is_surface_lost() const { return surface_lost_; }
    bool is_device_lost() const { return device_lost_; }
    bool note_vk_result(const char* stage, VkResult res, const char* extra = nullptr);

    bool begin_frame();
    bool end_frame_present(uint32_t fps_value);

    void fill_stats(PsVkStats* out) const;
    FxRuntime& fx() { return fx_; }
    const FxRuntime& fx() const { return fx_; }
    ResourceManager& resources() { return res_; }
    const ResourceManager& resources() const { return res_; }
    MemoryAllocator& alloc() { return alloc_; }
    const MemoryAllocator& alloc() const { return alloc_; }
    DescriptorSystem& descriptors() { return desc_; }
    PipelineCache& pipelines() { return pipes_; }
    RingArena& ring() { return ring_; }
    FrameGraph& graph() { return graph_; }
    ImageLayoutTracker& layouts() { return layouts_; }
    const ImageLayoutTracker& layouts() const { return layouts_; }
    const VkFuncs& vk() const { return vk_; }
    const DeviceCaps& caps() const { return caps_; }
    const PsVkConfig& config() const { return cfg_; }
    VkPhysicalDevice phys() const { return phys_; }
    VkDevice device() const { return device_; }
    VkQueue queue() const { return queue_; }
    uint32_t queue_family() const { return q_family_; }
    uint64_t active_frame_serial() const { return submit_serial_ + 1ull; }
    const char* pipe_cache_path() const { return pipe_cache_path_.c_str(); }
    const char* pipe_manifest_path() const { return pipe_manifest_path_.c_str(); }
    VkCommandPool active_cmd_pool() const { return frames_[frame_slot_].cmd_pool; }
    VkCommandBuffer active_cmd() const { return frames_[frame_slot_].cmd; }
    VkImage active_swap_image() const { return swap_images_.empty() ? VK_NULL_HANDLE : swap_images_[swap_img_idx_]; }
    VkImageView active_swap_view() const { return swap_views_.empty() ? VK_NULL_HANDLE : swap_views_[swap_img_idx_]; }
    uint32_t swap_image_index() const { return swap_img_idx_; }
    VkFormat swap_format() const { return swap_fmt_; }
    VkExtent2D swap_extent() const { return swap_ext_; }
    VkExtent2D logical_extent() const { return logical_ext_; }
    PresentTransform swap_transform() const { return swap_transform_; }
    uint32_t frame_slot() const { return frame_slot_; }
    VkQueryPool ts_pool() const { return ts_pool_; }
    uint32_t swap_pre_transform() const { return swap_pre_t_; }
    uint32_t swap_cur_transform() const { return swap_cur_t_; }
    uint64_t last_fence_us() const { return last_fence_us_; }
    uint64_t last_acq_us() const { return last_acq_us_; }
    uint64_t last_sub_us() const { return last_sub_us_; }
    uint64_t last_pres_us() const { return last_pres_us_; }
    bool is_initialized() const { return initialized_; }
    bool is_in_frame() const { return in_frame_; }
    NativeDrawState& draw_state() { return draw_state_; }
    void set_config(const PsVkConfig& cfg) { cfg_ = cfg; cfg_.sh_lin = 0; }
    void end_cmd_flush_for_present(bool submit_only = false);

    /* D3D9 NDC Y-up parity via VK_KHR_maintenance1 negative viewport height */
    static VkViewport make_d3d9_viewport(float x, float y, float w, float h,
                                         float min_z = 0.0f, float max_z = 1.0f);

private:
    bool wait_for_live_window(ANativeWindow* win) const;
    bool create_instance();
    bool pick_physical_and_create_device(VkSurfaceKHR surface);
    bool create_swapchain(uint32_t w, uint32_t h);
    void destroy_swapchain();
    bool create_frame_sync();
    void destroy_frame_sync();
    void recreate_acquire_semaphore(FrameSyncSlot& fs);
    void log_sync(const char* stage, VkResult res, const char* extra = nullptr) const;
    bool create_optional_ts_pool();

    PsVkConfig     cfg_{};
    PsVkCallbacks  cb_{};
    VkFuncs        vk_{};
    DeviceCaps     caps_{};
    MemoryAllocator alloc_{};
    RingArena      ring_{};
    FrameGraph       graph_{};
    ImageLayoutTracker layouts_{};
    ResourceManager  res_{};
    DescriptorSystem desc_{};
    PipelineCache    pipes_{};
    FxRuntime        fx_{};
    NativeDrawState  draw_state_{};
    NativeOverlay    overlay_{};

    VkInstance       instance_  = VK_NULL_HANDLE;
    VkPhysicalDevice phys_      = VK_NULL_HANDLE;
    VkDevice         device_    = VK_NULL_HANDLE;
    VkQueue          queue_     = VK_NULL_HANDLE;
    uint32_t         swap_pre_t_ = 0;
    uint32_t         swap_cur_t_ = 0;
    uint64_t         last_fence_us_ = 0;
    uint64_t         last_acq_us_   = 0;
    uint64_t         last_sub_us_   = 0;
    uint64_t         last_pres_us_  = 0;
    uint32_t         q_family_  = 0;
    VkSurfaceKHR     surface_   = VK_NULL_HANDLE;
    VkSwapchainKHR   swapchain_ = VK_NULL_HANDLE;
    VkFormat         swap_fmt_  = VK_FORMAT_R8G8B8A8_UNORM;
    VkExtent2D       swap_ext_  = {};
    VkExtent2D       logical_ext_ = {2400u, 1080u};
    uint32_t         req_w_     = 2400u;
    uint32_t         req_h_     = 1080u;
    PresentTransform swap_transform_ = PresentTransform::Identity;
    std::vector<VkImage>     swap_images_;
    std::vector<VkImageView> swap_views_;
    std::vector<VkSemaphore> swap_render_sems_;

    VkQueryPool    ts_pool_     = VK_NULL_HANDLE; /* only created if cfg_.pass_ts != 0 (2 queries/pass) */
    FrameSyncSlot  frames_[kMaxFrames]{};
    uint32_t       frame_count_ = kMaxFrames;
    uint32_t       frame_slot_  = 0;
    uint32_t       swap_img_idx_ = 0;
    uint64_t       frame_index_ = 0;
    uint64_t       submit_serial_ = 0;
    uint64_t       last_completed_serial_ = 0;
    VkResult       last_result_ = VK_SUCCESS;
    std::string    pipe_cache_path_    = "/sdcard/nfsps/ps_vk_pipeline.cache";
    std::string    pipe_manifest_path_ = "/sdcard/nfsps/ps_vk_pipe_keys.bin";
    std::string    shader_pack_dir_;
    AAssetManager* asset_mgr_   = nullptr;
    std::string    asset_subdir_ = "ps_vk";
    bool           initialized_ = false;
    bool           in_frame_    = false;
    bool           surface_lost_ = false;
    bool           device_lost_ = false;
    ANativeWindow* last_win_    = nullptr;
    void           (*log_fn_)(const char*) = nullptr;
    void           (*swap_invalidate_cb_)() = nullptr;
};

} // namespace ps_vk
