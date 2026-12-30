#pragma once
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <string>
#include <stdexcept>
#include <android/log.h>

constexpr const char* kGameRoot = "/storage/emulated/0/nfsps";
inline void checkGameData() {
    const std::string root(kGameRoot);
    FILE* exe = std::fopen((root + "/nfs.exe").c_str(), "rb");
    if (!exe) throw std::runtime_error("Cannot read Internal storage/nfsps/nfs.exe; check files and storage permission");
    unsigned char magic[2]{};
    const size_t read = std::fread(magic, 1, 2, exe);
    std::fclose(exe);
    struct stat info{};
    if (read != 2 || magic[0] != 'M' || magic[1] != 'Z' ||
        stat((root + "/nfs.exe").c_str(), &info) || info.st_size != 28739656)  // nfs.exe (ProStreet v1.1, SHA-256 ee8a71c7...2f72)
        throw std::runtime_error("nfs.exe does not match the expected NFS ProStreet v1.1 image size/header");
    // ProStreet's data folders (shared storage is case-insensitive).
    for (const char* name : {"CARS", "FRONTEND", "GLOBAL", "LANGUAGES", "MOVIES", "NIS", "SOUND", "TRACKS"}) {
        const auto path = root + "/" + name;
        DIR* dir = opendir(path.c_str());
        if (!dir) throw std::runtime_error("Cannot read game directory: " + path);
        unsigned files = 0;
        while (auto* entry = readdir(dir)) if (entry->d_name[0] != '.') ++files;
        closedir(dir);
        if (!files) throw std::runtime_error("Empty game directory: " + path);
        __android_log_print(ANDROID_LOG_INFO, "NFSPS", "Data directory %s: %u entries", name, files);
    }
    __android_log_print(ANDROID_LOG_INFO, "NFSPS", "Game data readable at %s; executable header/size OK (guest not running)", kGameRoot);
}
