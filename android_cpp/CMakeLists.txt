cmake_minimum_required(VERSION 3.22)
project(NFSPSAndroid C CXX)

if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "This build targets Android arm64-v8a")
endif()

set(NFSPS_ROOT "C:/Project/nfsps-android")
set(PCRECOMP "${NFSPS_ROOT}/pcrecomp")
set(NFSU2_ROOT "${NFSPS_ROOT}/refs/nfsu2-recompiled")
set(DXVK_SOURCE "${NFSPS_ROOT}/build/dxvk-source")

add_library(native_app_glue STATIC "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
target_include_directories(native_app_glue PUBLIC "${ANDROID_NDK}/sources/android/native_app_glue")

set(DXVK_ANDROID_STATIC ON CACHE BOOL "Link into application" FORCE)
add_subdirectory("${NFSU2_ROOT}/ports/dxvk_android" "${CMAKE_CURRENT_BINARY_DIR}/dxvk")

# Collect all pre-compiled ARM64 guest object files (already built with NDK r27c -O1).
file(GLOB OBJ_GAME    "${NFSPS_ROOT}/build/obj_game/*.o")
list(FILTER OBJ_GAME EXCLUDE REGEX "recomp_dispatch\\.o$")
file(GLOB OBJ_CONT    "${NFSPS_ROOT}/build/obj_cont/*.o")
file(GLOB OBJ_SECUROM "${NFSPS_ROOT}/build/obj_securom/*.o")
file(GLOB OBJ_DIA2      "${NFSPS_ROOT}/build/obj_dia2/*.o")
file(GLOB OBJ_MISS_TEXT "${NFSPS_ROOT}/build/obj_miss_text/*.o")
file(GLOB OBJ_MISS_DIA  "${NFSPS_ROOT}/build/obj_miss_dia/*.o")
file(GLOB OBJ_MISS_DIA2 "${NFSPS_ROOT}/build/obj_miss_dia2/*.o")
file(GLOB OBJ_MISS_DIA3 "${NFSPS_ROOT}/build/obj_miss_dia3/*.o")
file(GLOB OBJ_DIA_REST  "${NFSPS_ROOT}/build/obj_dia_rest/*.o")
file(GLOB OBJ_TXT_CLS   "${NFSPS_ROOT}/build/obj_text_closure/*.o")
file(GLOB OBJ_DIA_CLS   "${NFSPS_ROOT}/build/obj_dia_closure/*.o")
file(GLOB OBJ_AST       "${NFSPS_ROOT}/build/obj_ast/*.o")
file(GLOB OBJ_BOOT_TEXT "${NFSPS_ROOT}/build/obj_boot_text/*.o")
file(GLOB OBJ_SERVER    "${NFSPS_ROOT}/build/obj_server/*.o")
file(GLOB OBJ_D3DX      "${NFSPS_ROOT}/build/obj_d3dx/*.o")
file(GLOB OBJ_D3DX_X    "${NFSPS_ROOT}/build/obj_d3dx_extra/*.o")
file(GLOB OBJ_SRV_X     "${NFSPS_ROOT}/build/obj_server_extra/*.o")
file(GLOB OBJ_ABK       "${NFSPS_ROOT}/build/obj_abk/*.o")
set(OBJ_DISPATCH      "${NFSPS_ROOT}/build/obj_merged/recomp_dispatch_all.o")

add_library(nfsps_android SHARED
    main.cpp
    guest_runtime.cpp
    d3d9_bridge.cpp
    vulkan_driver.cpp
    "${NFSPS_ROOT}/src_runtime/overrides_ps.c"
    "${NFSPS_ROOT}/src_runtime/widescreen_ps.c"
    "${NFSPS_ROOT}/src_runtime/abk_code.c"
    "${NFSPS_ROOT}/src_runtime/abk_dispatch.c"
    "${NFSPS_ROOT}/src_runtime/nfsps_compat.c"
    "${NFSPS_ROOT}/gen_abk/abk_blocks.c"
    ${OBJ_GAME}
    ${OBJ_CONT}
    ${OBJ_SECUROM}
    ${OBJ_DIA2}
    ${OBJ_MISS_TEXT}
    ${OBJ_MISS_DIA}
    ${OBJ_MISS_DIA2}
    ${OBJ_MISS_DIA3}
    ${OBJ_DIA_REST}
    ${OBJ_TXT_CLS}
    ${OBJ_DIA_CLS}
    ${OBJ_AST}
    ${OBJ_BOOT_TEXT}
    ${OBJ_SERVER}
    ${OBJ_D3DX}
    ${OBJ_D3DX_X}
    ${OBJ_SRV_X}
    ${OBJ_ABK}
    ${OBJ_DISPATCH}
)

target_include_directories(nfsps_android SYSTEM PRIVATE
    "${DXVK_SOURCE}/include/native"
    "${DXVK_SOURCE}/include/native/windows"
    "${DXVK_SOURCE}/include/native/directx"
)
target_include_directories(nfsps_android PRIVATE
    "${PCRECOMP}/runtime/recomp32"
    "${PCRECOMP}/runtime/win32hle"
    "${NFSPS_ROOT}/src_runtime"
    "${NFSU2_ROOT}/src/runtime"
)
target_compile_definitions(nfsps_android PRIVATE
    RECOMP_STRICT_ICALL
    VK_USE_PLATFORM_ANDROID_KHR
    NFS_SERVER_DLL
)
target_compile_features(nfsps_android PRIVATE cxx_std_17)
target_compile_options(nfsps_android PRIVATE
    -O2 -fno-strict-aliasing -ffp-contract=off -Wall -Wextra -Wno-missing-field-initializers
)
target_link_options(nfsps_android PRIVATE
    "-uANativeActivity_onCreate"
    "-Wl,-z,max-page-size=16384"
)
target_link_libraries(nfsps_android PRIVATE
    native_app_glue android log vulkan dxvk_android aaudio dl
)
