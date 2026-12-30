cmake_minimum_required(VERSION 3.22)
project(NFSPSOnlineAndroid C CXX)

if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "This build targets Android arm64-v8a")
endif()

set(NFSPS_ROOT "C:/Project/nfsps-android")
set(PS_ROOT "${NFSPS_ROOT}/ps_online")
set(RT_DIR "${PS_ROOT}/lifter/runtime")
set(LIFT_DIR "${NFSPS_ROOT}/out_ps_online/lift")
set(OBJ_LIFT_DIR "${NFSPS_ROOT}/out_ps_online/obj_lift")
set(ANDROID_CPP "${NFSPS_ROOT}/android_cpp")
set(DXVK_SOURCE "${NFSPS_ROOT}/build/dxvk-source")

add_library(native_app_glue STATIC "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
target_include_directories(native_app_glue PUBLIC "${ANDROID_NDK}/sources/android/native_app_glue")

# Reuse the LSE/ARMv8.2-a -O3 prebuilt static DXVK library (vk_native=0 rollback).
add_library(dxvk_android STATIC IMPORTED)
set_target_properties(dxvk_android PROPERTIES
    IMPORTED_LOCATION "${NFSPS_ROOT}/out_ps_online/dxvk_lse/libdxvk_android.a"
)

# Native Vulkan backend replacing DXVK 1.9.2b (vk_native=1).
add_library(ps_vk STATIC IMPORTED)
set_target_properties(ps_vk PROPERTIES
    IMPORTED_LOCATION "${NFSPS_ROOT}/out_ps_vk_arm64/libps_vk.a"
)

file(GLOB OBJ_LIFT "${OBJ_LIFT_DIR}/*.o")

set(RT_SOURCES
    "${RT_DIR}/aems.c"
    "${RT_DIR}/autotest.c"
    "${RT_DIR}/boot.c"
    "${RT_DIR}/com.c"
    "${RT_DIR}/coop.c"
    "${RT_DIR}/d3d9_hle.c"
    "${RT_DIR}/d3dx9_hle.c"
    "${RT_DIR}/d3dx_effect.c"
    "${RT_DIR}/dispatch.c"
    "${RT_DIR}/gamefixes.c"
    "${RT_DIR}/gpu_rec.c"
    "${RT_DIR}/hdfont.c"
    "${RT_DIR}/impargs.c"
    "${RT_DIR}/mem.c"
    "${RT_DIR}/platform_posix.c"
    "${RT_DIR}/seh_lifted.c"
    "${RT_DIR}/sh_wgsl.c"
    "${RT_DIR}/swrast.c"
    "${RT_DIR}/win32.c"
    "${RT_DIR}/winsock.c"
    "${PS_ROOT}/android/securom_tail.c"
    "${PS_ROOT}/android/securom_parity.c"
    "${PS_ROOT}/android/missing_stubs.c"
    "${PS_ROOT}/android/platform_android.c"
    "${PS_ROOT}/android/ps_render_engine.c"
    "${PS_ROOT}/android/dxvk_glue.cpp"
    "${ANDROID_CPP}/d3d9_bridge.cpp"
    "${ANDROID_CPP}/vulkan_driver.cpp"
)

add_library(nfsps_online SHARED ${RT_SOURCES} ${OBJ_LIFT})
target_include_directories(nfsps_online SYSTEM PRIVATE
    "${DXVK_SOURCE}/include/native"
    "${DXVK_SOURCE}/include/native/windows"
    "${DXVK_SOURCE}/include/native/directx"
)
target_include_directories(nfsps_online PRIVATE
    "${RT_DIR}"
    "${LIFT_DIR}"
    "${ANDROID_CPP}"
    "${NFSPS_ROOT}/ps_vk/include"
)
target_compile_definitions(nfsps_online PRIVATE VK_USE_PLATFORM_ANDROID_KHR NFSPS_ONLINE_TOUCH=1)
target_compile_features(nfsps_online PRIVATE cxx_std_17)
target_compile_options(nfsps_online PRIVATE
    -O3 -march=armv8.2-a -fno-strict-aliasing -fwrapv -fno-stack-protector
    -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fomit-frame-pointer -fvisibility=hidden -w
)
set_source_files_properties(
    "${RT_DIR}/d3dx_effect.c"
    "${RT_DIR}/dispatch.c"
    "${RT_DIR}/com.c"
    "${RT_DIR}/win32.c"
    "${PS_ROOT}/android/dxvk_glue.cpp"
    "${PS_ROOT}/android/ps_render_engine.c"
    "${ANDROID_CPP}/d3d9_bridge.cpp"
    PROPERTIES COMPILE_OPTIONS "-flto=thin"
)
target_link_libraries(nfsps_online PRIVATE
    native_app_glue ps_vk dxvk_android vulkan android log aaudio m dl
)
target_link_options(nfsps_online PRIVATE
    "-flto=thin" "-u" "ANativeActivity_onCreate" "-Wl,-z,max-page-size=16384"
)
