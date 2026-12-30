#include "ps_vk_device.h"

#include <android/log.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

namespace ps_vk {

Device::Device(const PsVkConfig& cfg, const PsVkCallbacks& cb)
    : cfg_(cfg), cb_(cb) {
    /* Policy lock: sh_lin MUST stay 0 (manual 5-tap binary PCF on raw R32F) */
    cfg_.sh_lin = 0;
    if (cfg_.sh_res < 2) cfg_.sh_res = 2;
    frame_count_ = static_cast<uint32_t>(std::clamp(cfg_.max_frames_in_flight, 1, 3));
}

Device::~Device() {
    shutdown();
}

bool Device::set_shader_pack_dir(const char* path) {
    if (!path || !*path) return false;
    shader_pack_dir_ = path;
    if (initialized_) {
        res_.set_shader_pack_dir(shader_pack_dir_, caps_.use_bindless, caps_.use_fp16);
        res_.load_shader_index();
    }
    return true;
}

bool Device::set_asset_manager(AAssetManager* mgr, const char* asset_subdir) {
    asset_mgr_ = mgr;
    if (asset_subdir && *asset_subdir) asset_subdir_ = asset_subdir;
    if (initialized_) {
        res_.set_asset_manager(asset_mgr_, asset_subdir_, caps_.use_bindless, caps_.use_fp16);
        res_.load_shader_index();
    }
    return true;
}

VkViewport Device::make_d3d9_viewport(float x, float y, float w, float h,
                                      float min_z, float max_z) {
    /* VK_KHR_maintenance1 negative viewport height preserves D3D9 NDC Y-up & winding */
    VkViewport vp{};
    vp.x        = x;
    vp.y        = y + h;
    vp.width    = w;
    vp.height   = -h;
    vp.minDepth = min_z;
    vp.maxDepth = max_z;
    return vp;
}

bool Device::wait_for_live_window(ANativeWindow* win) const {
    if (win) return true;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(std::max(0, cfg_.win_wait_ms));
    while (std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return false;
}

static VKAPI_ATTR VkBool32 VKAPI_CALL vvl_debug_cb(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT /*type*/,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void* /*user*/) {
    static uint32_t s_cnt = 0;
    if (++s_cnt > 120u) return VK_FALSE;
    const int prio = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
                         ? ANDROID_LOG_ERROR
                         : ANDROID_LOG_WARN;
    __android_log_print(prio, "ps_vk_vvl", "[%u] %s", s_cnt,
                        (data && data->pMessage) ? data->pMessage : "(null)");
    return VK_FALSE;
}

bool Device::create_instance() {
    uint32_t api = VK_API_VERSION_1_1;
    if (vk_.enum_inst_version) {
        uint32_t drv_api = 0;
        if (vk_.enum_inst_version(&drv_api) == VK_SUCCESS && drv_api >= VK_API_VERSION_1_3) {
            api = VK_API_VERSION_1_3;
        } else if (drv_api >= VK_API_VERSION_1_2) {
            api = VK_API_VERSION_1_2;
        }
    }

    const char* inst_exts[3] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
    };
    const char* layers[1] = { "VK_LAYER_KHRONOS_validation" };
    VkDebugUtilsMessengerCreateInfoEXT dmci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    dmci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    dmci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    dmci.pfnUserCallback = vvl_debug_cb;

    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "NFSPS_ps_vk";
    app.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    app.pEngineName = "ps_vk";
    app.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    app.apiVersion = api;

    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    if (cfg_.vk_vvl != 0) {
        ici.pNext = &dmci;
        ici.enabledExtensionCount = 3;
        ici.ppEnabledExtensionNames = inst_exts;
        ici.enabledLayerCount = 1;
        ici.ppEnabledLayerNames = layers;
        __android_log_print(ANDROID_LOG_INFO, "ps_vk_vvl", "Requesting VK_LAYER_KHRONOS_validation");
    } else {
        ici.enabledExtensionCount = 2;
        ici.ppEnabledExtensionNames = inst_exts;
    }

    last_result_ = vk_.create_instance(&ici, nullptr, &instance_);
    if (last_result_ != VK_SUCCESS && cfg_.vk_vvl != 0) {
        __android_log_print(ANDROID_LOG_WARN, "ps_vk_vvl",
                            "vkCreateInstance with VVL failed (%d), retrying without VVL", int(last_result_));
        ici.pNext = nullptr;
        ici.enabledExtensionCount = 2;
        ici.enabledLayerCount = 0;
        ici.ppEnabledLayerNames = nullptr;
        last_result_ = vk_.create_instance(&ici, nullptr, &instance_);
    }
    if (last_result_ != VK_SUCCESS) return false;
    return vk_.load_instance(instance_);
}

bool Device::pick_physical_and_create_device(VkSurfaceKHR surface) {
    uint32_t count = 0;
    vk_.enum_phys_devices(instance_, &count, nullptr);
    if (count == 0) return false;
    std::vector<VkPhysicalDevice> phys_list(count);
    vk_.enum_phys_devices(instance_, &count, phys_list.data());

    phys_ = phys_list[0];
    uint32_t qcnt = 0;
    vk_.get_phys_queue_props(phys_, &qcnt, nullptr);
    std::vector<VkQueueFamilyProperties> qprops(qcnt);
    vk_.get_phys_queue_props(phys_, &qcnt, qprops.data());

    bool found_q = false;
    for (uint32_t i = 0; i < qcnt; ++i) {
        VkBool32 present = VK_FALSE;
        vk_.get_surface_support(phys_, i, surface, &present);
        if ((qprops[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
            q_family_ = i;
            found_q = true;
            break;
        }
    }
    if (!found_q) return false;

    caps_.probe(vk_, phys_, cfg_);
    caps_.log_summary();

    const float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = q_family_;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;

    VkPhysicalDeviceFeatures feats{};
    if (caps_.use_bc_textures) feats.textureCompressionBC = VK_TRUE;
    if (caps_.feat_sampler_anisotropy) feats.samplerAnisotropy = VK_TRUE;

    VkPhysicalDeviceDescriptorIndexingFeatures di{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES};
    VkPhysicalDeviceShaderFloat16Int8Features f16{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
    VkPhysicalDeviceMultiviewFeatures mv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES};

    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = static_cast<uint32_t>(caps_.enabled_extensions.size());
    dci.ppEnabledExtensionNames = caps_.enabled_extensions.data();
    dci.pEnabledFeatures = &feats;

    void** tail = const_cast<void**>(&dci.pNext);
    if (caps_.use_bindless) {
        di.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
        di.descriptorBindingPartiallyBound = VK_TRUE;
        di.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
        if (caps_.feat_desc_idx_update_unused_pending) {
            di.descriptorBindingUpdateUnusedWhilePending = VK_TRUE;
        }
        if (caps_.feat_runtime_descriptor_array) {
            di.runtimeDescriptorArray = VK_TRUE;
        }
        *tail = &di;
        tail = &di.pNext;
    }
    if (caps_.use_fp16) {
        f16.shaderFloat16 = VK_TRUE;
        *tail = &f16;
        tail = &f16.pNext;
    }
    if (caps_.use_multiview) {
        mv.multiview = VK_TRUE;
        *tail = &mv;
        tail = &mv.pNext;
    }

    last_result_ = vk_.create_device(phys_, &dci, nullptr, &device_);
    if (last_result_ != VK_SUCCESS && (caps_.use_bindless || caps_.use_fp16)) {
        log_sync("create_device_retry_fallback", last_result_, "disabling bindless+fp16");
        caps_.use_bindless = false;
        caps_.use_fp16 = false;
        auto& exts = caps_.enabled_extensions;
        exts.erase(std::remove_if(exts.begin(), exts.end(), [](const char* e) {
            return std::strcmp(e, "VK_KHR_push_descriptor") == 0 ||
                   std::strcmp(e, "VK_EXT_descriptor_indexing") == 0 ||
                   std::strcmp(e, "VK_KHR_shader_float16_int8") == 0;
        }), exts.end());
        dci.enabledExtensionCount = static_cast<uint32_t>(exts.size());
        dci.ppEnabledExtensionNames = exts.data();
        dci.pNext = caps_.use_multiview ? static_cast<void*>(&mv) : nullptr;
        mv.pNext = nullptr;
        last_result_ = vk_.create_device(phys_, &dci, nullptr, &device_);
    }
    if (last_result_ != VK_SUCCESS) {
        log_sync("create_device_fail", last_result_, caps_.device_name);
        return false;
    }
    if (!vk_.load_device(device_)) { log_sync("load_device_fail", VK_ERROR_INITIALIZATION_FAILED); return false; }
    vk_.get_device_queue(device_, q_family_, 0, &queue_);
    return queue_ != VK_NULL_HANDLE;
}

bool Device::create_swapchain(uint32_t w, uint32_t h) {
    VkSurfaceCapabilitiesKHR sc{};
    last_result_ = vk_.get_surface_caps(phys_, surface_, &sc);
    if (last_result_ != VK_SUCCESS) return false;

    uint32_t fcnt = 0;
    vk_.get_surface_formats(phys_, surface_, &fcnt, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(fcnt);
    vk_.get_surface_formats(phys_, surface_, &fcnt, fmts.data());
    VkSurfaceFormatKHR chosen = fmts.empty()
                                    ? VkSurfaceFormatKHR{VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}
                                    : fmts[0];
    for (const auto& f : fmts) {
        if (f.format == VK_FORMAT_R8G8B8A8_UNORM || f.format == VK_FORMAT_B8G8R8A8_UNORM) {
            chosen = f;
            break;
        }
    }

    uint32_t mcnt = 0;
    vk_.get_surface_present_modes(phys_, surface_, &mcnt, nullptr);
    std::vector<VkPresentModeKHR> modes(mcnt);
    vk_.get_surface_present_modes(phys_, surface_, &mcnt, modes.data());
    VkPresentModeKHR pmode = VK_PRESENT_MODE_FIFO_KHR;
    for (auto m : modes) {
        if (m == VK_PRESENT_MODE_MAILBOX_KHR) { pmode = m; break; }
        if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) { pmode = m; }
    }

    if (w > 0) req_w_ = w;
    if (h > 0) req_h_ = h;
    auto is_cardinal = [](VkSurfaceTransformFlagBitsKHR t) {
        return t == VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR ||
               t == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR ||
               t == VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR ||
               t == VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR;
    };
    const VkSurfaceTransformFlagBitsKHR chosen_pre_t =
        (cfg_.vk_pre_t != 0 && is_cardinal(sc.currentTransform) && (sc.supportedTransforms & sc.currentTransform))
            ? sc.currentTransform
            : ((sc.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
                   ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
                   : sc.currentTransform);
    const PresentTransform pt = present_transform_from_vk(chosen_pre_t);

    VkExtent2D base_ext = (sc.currentExtent.width != UINT32_MAX)
        ? sc.currentExtent
        : VkExtent2D{req_w_, req_h_};
    if (present_transform_swaps_extent(pt) &&
        ((base_ext.width >= base_ext.height) == (req_w_ >= req_h_))) {
        base_ext = VkExtent2D{base_ext.height, base_ext.width};
    }
    base_ext.width  = std::clamp(base_ext.width,  sc.minImageExtent.width,  sc.maxImageExtent.width);
    base_ext.height = std::clamp(base_ext.height, sc.minImageExtent.height, sc.maxImageExtent.height);
    swap_ext_       = base_ext;
    logical_ext_    = present_transform_swaps_extent(pt)
                          ? VkExtent2D{swap_ext_.height, swap_ext_.width}
                          : swap_ext_;
    swap_transform_ = pt;
    swap_fmt_       = chosen.format;

    uint32_t img_count = std::max(sc.minImageCount, frame_count_);
    if (sc.maxImageCount > 0) img_count = std::min(img_count, sc.maxImageCount);

    VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sci.surface          = surface_;
    sci.minImageCount    = img_count;
    sci.imageFormat      = chosen.format;
    sci.imageColorSpace  = chosen.colorSpace;
    sci.imageExtent      = swap_ext_;
    sci.imageArrayLayers = 1;
    sci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform     = chosen_pre_t;
    swap_pre_t_          = uint32_t(chosen_pre_t);
    swap_cur_t_          = uint32_t(sc.currentTransform);
    VkCompositeAlphaFlagBitsKHR chosen_alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if ((sc.supportedCompositeAlpha & chosen_alpha) == 0) {
        const VkCompositeAlphaFlagBitsKHR kAlphaOrder[4] = {
            VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
            VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        };
        for (auto a : kAlphaOrder) {
            if (sc.supportedCompositeAlpha & a) { chosen_alpha = a; break; }
        }
    }
    sci.compositeAlpha   = chosen_alpha;
    sci.presentMode      = pmode;
    sci.clipped          = VK_TRUE;
    {
        char sb[224];
        std::snprintf(sb, sizeof(sb),
                      "SWAPCHAIN req=%ux%u curExt=%ux%u swap=%ux%u log=%ux%u preT=0x%x curT=0x%x supT=0x%x pt=%u fmt=%d mode=%d",
                      req_w_, req_h_, sc.currentExtent.width, sc.currentExtent.height,
                      swap_ext_.width, swap_ext_.height, logical_ext_.width, logical_ext_.height,
                      swap_pre_t_, swap_cur_t_, uint32_t(sc.supportedTransforms),
                      unsigned(pt), int(chosen.format), int(pmode));
        __android_log_print(ANDROID_LOG_INFO, "ps_vk", "%s", sb);
        if (log_fn_) log_fn_(sb);
    }

    last_result_ = vk_.create_swapchain(device_, &sci, nullptr, &swapchain_);
    if (last_result_ != VK_SUCCESS) return false;

    uint32_t sc_cnt = 0;
    vk_.get_swapchain_images(device_, swapchain_, &sc_cnt, nullptr);
    swap_images_.resize(sc_cnt);
    vk_.get_swapchain_images(device_, swapchain_, &sc_cnt, swap_images_.data());
    swap_views_.resize(sc_cnt, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < sc_cnt; ++i) {
        VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vci.image = swap_images_[i];
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = swap_fmt_;
        vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        vci.subresourceRange.levelCount = 1;
        vci.subresourceRange.layerCount = 1;
        if (vk_.create_image_view(device_, &vci, nullptr, &swap_views_[i]) != VK_SUCCESS) return false;
        layouts_.register_image(swap_images_[i], VK_IMAGE_ASPECT_COLOR_BIT, 1, 1, VK_IMAGE_LAYOUT_UNDEFINED);
    }
    swap_render_sems_.resize(sc_cnt, VK_NULL_HANDLE);
    VkSemaphoreCreateInfo smci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for (uint32_t i = 0; i < sc_cnt; ++i) {
        if (vk_.create_semaphore(device_, &smci, nullptr, &swap_render_sems_[i]) != VK_SUCCESS) return false;
    }
    return true;
}

void Device::destroy_swapchain() {
    if (swap_invalidate_cb_) swap_invalidate_cb_();
    for (auto s : swap_render_sems_) {
        if (s) vk_.destroy_semaphore(device_, s, nullptr);
    }
    swap_render_sems_.clear();
    for (auto img : swap_images_) {
        if (img) layouts_.unregister_image(img);
    }
    for (auto v : swap_views_) {
        if (v) vk_.destroy_image_view(device_, v, nullptr);
    }
    swap_views_.clear();
    swap_images_.clear();
    if (swapchain_) {
        vk_.destroy_swapchain(device_, swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }
}

void Device::log_sync(const char* stage, VkResult res, const char* extra) const {
    char buf[192];
    std::snprintf(buf, sizeof(buf), "ps_vk_sync: stage=%s slot=%u f=%llu vk=%d%s%s",
                  stage, frame_slot_, static_cast<unsigned long long>(frame_index_),
                  static_cast<int>(res), extra ? " " : "", extra ? extra : "");
    __android_log_print(ANDROID_LOG_WARN, "ps_vk", "%s", buf);
    if (log_fn_) log_fn_(buf);
}

bool Device::note_vk_result(const char* stage, VkResult res, const char* extra) {
    if (res == VK_ERROR_DEVICE_LOST) {
        if (!device_lost_) {
            device_lost_ = true;
            log_sync(stage, res, "DEVICE_LOST -> render halted");
        }
        return true;
    }
    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) {
        log_sync(stage, res, extra);
    }
    return false;
}

void Device::recreate_acquire_semaphore(FrameSyncSlot& fs) {
    if (fs.sem_acquire) vk_.destroy_semaphore(device_, fs.sem_acquire, nullptr);
    fs.sem_acquire = VK_NULL_HANDLE;
    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    vk_.create_semaphore(device_, &sci, nullptr, &fs.sem_acquire);
}

bool Device::create_frame_sync() {
    for (uint32_t i = 0; i < frame_count_; ++i) {
        auto& fs = frames_[i];
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = q_family_;
        pci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        if (vk_.create_cmd_pool(device_, &pci, nullptr, &fs.cmd_pool) != VK_SUCCESS) return false;

        VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cbi.commandPool = fs.cmd_pool;
        cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbi.commandBufferCount = 1;
        if (vk_.alloc_cmd_buffers(device_, &cbi, &fs.cmd) != VK_SUCCESS) return false;

        VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        if (vk_.create_semaphore(device_, &sci, nullptr, &fs.sem_acquire) != VK_SUCCESS) return false;
        if (vk_.create_semaphore(device_, &sci, nullptr, &fs.sem_render) != VK_SUCCESS) return false;

        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        if (vk_.create_fence(device_, &fci, nullptr, &fs.fence_inflight) != VK_SUCCESS) return false;
        fs.fence_submitted = false;
        if (fs.submit_serial > last_completed_serial_) {
            last_completed_serial_ = fs.submit_serial;
        }
        alloc_.reclaim(vk_, device_, last_completed_serial_);
        desc_.reclaim_slots(last_completed_serial_);
    }
    return true;
}

void Device::destroy_frame_sync() {
    for (uint32_t i = 0; i < kMaxFrames; ++i) {
        auto& fs = frames_[i];
        if (fs.fence_inflight) vk_.destroy_fence(device_, fs.fence_inflight, nullptr);
        if (fs.sem_acquire)    vk_.destroy_semaphore(device_, fs.sem_acquire, nullptr);
        if (fs.sem_render)     vk_.destroy_semaphore(device_, fs.sem_render, nullptr);
        if (fs.cmd_pool)       vk_.destroy_cmd_pool(device_, fs.cmd_pool, nullptr);
        fs = FrameSyncSlot{};
    }
}

bool Device::create_optional_ts_pool() {
    if (cfg_.pass_ts == 0) return true;
    /* 2 queries per dynamic RP (start/end, max 64 RPs/frame) — NO 128-query tailPool! */
    VkQueryPoolCreateInfo qci{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qci.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qci.queryCount = 64u * 2u * frame_count_;
    return vk_.create_query_pool(device_, &qci, nullptr, &ts_pool_) == VK_SUCCESS;
}

bool Device::init(ANativeWindow* win, uint32_t w, uint32_t h) {
    auto fail_init = [&](const char* stage) -> bool {
        log_sync(stage, last_result_, caps_.device_name);
        return false;
    };
    if (!wait_for_live_window(win)) {
        __android_log_print(ANDROID_LOG_ERROR, "ps_vk", "init aborted: ANativeWindow null after %dms", cfg_.win_wait_ms);
        return false;
    }
    auto gipa = reinterpret_cast<PFN_vkGetInstanceProcAddr>(cb_.get_instance_proc_addr);
    if (!vk_.load_global(gipa)) return fail_init("load_global");
    if (!create_instance()) return fail_init("create_instance");

    VkAndroidSurfaceCreateInfoKHR asci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    asci.window = win;
    last_result_ = vk_.create_android_surface(instance_, &asci, nullptr, &surface_);
    if (last_result_ != VK_SUCCESS) return fail_init("create_surface");

    if (!pick_physical_and_create_device(surface_)) return fail_init("pick_create_device");
    alloc_.init(vk_, phys_, caps_.non_coherent_atom);
    const std::string sfx = caps_.cache_suffix();
    pipe_cache_path_    = "/sdcard/nfsps/ps_vk_pipeline_" + sfx + ".cache";
    pipe_manifest_path_ = "/sdcard/nfsps/ps_vk_pipe_keys_" + sfx + ".bin";
    if (!create_swapchain(w, h)) return fail_init("create_swapchain");
    if (!create_frame_sync()) return fail_init("create_frame_sync");
    if (!create_optional_ts_pool()) return fail_init("create_ts_pool");

    /* 32 MB UBO + 64 MB streaming VB/IB per frame x 3 frames (+ one-shot staging fallback) */
    if (!ring_.init(vk_, phys_, device_, frame_count_,
                    32ull * 1024 * 1024, 64ull * 1024 * 1024,
                    caps_.min_ubo_align, caps_.non_coherent_atom)) {
        return fail_init("ring_init");
    }
    if (!res_.init(vk_, phys_, device_, caps_)) return fail_init("res_init");
    if (!res_.create_default_dummies(vk_, phys_, device_, frames_[0].cmd_pool, queue_)) return fail_init("res_dummies");
    if (!desc_.init(vk_, device_, caps_)) {
        if (caps_.use_bindless) {
            log_sync("desc_bindless_fail_retry", last_result_, "fallback_pool");
            caps_.use_bindless = false;
            caps_.use_fp16 = false;
            if (!desc_.init(vk_, device_, caps_)) return fail_init("desc_init_fallback");
        } else {
            return fail_init("desc_init");
        }
    }
    if (caps_.use_bindless) {
        /* Slot 0 MUST always be valid on bindless reads (neutral 0xFF808080 + POINT shadow sampler) */
        desc_.set_bindless_image_slot(vk_, device_, 0, 0, res_.dummy_2d().view);
        desc_.set_bindless_image_slot(vk_, device_, 1, 0, res_.dummy_cube().view);
        desc_.set_bindless_image_slot(vk_, device_, 2, 0, res_.dummy_volume().view);
        desc_.set_bindless_sampler_slot(vk_, device_, 0, res_.shadow_sampler());
        desc_.flush_all_bindless(vk_, device_);
    }
    fx_.set_motion_blur_enabled(cfg_.vk_motion_blur != 0);
    fx_.set_fix_allz_bone(cfg_.fix_allz_bone != 0);
    pipes_.set_dyn_depth_bias(cfg_.vk_dyn_db != 0);
    if (!pipes_.init(vk_, device_, pipe_cache_path_.c_str())) return fail_init("pipes_init");
    if (asset_mgr_) {
        res_.set_asset_manager(asset_mgr_, asset_subdir_, caps_.use_bindless, caps_.use_fp16);
        res_.load_shader_index();
    } else if (!shader_pack_dir_.empty()) {
        res_.set_shader_pack_dir(shader_pack_dir_, caps_.use_bindless, caps_.use_fp16);
        res_.load_shader_index();
    }
    pipes_.prewarm_from_manifest(vk_, device_, desc_.pipeline_layout(), res_, pipe_manifest_path_.c_str());

    graph_.build(cfg_, logical_ext_.width, logical_ext_.height, caps_.fmts.preferred_ds, swap_fmt_, caps_.use_multiview);
    if (cb_.reg_set_res) {
        /* Negative args = set native default only if g_Width/g_Height are not saved yet. */
        cb_.reg_set_res(-static_cast<int32_t>(logical_ext_.width), -static_cast<int32_t>(logical_ext_.height));
    }
    if (cb_.get_rel_ar) {
        (void)cb_.get_rel_ar();
    }
    initialized_ = true;
    last_win_ = win;
    surface_lost_ = false;
    return true;
}

bool Device::recreate_swapchain(uint32_t w, uint32_t h) {
    if (!initialized_ || device_lost_ || !surface_ || surface_lost_) return false;
    if (note_vk_result("recreate_idle", vk_.device_wait_idle(device_))) return false;
    if (in_frame_) {
        recreate_acquire_semaphore(frames_[frame_slot_]);
        in_frame_ = false;
    }
    const uint32_t rw = (w > 0) ? w : (req_w_ ? req_w_ : (logical_ext_.width ? logical_ext_.width : 2400u));
    const uint32_t rh = (h > 0) ? h : (req_h_ ? req_h_ : (logical_ext_.height ? logical_ext_.height : 1080u));
    destroy_swapchain();
    if (!create_swapchain(rw, rh)) {
        note_vk_result("recreate_swap", last_result_);
        return false;
    }
    graph_.build(cfg_, logical_ext_.width, logical_ext_.height, caps_.fmts.preferred_ds, swap_fmt_, caps_.use_multiview);
    if (cb_.reg_set_res) {
        /* Negative args = set native default only if g_Width/g_Height are not saved yet. */
        cb_.reg_set_res(-static_cast<int32_t>(logical_ext_.width), -static_cast<int32_t>(logical_ext_.height));
    }
    if (cb_.get_rel_ar) {
        (void)cb_.get_rel_ar();
    }
    return true;
}

void Device::on_window_lost() {
    if (!initialized_ || !device_) return;
    if (!device_lost_) {
        note_vk_result("term_idle", vk_.device_wait_idle(device_));
    }
    if (in_frame_) {
        if (!device_lost_) recreate_acquire_semaphore(frames_[frame_slot_]);
        in_frame_ = false;
    }
    destroy_swapchain();
    if (surface_) {
        vk_.destroy_surface(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    surface_lost_ = true;
    last_win_ = nullptr;
    if (!device_lost_) log_sync("term_window", VK_SUCCESS, "surface_lost=1");
}

bool Device::on_window_created(ANativeWindow* win, uint32_t w, uint32_t h) {
    if (!win || !initialized_ || device_lost_ || !device_) return false;
    if (!surface_lost_ && surface_ && win == last_win_) {
        return recreate_swapchain(w, h);
    }
    if (note_vk_result("init_idle", vk_.device_wait_idle(device_))) return false;
    if (in_frame_) {
        recreate_acquire_semaphore(frames_[frame_slot_]);
        in_frame_ = false;
    }
    destroy_swapchain();
    if (surface_) {
        vk_.destroy_surface(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    VkAndroidSurfaceCreateInfoKHR asci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    asci.window = win;
    last_result_ = vk_.create_android_surface(instance_, &asci, nullptr, &surface_);
    if (last_result_ != VK_SUCCESS) {
        surface_lost_ = true;
        last_win_ = nullptr;
        log_sync("create_surface", last_result_);
        return false;
    }
    VkBool32 supported = VK_FALSE;
    vk_.get_surface_support(phys_, q_family_, surface_, &supported);
    if (!supported) {
        vk_.destroy_surface(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
        surface_lost_ = true;
        last_win_ = nullptr;
        log_sync("surface_support", VK_ERROR_SURFACE_LOST_KHR);
        return false;
    }
    last_win_ = win;
    surface_lost_ = false;
    log_sync("init_window", VK_SUCCESS, "new_surface=1");
    return recreate_swapchain(w, h);
}

bool Device::resize(ANativeWindow* win, uint32_t w, uint32_t h) {
    if (win) return on_window_created(win, w, h);
    on_window_lost();
    return false;
}

void Device::shutdown() {
    if (device_ && !device_lost_) vk_.device_wait_idle(device_);
    fx_.destroy_all();
    pipes_.destroy(vk_, device_, pipe_cache_path_.c_str(), pipe_manifest_path_.c_str());
    desc_.destroy(vk_, device_);
    res_.destroy(vk_, device_);
    ring_.destroy(vk_, device_);
    alloc_.flush_all(vk_, device_);
    layouts_.clear();
    if (ts_pool_) {
        vk_.destroy_query_pool(device_, ts_pool_, nullptr);
        ts_pool_ = VK_NULL_HANDLE;
    }
    destroy_frame_sync();
    destroy_swapchain();
    if (surface_) {
        vk_.destroy_surface(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    if (device_) {
        vk_.destroy_device(device_, nullptr);
        device_ = VK_NULL_HANDLE;
    }
    if (instance_) {
        vk_.destroy_instance(instance_, nullptr);
        instance_ = VK_NULL_HANDLE;
    }
    initialized_ = false;
    in_frame_ = false;
}

bool Device::begin_frame() {
    if (!initialized_ || device_lost_ || in_frame_ || surface_lost_ || !surface_ || !swapchain_) return false;
    static constexpr uint64_t kFenceTimeoutNs   = 2000000000ull; /* 2s */
    static constexpr uint64_t kAcquireTimeoutNs = 2000000000ull; /* 2s */
    auto& fs = frames_[frame_slot_];

    last_fence_us_ = 0; last_acq_us_ = 0;
    if (fs.fence_submitted) {
        const auto t0 = std::chrono::steady_clock::now();
        last_result_ = vk_.wait_for_fences(device_, 1, &fs.fence_inflight, VK_TRUE, kFenceTimeoutNs);
        last_fence_us_ = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - t0).count());
        if (last_result_ != VK_SUCCESS) {
            note_vk_result("wait_fence", last_result_);
            return false;
        }
        fs.fence_submitted = false;
        if (fs.submit_serial > last_completed_serial_) {
            last_completed_serial_ = fs.submit_serial;
        }
        alloc_.reclaim(vk_, device_, last_completed_serial_);
        desc_.reclaim_slots(last_completed_serial_);
    }

    /* Acquire BEFORE resetting pool/ring/recording cmd so OUT_OF_DATE never abandons an open cmd buffer. */
    const auto ta0 = std::chrono::steady_clock::now();
    last_result_ = vk_.acquire_next_image(device_, swapchain_, kAcquireTimeoutNs, fs.sem_acquire, VK_NULL_HANDLE, &swap_img_idx_);
    last_acq_us_ = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - ta0).count());
    if (last_result_ == VK_ERROR_OUT_OF_DATE_KHR) {
        log_sync("acquire", last_result_, "-> recreate");
        recreate_swapchain(req_w_, req_h_);
        return false;
    }
    if (last_result_ == VK_ERROR_SURFACE_LOST_KHR) {
        log_sync("acquire", last_result_, "-> surface_lost");
        on_window_lost();
        return false;
    }
    if (last_result_ != VK_SUCCESS && last_result_ != VK_SUBOPTIMAL_KHR) {
        note_vk_result("acquire", last_result_);
        return false;
    }

    vk_.reset_cmd_pool(device_, fs.cmd_pool, 0);
    desc_.begin_frame(vk_, device_, frame_slot_);
    ring_.begin_frame(frame_slot_);

    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    last_result_ = vk_.begin_cmd_buffer(fs.cmd, &bi);
    if (last_result_ != VK_SUCCESS) {
        note_vk_result("begin_cmd", last_result_);
        recreate_acquire_semaphore(fs);
        return false;
    }

    in_frame_ = true;
    return true;
}

bool Device::end_frame_present(uint32_t /*fps_value*/) {
    if (!initialized_ || device_lost_ || !in_frame_) return false;
    auto& fs = frames_[frame_slot_];

    ring_.flush_frame(vk_, device_);

    last_result_ = vk_.end_cmd_buffer(fs.cmd);
    if (last_result_ != VK_SUCCESS) {
        note_vk_result("end_cmd", last_result_);
        recreate_acquire_semaphore(fs);
        in_frame_ = false;
        return false;
    }

    /* Reset fence ONLY right before vkQueueSubmit so failures never deadlock wait_for_fences */
    vk_.reset_fences(device_, 1, &fs.fence_inflight);
    /* Include TRANSFER_BIT because do_present() blits backbuffer -> swap_img before overlay RP. */
    const VkPipelineStageFlags wait_stage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSemaphore sig_sem = (!swap_render_sems_.empty() && swap_img_idx_ < swap_render_sems_.size())
                              ? swap_render_sems_[swap_img_idx_]
                              : fs.sem_render;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.waitSemaphoreCount   = 1;
    si.pWaitSemaphores      = &fs.sem_acquire;
    si.pWaitDstStageMask    = &wait_stage;
    si.commandBufferCount   = 1;
    si.pCommandBuffers      = &fs.cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores    = &sig_sem;
    const auto ts0 = std::chrono::steady_clock::now();
    last_result_ = vk_.queue_submit(queue_, 1, &si, fs.fence_inflight);
    last_sub_us_ = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - ts0).count());
    if (last_result_ != VK_SUCCESS) {
        note_vk_result("submit", last_result_);
        recreate_acquire_semaphore(fs);
        in_frame_ = false;
        return false;
    }
    fs.fence_submitted = true;
    fs.submit_serial = ++submit_serial_;

    VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores    = &sig_sem;
    pi.swapchainCount     = 1;
    pi.pSwapchains        = &swapchain_;
    pi.pImageIndices      = &swap_img_idx_;
    const auto tp0 = std::chrono::steady_clock::now();
    last_result_ = vk_.queue_present(queue_, &pi);
    last_pres_us_ = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - tp0).count());
    if (last_result_ == VK_ERROR_OUT_OF_DATE_KHR) {
        log_sync("present", last_result_, "-> recreate");
        recreate_swapchain(req_w_, req_h_);
    } else if (last_result_ == VK_ERROR_SURFACE_LOST_KHR) {
        log_sync("present", last_result_, "-> surface_lost");
        on_window_lost();
    } else if (last_result_ != VK_SUCCESS && last_result_ != VK_SUBOPTIMAL_KHR) {
        note_vk_result("present", last_result_);
    }

    if (cb_.gfx_prefs_tick) {
        cb_.gfx_prefs_tick();
    }

    ++frame_index_;
    frame_slot_ = (frame_slot_ + 1u) % frame_count_;
    desc_.end_frame();
    in_frame_ = false;
    return !device_lost_ && (last_result_ == VK_SUCCESS || last_result_ == VK_SUBOPTIMAL_KHR);
}

void Device::fill_stats(PsVkStats* out) const {
    if (!out) return;
    out->frame_index        = frame_index_;
    out->width              = logical_ext_.width;
    out->height             = logical_ext_.height;
    out->shadow_extent      = ps_vk_shadow_res(cfg_.sh_res);
    out->active_passes      = graph_.active_pass_count();
    out->skipped_prepass_07 = graph_.prepass_07_skipped() ? 1u : 0u;
    out->active_barriers    = graph_.barrier_count();
    out->bindless_active    = caps_.use_bindless ? 1u : 0u;
    out->fp16_active        = caps_.use_fp16 ? 1u : 0u;
    out->multiview_active   = graph_.multiview_cube_active() ? 1u : 0u;
    out->ring_ubo_bytes_last = ring_.last_ubo_bytes();
    out->ring_vb_bytes_last  = ring_.last_vb_ib_bytes();
    out->overlay_quads_last = overlay_.last_quad_count();
    out->fx_count           = fx_.effect_count();
    out->shader_index_count = res_.shader_index_count();
    out->pipeline_count     = pipes_.pipeline_count();
    out->pipeline_hits      = pipes_.hits();
    out->pipeline_misses    = pipes_.misses();
    out->pres_hits          = fx_.pres_cache_hits();
    out->pres_runs          = fx_.pres_cache_runs();
    out->sampler_count      = desc_.sampler_count();
    out->last_vk_result     = static_cast<int32_t>(last_result_);
}

} // namespace ps_vk
