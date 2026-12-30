#include "ps_vk_loader.h"

namespace ps_vk {

bool VkFuncs::load_global(PFN_vkGetInstanceProcAddr gipa) {
    if (!gipa) return false;
    get_instance_proc_addr = gipa;
    create_instance = reinterpret_cast<PFN_vkCreateInstance>(
        gipa(VK_NULL_HANDLE, "vkCreateInstance"));
    enum_inst_ext_props = reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        gipa(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties"));
    enum_inst_version = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        gipa(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
    return create_instance != nullptr;
}

#define PSVK_LOAD_INST(field, sym) \
    field = reinterpret_cast<decltype(field)>(get_instance_proc_addr(inst, sym))

bool VkFuncs::load_instance(VkInstance inst) {
    if (!inst || !get_instance_proc_addr) return false;
    PSVK_LOAD_INST(get_device_proc_addr, "vkGetDeviceProcAddr");
    PSVK_LOAD_INST(destroy_instance, "vkDestroyInstance");
    PSVK_LOAD_INST(enum_phys_devices, "vkEnumeratePhysicalDevices");
    PSVK_LOAD_INST(get_phys_props, "vkGetPhysicalDeviceProperties");
    PSVK_LOAD_INST(get_phys_props2, "vkGetPhysicalDeviceProperties2");
    PSVK_LOAD_INST(get_phys_features, "vkGetPhysicalDeviceFeatures");
    PSVK_LOAD_INST(get_phys_features2, "vkGetPhysicalDeviceFeatures2");
    PSVK_LOAD_INST(get_phys_mem_props, "vkGetPhysicalDeviceMemoryProperties");
    PSVK_LOAD_INST(get_phys_format_props, "vkGetPhysicalDeviceFormatProperties");
    PSVK_LOAD_INST(get_phys_queue_props, "vkGetPhysicalDeviceQueueFamilyProperties");
    PSVK_LOAD_INST(enum_dev_ext_props, "vkEnumerateDeviceExtensionProperties");
    PSVK_LOAD_INST(create_device, "vkCreateDevice");
    PSVK_LOAD_INST(create_android_surface, "vkCreateAndroidSurfaceKHR");
    PSVK_LOAD_INST(destroy_surface, "vkDestroySurfaceKHR");
    PSVK_LOAD_INST(get_surface_support, "vkGetPhysicalDeviceSurfaceSupportKHR");
    PSVK_LOAD_INST(get_surface_caps, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    PSVK_LOAD_INST(get_surface_formats, "vkGetPhysicalDeviceSurfaceFormatsKHR");
    PSVK_LOAD_INST(get_surface_present_modes, "vkGetPhysicalDeviceSurfacePresentModesKHR");
    return get_device_proc_addr && enum_phys_devices && create_device && create_android_surface;
}

#undef PSVK_LOAD_INST

#define PSVK_LOAD_DEV(field, sym) \
    field = reinterpret_cast<decltype(field)>(get_device_proc_addr(dev, sym))

bool VkFuncs::load_device(VkDevice dev) {
    if (!dev || !get_device_proc_addr) return false;
    PSVK_LOAD_DEV(destroy_device, "vkDestroyDevice");
    PSVK_LOAD_DEV(get_device_queue, "vkGetDeviceQueue");
    PSVK_LOAD_DEV(device_wait_idle, "vkDeviceWaitIdle");
    PSVK_LOAD_DEV(create_swapchain, "vkCreateSwapchainKHR");
    PSVK_LOAD_DEV(destroy_swapchain, "vkDestroySwapchainKHR");
    PSVK_LOAD_DEV(get_swapchain_images, "vkGetSwapchainImagesKHR");
    PSVK_LOAD_DEV(acquire_next_image, "vkAcquireNextImageKHR");
    PSVK_LOAD_DEV(queue_submit, "vkQueueSubmit");
    PSVK_LOAD_DEV(queue_present, "vkQueuePresentKHR");
    PSVK_LOAD_DEV(create_cmd_pool, "vkCreateCommandPool");
    PSVK_LOAD_DEV(destroy_cmd_pool, "vkDestroyCommandPool");
    PSVK_LOAD_DEV(reset_cmd_pool, "vkResetCommandPool");
    PSVK_LOAD_DEV(alloc_cmd_buffers, "vkAllocateCommandBuffers");
    PSVK_LOAD_DEV(begin_cmd_buffer, "vkBeginCommandBuffer");
    PSVK_LOAD_DEV(end_cmd_buffer, "vkEndCommandBuffer");
    PSVK_LOAD_DEV(create_semaphore, "vkCreateSemaphore");
    PSVK_LOAD_DEV(destroy_semaphore, "vkDestroySemaphore");
    PSVK_LOAD_DEV(create_fence, "vkCreateFence");
    PSVK_LOAD_DEV(destroy_fence, "vkDestroyFence");
    PSVK_LOAD_DEV(wait_for_fences, "vkWaitForFences");
    PSVK_LOAD_DEV(reset_fences, "vkResetFences");
    PSVK_LOAD_DEV(create_buffer, "vkCreateBuffer");
    PSVK_LOAD_DEV(destroy_buffer, "vkDestroyBuffer");
    PSVK_LOAD_DEV(get_buffer_mem_reqs, "vkGetBufferMemoryRequirements");
    PSVK_LOAD_DEV(alloc_memory, "vkAllocateMemory");
    PSVK_LOAD_DEV(free_memory, "vkFreeMemory");
    PSVK_LOAD_DEV(bind_buffer_mem, "vkBindBufferMemory");
    PSVK_LOAD_DEV(map_memory, "vkMapMemory");
    PSVK_LOAD_DEV(unmap_memory, "vkUnmapMemory");
    PSVK_LOAD_DEV(flush_mapped_ranges, "vkFlushMappedMemoryRanges");
    PSVK_LOAD_DEV(create_image, "vkCreateImage");
    PSVK_LOAD_DEV(destroy_image, "vkDestroyImage");
    PSVK_LOAD_DEV(get_image_mem_reqs, "vkGetImageMemoryRequirements");
    PSVK_LOAD_DEV(bind_image_mem, "vkBindImageMemory");
    PSVK_LOAD_DEV(create_image_view, "vkCreateImageView");
    PSVK_LOAD_DEV(destroy_image_view, "vkDestroyImageView");
    PSVK_LOAD_DEV(create_sampler, "vkCreateSampler");
    PSVK_LOAD_DEV(destroy_sampler, "vkDestroySampler");
    PSVK_LOAD_DEV(create_shader_module, "vkCreateShaderModule");
    PSVK_LOAD_DEV(destroy_shader_module, "vkDestroyShaderModule");
    PSVK_LOAD_DEV(create_desc_set_layout, "vkCreateDescriptorSetLayout");
    PSVK_LOAD_DEV(destroy_desc_set_layout, "vkDestroyDescriptorSetLayout");
    PSVK_LOAD_DEV(create_desc_pool, "vkCreateDescriptorPool");
    PSVK_LOAD_DEV(destroy_desc_pool, "vkDestroyDescriptorPool");
    PSVK_LOAD_DEV(reset_desc_pool, "vkResetDescriptorPool");
    PSVK_LOAD_DEV(alloc_desc_sets, "vkAllocateDescriptorSets");
    PSVK_LOAD_DEV(update_desc_sets, "vkUpdateDescriptorSets");
    PSVK_LOAD_DEV(create_pipeline_layout, "vkCreatePipelineLayout");
    PSVK_LOAD_DEV(destroy_pipeline_layout, "vkDestroyPipelineLayout");
    PSVK_LOAD_DEV(create_pipeline_cache, "vkCreatePipelineCache");
    PSVK_LOAD_DEV(destroy_pipeline_cache, "vkDestroyPipelineCache");
    PSVK_LOAD_DEV(get_pipeline_cache_data, "vkGetPipelineCacheData");
    PSVK_LOAD_DEV(create_graphics_pipelines, "vkCreateGraphicsPipelines");
    PSVK_LOAD_DEV(destroy_pipeline, "vkDestroyPipeline");
    PSVK_LOAD_DEV(create_render_pass, "vkCreateRenderPass");
    PSVK_LOAD_DEV(create_render_pass2, "vkCreateRenderPass2");
    if (!create_render_pass2) PSVK_LOAD_DEV(create_render_pass2, "vkCreateRenderPass2KHR");
    PSVK_LOAD_DEV(destroy_render_pass, "vkDestroyRenderPass");
    PSVK_LOAD_DEV(create_framebuffer, "vkCreateFramebuffer");
    PSVK_LOAD_DEV(destroy_framebuffer, "vkDestroyFramebuffer");
    PSVK_LOAD_DEV(create_query_pool, "vkCreateQueryPool");
    PSVK_LOAD_DEV(destroy_query_pool, "vkDestroyQueryPool");
    PSVK_LOAD_DEV(get_query_pool_results, "vkGetQueryPoolResults");
    PSVK_LOAD_DEV(cmd_pipeline_barrier, "vkCmdPipelineBarrier");
    PSVK_LOAD_DEV(cmd_begin_render_pass, "vkCmdBeginRenderPass");
    PSVK_LOAD_DEV(cmd_end_render_pass, "vkCmdEndRenderPass");
    PSVK_LOAD_DEV(cmd_next_subpass, "vkCmdNextSubpass");
    PSVK_LOAD_DEV(cmd_bind_pipeline, "vkCmdBindPipeline");
    PSVK_LOAD_DEV(cmd_bind_desc_sets, "vkCmdBindDescriptorSets");
    PSVK_LOAD_DEV(cmd_push_constants, "vkCmdPushConstants");
    PSVK_LOAD_DEV(cmd_bind_vertex_buffers, "vkCmdBindVertexBuffers");
    PSVK_LOAD_DEV(cmd_bind_index_buffer, "vkCmdBindIndexBuffer");
    PSVK_LOAD_DEV(cmd_draw, "vkCmdDraw");
    PSVK_LOAD_DEV(cmd_draw_indexed, "vkCmdDrawIndexed");
    PSVK_LOAD_DEV(cmd_set_viewport, "vkCmdSetViewport");
    PSVK_LOAD_DEV(cmd_set_scissor, "vkCmdSetScissor");
    PSVK_LOAD_DEV(cmd_set_stencil_ref, "vkCmdSetStencilReference");
    PSVK_LOAD_DEV(cmd_set_blend_constants, "vkCmdSetBlendConstants");
    PSVK_LOAD_DEV(cmd_set_depth_bias, "vkCmdSetDepthBias");
    PSVK_LOAD_DEV(cmd_write_timestamp, "vkCmdWriteTimestamp");
    PSVK_LOAD_DEV(cmd_reset_query_pool, "vkCmdResetQueryPool");
    PSVK_LOAD_DEV(cmd_copy_buffer_to_image, "vkCmdCopyBufferToImage");
    PSVK_LOAD_DEV(cmd_copy_image_to_buffer, "vkCmdCopyImageToBuffer");
    PSVK_LOAD_DEV(cmd_blit_image, "vkCmdBlitImage");
    PSVK_LOAD_DEV(cmd_copy_image, "vkCmdCopyImage");
    PSVK_LOAD_DEV(cmd_clear_color_image, "vkCmdClearColorImage");
    PSVK_LOAD_DEV(cmd_clear_attachments, "vkCmdClearAttachments");
    PSVK_LOAD_DEV(cmd_push_descriptor_set_khr, "vkCmdPushDescriptorSetKHR");
    return create_swapchain && queue_submit && queue_present && cmd_begin_render_pass;
}

#undef PSVK_LOAD_DEV

} // namespace ps_vk
