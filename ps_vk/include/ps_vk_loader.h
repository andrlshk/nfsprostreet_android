#pragma once
/*
 * ps_vk_loader.h — Dynamic Vulkan function table (VK_NO_PROTOTYPES).
 * Keeps Turnip (libadrenotools) and system Qualcomm libvulkan completely decoupled.
 */

#include <vulkan/vulkan.h>

namespace ps_vk {

struct VkFuncs {
    PFN_vkGetInstanceProcAddr get_instance_proc_addr = nullptr;
    PFN_vkGetDeviceProcAddr   get_device_proc_addr   = nullptr;

    /* Global */
    PFN_vkCreateInstance                 create_instance                  = nullptr;
    PFN_vkEnumerateInstanceExtensionProperties enum_inst_ext_props        = nullptr;
    PFN_vkEnumerateInstanceVersion       enum_inst_version                = nullptr;

    /* Instance */
    PFN_vkDestroyInstance                destroy_instance                 = nullptr;
    PFN_vkEnumeratePhysicalDevices       enum_phys_devices                = nullptr;
    PFN_vkGetPhysicalDeviceProperties    get_phys_props                   = nullptr;
    PFN_vkGetPhysicalDeviceProperties2   get_phys_props2                  = nullptr;
    PFN_vkGetPhysicalDeviceFeatures      get_phys_features                = nullptr;
    PFN_vkGetPhysicalDeviceFeatures2     get_phys_features2               = nullptr;
    PFN_vkGetPhysicalDeviceMemoryProperties get_phys_mem_props            = nullptr;
    PFN_vkGetPhysicalDeviceFormatProperties get_phys_format_props         = nullptr;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties get_phys_queue_props     = nullptr;
    PFN_vkEnumerateDeviceExtensionProperties enum_dev_ext_props           = nullptr;
    PFN_vkCreateDevice                   create_device                    = nullptr;
    PFN_vkCreateAndroidSurfaceKHR        create_android_surface           = nullptr;
    PFN_vkDestroySurfaceKHR              destroy_surface                  = nullptr;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR get_surface_support          = nullptr;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR get_surface_caps        = nullptr;
    PFN_vkGetPhysicalDeviceSurfaceFormatsKHR get_surface_formats          = nullptr;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR get_surface_present_modes = nullptr;

