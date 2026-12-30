cmake_minimum_required(VERSION 3.18)
project(nfsps_archive C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -fvisibility=hidden")

# 1. Lean static zstd (decompress + compress disabled via minimal flags where supported)
set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZSTD_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ZSTD_MULTITHREAD_SUPPORT OFF CACHE BOOL "" FORCE)
set(ZSTD_LEGACY_SUPPORT OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../zstd-1.5.6/build/cmake" "${CMAKE_BINARY_DIR}/zstd")

# 2. Lean static liblzma (for .7z LZMA/LZMA2 & .tar.xz)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_XZ OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_XZDEC OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_LZMADEC OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_LZMAINFO OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_SCRIPTS OFF CACHE BOOL "" FORCE)
set(XZ_NLS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(XZ_THREADS "no" CACHE STRING "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../xz-5.6.3" "${CMAKE_BINARY_DIR}/xz")

# 3. Lean static libarchive with ZIP + TAR + RAR4/RAR5 (1 GiB dict) + 7z + ZSTD + LZMA/XZ + ZLIB
set(ENABLE_TEST OFF CACHE BOOL "" FORCE)
set(ENABLE_TAR OFF CACHE BOOL "" FORCE)
set(ENABLE_CAT OFF CACHE BOOL "" FORCE)
set(ENABLE_CPIO OFF CACHE BOOL "" FORCE)
set(ENABLE_UNZIP OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ENABLE_WERROR OFF CACHE BOOL "" FORCE)
set(ENABLE_ACL OFF CACHE BOOL "" FORCE)
set(ENABLE_XATTR OFF CACHE BOOL "" FORCE)
set(ENABLE_ICONV OFF CACHE BOOL "" FORCE)
set(ENABLE_LIBXML2 OFF CACHE BOOL "" FORCE)
set(ENABLE_EXPAT OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_LIBB2 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZ4 OFF CACHE BOOL "" FORCE)
set(ENABLE_ZSTD ON CACHE BOOL "" FORCE)
set(ENABLE_BZip2 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZMA ON CACHE BOOL "" FORCE)
set(ENABLE_LZO OFF CACHE BOOL "" FORCE)
set(ENABLE_PCREPOSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_PCRE2POSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_CNG OFF CACHE BOOL "" FORCE)
set(ENABLE_NETTLE OFF CACHE BOOL "" FORCE)
set(ENABLE_ZLIB ON CACHE BOOL "" FORCE)

# Tell libarchive's FindZSTD / FindLibLZMA to use our in-tree static targets
set(ZSTD_FOUND TRUE CACHE BOOL "" FORCE)
set(ZSTD_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../zstd-1.5.6/lib" CACHE PATH "" FORCE)
set(ZSTD_LIBRARY "libzstd_static" CACHE STRING "" FORCE)

set(LIBLZMA_FOUND TRUE CACHE BOOL "" FORCE)
set(LIBLZMA_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../xz-5.6.3/src/liblzma/api" CACHE PATH "" FORCE)
set(LIBLZMA_LIBRARY "liblzma" CACHE STRING "" FORCE)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../libarchive-3.7.7" "${CMAKE_BINARY_DIR}/libarchive")
target_include_directories(archive_static PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../zstd-1.5.6/lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/../xz-5.6.3/src/liblzma/api"
)
# Force in-tree static zstd + liblzma defines: libarchive's configure-time
# try_compile cannot link targets that haven't been built yet, which left
# HAVE_LIBZSTD / HAVE_LIBLZMA undefined (falling back to spawning CLI `zstd`).
target_compile_definitions(archive_static PRIVATE
    HAVE_LIBZSTD=1
    HAVE_ZSTD_H=1
    HAVE_ZSTD_compressStream=1
    HAVE_LIBLZMA=1
    HAVE_LZMA_H=1
)

add_library(nfsps_archive SHARED archive_jni.c)
target_include_directories(nfsps_archive PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../libarchive-3.7.7/libarchive"
)
target_link_options(nfsps_archive PRIVATE
    "-Wl,-z,max-page-size=16384"
    "-Wl,-z,common-page-size=16384"
)
target_link_libraries(nfsps_archive PRIVATE archive_static libzstd_static liblzma z log)
