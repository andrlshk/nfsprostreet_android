cmake_minimum_required(VERSION 3.22)
project(ps_vk LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ps_vk STATIC
    src/ps_vk_loader.cpp
    src/ps_vk_caps.cpp
    src/ps_vk_alloc.cpp
    src/ps_vk_ring.cpp
    src/ps_vk_pass_graph.cpp
    src/ps_vk_resources.cpp
    src/ps_vk_descriptors.cpp
    src/ps_vk_pipeline.cpp
    src/ps_vk_staging.cpp
    src/ps_vk_fx.cpp
    src/ps_vk_cmd_queue.cpp
    src/ps_vk_d3d9_router.cpp
    src/ps_vk_overlay.cpp
    src/ps_vk_device.cpp
    src/ps_vk_api.cpp
)

target_include_directories(ps_vk
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Standalone Vulkan dispatch via vkGetInstanceProcAddr (no hard libvulkan.so bind,
# so Turnip Mesa 27 loaded via libadrenotools.so stays isolated cleanly).
target_compile_definitions(ps_vk
    PUBLIC
        VK_NO_PROTOTYPES
        VK_USE_PLATFORM_ANDROID_KHR
)

target_compile_options(ps_vk
    PRIVATE
        -O3
        -flto=thin
        -march=armv8.2-a
        -Wall
        -Wextra
        -Werror
        -Wno-unused-parameter
        -Wno-missing-field-initializers
        -fno-exceptions
        -fno-rtti
)

target_link_libraries(ps_vk
    INTERFACE
        android
        log
        dl
)