    /* Device */
    PFN_vkDestroyDevice                  destroy_device                   = nullptr;
    PFN_vkGetDeviceQueue                 get_device_queue                 = nullptr;
    PFN_vkDeviceWaitIdle                 device_wait_idle                 = nullptr;
    PFN_vkCreateSwapchainKHR             create_swapchain                 = nullptr;
    PFN_vkDestroySwapchainKHR            destroy_swapchain                = nullptr;
    PFN_vkGetSwapchainImagesKHR          get_swapchain_images             = nullptr;
    PFN_vkAcquireNextImageKHR            acquire_next_image               = nullptr;
    PFN_vkQueueSubmit                    queue_submit                     = nullptr;
    PFN_vkQueuePresentKHR                queue_present                    = nullptr;
    PFN_vkCreateCommandPool              create_cmd_pool                  = nullptr;
    PFN_vkDestroyCommandPool             destroy_cmd_pool                 = nullptr;
    PFN_vkResetCommandPool               reset_cmd_pool                   = nullptr;
    PFN_vkAllocateCommandBuffers         alloc_cmd_buffers                = nullptr;
    PFN_vkBeginCommandBuffer             begin_cmd_buffer                 = nullptr;
    PFN_vkEndCommandBuffer               end_cmd_buffer                   = nullptr;
    PFN_vkCreateSemaphore                create_semaphore                 = nullptr;
    PFN_vkDestroySemaphore               destroy_semaphore                = nullptr;
    PFN_vkCreateFence                    create_fence                     = nullptr;
    PFN_vkDestroyFence                   destroy_fence                    = nullptr;
    PFN_vkWaitForFences                  wait_for_fences                  = nullptr;
    PFN_vkResetFences                    reset_fences                     = nullptr;
    PFN_vkCreateBuffer                   create_buffer                    = nullptr;
    PFN_vkDestroyBuffer                  destroy_buffer                   = nullptr;
    PFN_vkGetBufferMemoryRequirements    get_buffer_mem_reqs              = nullptr;
    PFN_vkAllocateMemory                 alloc_memory                     = nullptr;
    PFN_vkFreeMemory                     free_memory                      = nullptr;
    PFN_vkBindBufferMemory               bind_buffer_mem                  = nullptr;
    PFN_vkMapMemory                      map_memory                       = nullptr;
    PFN_vkUnmapMemory                    unmap_memory                     = nullptr;
    PFN_vkFlushMappedMemoryRanges        flush_mapped_ranges              = nullptr;
    PFN_vkCreateImage                    create_image                     = nullptr;
    PFN_vkDestroyImage                   destroy_image                    = nullptr;
    PFN_vkGetImageMemoryRequirements     get_image_mem_reqs               = nullptr;
    PFN_vkBindImageMemory                bind_image_mem                   = nullptr;
    PFN_vkCreateImageView                create_image_view                = nullptr;
    PFN_vkDestroyImageView               destroy_image_view               = nullptr;
    PFN_vkCreateSampler                  create_sampler                   = nullptr;
    PFN_vkDestroySampler                 destroy_sampler                  = nullptr;
    PFN_vkCreateShaderModule             create_shader_module             = nullptr;
    PFN_vkDestroyShaderModule            destroy_shader_module            = nullptr;
    PFN_vkCreateDescriptorSetLayout      create_desc_set_layout           = nullptr;
    PFN_vkDestroyDescriptorSetLayout     destroy_desc_set_layout          = nullptr;
    PFN_vkCreateDescriptorPool           create_desc_pool                 = nullptr;
    PFN_vkDestroyDescriptorPool          destroy_desc_pool                = nullptr;
    PFN_vkResetDescriptorPool            reset_desc_pool                  = nullptr;
    PFN_vkAllocateDescriptorSets         alloc_desc_sets                  = nullptr;
    PFN_vkUpdateDescriptorSets           update_desc_sets                 = nullptr;
    PFN_vkCreatePipelineLayout           create_pipeline_layout           = nullptr;
    PFN_vkDestroyPipelineLayout          destroy_pipeline_layout          = nullptr;
    PFN_vkCreatePipelineCache            create_pipeline_cache            = nullptr;
    PFN_vkDestroyPipelineCache           destroy_pipeline_cache           = nullptr;
    PFN_vkGetPipelineCacheData           get_pipeline_cache_data          = nullptr;
    PFN_vkCreateGraphicsPipelines        create_graphics_pipelines        = nullptr;
    PFN_vkDestroyPipeline                destroy_pipeline                 = nullptr;
    PFN_vkCreateRenderPass               create_render_pass               = nullptr;
    PFN_vkCreateRenderPass2              create_render_pass2              = nullptr;
    PFN_vkDestroyRenderPass              destroy_render_pass              = nullptr;
    PFN_vkCreateFramebuffer              create_framebuffer               = nullptr;
    PFN_vkDestroyFramebuffer             destroy_framebuffer              = nullptr;
    PFN_vkCreateQueryPool                create_query_pool                = nullptr;
    PFN_vkDestroyQueryPool               destroy_query_pool               = nullptr;
    PFN_vkGetQueryPoolResults            get_query_pool_results           = nullptr;
    PFN_vkCmdPipelineBarrier             cmd_pipeline_barrier             = nullptr;
    PFN_vkCmdBeginRenderPass             cmd_begin_render_pass            = nullptr;
    PFN_vkCmdEndRenderPass               cmd_end_render_pass              = nullptr;
    PFN_vkCmdNextSubpass                 cmd_next_subpass                 = nullptr;
    PFN_vkCmdBindPipeline                cmd_bind_pipeline                = nullptr;
    PFN_vkCmdBindDescriptorSets          cmd_bind_desc_sets               = nullptr;
    PFN_vkCmdPushConstants               cmd_push_constants               = nullptr;
    PFN_vkCmdBindVertexBuffers           cmd_bind_vertex_buffers          = nullptr;
    PFN_vkCmdBindIndexBuffer             cmd_bind_index_buffer            = nullptr;
    PFN_vkCmdDraw                        cmd_draw                         = nullptr;
    PFN_vkCmdDrawIndexed                 cmd_draw_indexed                 = nullptr;
    PFN_vkCmdSetViewport                 cmd_set_viewport                 = nullptr;
    PFN_vkCmdSetScissor                  cmd_set_scissor                  = nullptr;
    PFN_vkCmdSetStencilReference         cmd_set_stencil_ref              = nullptr;
    PFN_vkCmdSetBlendConstants           cmd_set_blend_constants          = nullptr;
    PFN_vkCmdSetDepthBias                cmd_set_depth_bias               = nullptr;
    PFN_vkCmdWriteTimestamp              cmd_write_timestamp              = nullptr;
    PFN_vkCmdResetQueryPool              cmd_reset_query_pool             = nullptr;
    PFN_vkCmdCopyBufferToImage           cmd_copy_buffer_to_image         = nullptr;
    PFN_vkCmdCopyImageToBuffer           cmd_copy_image_to_buffer         = nullptr;
    PFN_vkCmdBlitImage                   cmd_blit_image                   = nullptr;
    PFN_vkCmdCopyImage                   cmd_copy_image                   = nullptr;
    PFN_vkCmdClearColorImage             cmd_clear_color_image            = nullptr;
    PFN_vkCmdClearAttachments            cmd_clear_attachments            = nullptr;
    PFN_vkCmdPushDescriptorSetKHR        cmd_push_descriptor_set_khr      = nullptr;

    bool load_global(PFN_vkGetInstanceProcAddr gipa);
    bool load_instance(VkInstance inst);
    bool load_device(VkDevice dev);
};

} // namespace ps_vk
