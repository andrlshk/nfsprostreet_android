// Pure NFS ProStreet (VC8 / nfs.exe + d3dx9_34.dll + server.dll) import shims.
// Cleanly covers every import missing from the base Win32/DXVK runtime without
// pulling in any Most Wanted or Underground code/addresses.
#include <sys/statvfs.h>
#include <sys/random.h>
#include <dirent.h>
#include <ctime>
#include <cstdarg>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace ps {

static std::string guestWideToUtf8(uint32_t va) {
    if (!va) return {};
    std::string out;
    for (uint32_t i = 0; i < 1024; ++i) {
        uint16_t ch = 0;
        std::memcpy(&ch, ptr(va + i * 2, 2), 2);
        if (!ch) break;
        if (ch < 0x80) out.push_back(char(ch));
        else if (ch < 0x800) {
            out.push_back(char(0xc0 | (ch >> 6)));
            out.push_back(char(0x80 | (ch & 0x3f)));
        } else {
            out.push_back(char(0xe0 | (ch >> 12)));
            out.push_back(char(0x80 | ((ch >> 6) & 0x3f)));
            out.push_back(char(0x80 | (ch & 0x3f)));
        }
    }
    return out;
}

static uint32_t writeGuestWide(uint32_t va, uint32_t maxChars, const std::string& s) {
    if (!va || !maxChars) return 0;
    uint32_t n = 0;
    for (unsigned char c : s) {
        if (n + 1 >= maxChars) break;
        uint16_t w = c;
        std::memcpy(ptr(va + n * 2, 2), &w, 2);
        ++n;
    }
    uint16_t z = 0;
    std::memcpy(ptr(va + n * 2, 2), &z, 2);
    return n;
}

static std::string formatGuestVaList(uint32_t fmtVa, uint32_t vaListVa) {
    std::string fmt = guestString(fmtVa);
    std::string out;
    uint32_t cur = vaListVa;
    auto next32 = [&]() -> uint32_t { uint32_t v = read32(cur); cur += 4; return v; };
    auto next64 = [&]() -> uint64_t { uint64_t lo = read32(cur); uint64_t hi = read32(cur + 4); cur += 8; return lo | (hi << 32); };
    for (size_t i = 0; i < fmt.size(); ++i) {
        if (fmt[i] != '%') { out.push_back(fmt[i]); continue; }
        size_t start = i++;
        if (i < fmt.size() && fmt[i] == '%') { out.push_back('%'); continue; }
        while (i < fmt.size() && std::strchr("-+ #0", fmt[i])) ++i;
        int width = -1, prec = -1;
        if (i < fmt.size() && fmt[i] == '*') { width = int(next32()); ++i; }
        else while (i < fmt.size() && std::isdigit(unsigned(fmt[i]))) ++i;
        if (i < fmt.size() && fmt[i] == '.') {
            ++i;
            if (i < fmt.size() && fmt[i] == '*') { prec = int(next32()); ++i; }
            else while (i < fmt.size() && std::isdigit(unsigned(fmt[i]))) ++i;
        }
        bool is64 = false, isShort = false;
        if (i < fmt.size() && fmt[i] == 'l') {
            if (i + 1 < fmt.size() && fmt[i + 1] == 'l') { is64 = true; i += 2; }
            else ++i;
        } else if (i < fmt.size() && fmt[i] == 'I') {
            if (i + 2 < fmt.size() && fmt[i + 1] == '6' && fmt[i + 2] == '4') { is64 = true; i += 3; }
            else if (i + 2 < fmt.size() && fmt[i + 1] == '3' && fmt[i + 2] == '2') { i += 3; }
            else ++i;
        } else if (i < fmt.size() && fmt[i] == 'h') { isShort = true; ++i; }
        if (i >= fmt.size()) break;
        char conv = fmt[i];
        std::string spec = fmt.substr(start, i - start + 1);
        // Normalize MSVC %I64 -> %ll for bionic snprintf
        size_t ipos = spec.find("I64");
        if (ipos != std::string::npos) spec.replace(ipos, 3, "ll");
        ipos = spec.find("I32");
        if (ipos != std::string::npos) spec.erase(ipos, 3);
        char buf[1024];
        int n = 0;
        if (conv == 's') {
            uint32_t sptr = next32();
            std::string sv = sptr ? guestString(sptr) : "(null)";
            if (width >= 0 && prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, prec, sv.c_str());
            else if (width >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, sv.c_str());
            else if (prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), prec, sv.c_str());
            else n = std::snprintf(buf, sizeof buf, spec.c_str(), sv.c_str());
        } else if (conv == 'S') {
            uint32_t sptr = next32();
            std::string sv = sptr ? guestWideToUtf8(sptr) : "(null)";
            n = std::snprintf(buf, sizeof buf, "%s", sv.c_str());
        } else if (conv == 'f' || conv == 'F' || conv == 'e' || conv == 'E' || conv == 'g' || conv == 'G') {
            uint64_t bits = next64(); double dv = 0; std::memcpy(&dv, &bits, 8);
            if (width >= 0 && prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, prec, dv);
            else if (width >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, dv);
            else if (prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), prec, dv);
            else n = std::snprintf(buf, sizeof buf, spec.c_str(), dv);
        } else if (conv == 'c') {
            int cv = int(next32() & 0xff);
            n = std::snprintf(buf, sizeof buf, spec.c_str(), cv);
        } else if (conv == 'p') {
            uint32_t pv = next32();
            n = std::snprintf(buf, sizeof buf, "%08x", pv);
        } else if (is64) {
            uint64_t uv = next64();
            if (width >= 0 && prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, prec, uv);
            else if (width >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, uv);
            else if (prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), prec, uv);
            else n = std::snprintf(buf, sizeof buf, spec.c_str(), uv);
        } else {
            uint32_t uv = next32();
            if (isShort) uv &= 0xffff;
            if (width >= 0 && prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, prec, uv);
            else if (width >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), width, uv);
            else if (prec >= 0) n = std::snprintf(buf, sizeof buf, spec.c_str(), prec, uv);
            else n = std::snprintf(buf, sizeof buf, spec.c_str(), uv);
        }
        if (n > 0) out.append(buf, std::min<size_t>(size_t(n), sizeof buf - 1));
    }
    return out;
}

static uint32_t writeCStringOut(uint32_t dst, uint32_t cap, const std::string& s) {
    if (!dst || !cap) return 0;
    size_t n = std::min<size_t>(s.size(), cap - 1);
    if (n) std::memcpy(ptr(dst, n), s.data(), n);
    *static_cast<char*>(ptr(dst + uint32_t(n), 1)) = 0;
    return uint32_t(n);
}

// --- Minimal FILE* and POSIX fd table for msvcr80/msvcrt ---
static std::map<uint32_t, FILE*> crtFiles;
static uint32_t nextCrtFile = 0xf0200010u;
static uint32_t crtIobBase = 0;
static std::map<int, int> crtFds;
static int nextCrtFd = 3;

static uint32_t ensureIob() {
    if (!crtIobBase) {
        crtIobBase = allocate(32 * 3); // 3 dummy FILE structs (stdin/stdout/stderr)
        std::memset(ptr(crtIobBase, 96), 0, 96);
    }
    return crtIobBase;
}
static FILE* getHostFile(uint32_t guestFile) {
    if (!guestFile) return nullptr;
    uint32_t iob = ensureIob();
    if (guestFile == iob) return stdin;
    if (guestFile == iob + 32) return stdout;
    if (guestFile == iob + 64) return stderr;
    auto it = crtFiles.find(guestFile);
    return it == crtFiles.end() ? nullptr : it->second;
}

static std::vector<uint32_t> onexitList;
static uint32_t pFmodeCell = 0, pCommodeCell = 0, initenvCell = 0;
static std::map<uint32_t, std::pair<uint32_t, uint32_t>> alignedAllocs; // aligned -> {raw, size}

// --- CRT startup / lifecycle ---
void crt_noop0() { ret(0, 0); }
void crt_encode_decode_ptr() { ret(arg(0), 0); }
void crt_getmainargs() {
    static uint32_t argvVa = 0, arg0Va = 0, envVa = 0;
    if (!argvVa) {
        const char* exe = "C:\\nfsps\\nfs.exe";
        arg0Va = allocate(uint32_t(std::strlen(exe) + 1));
        std::memcpy(ptr(arg0Va, std::strlen(exe) + 1), exe, std::strlen(exe) + 1);
        argvVa = allocate(8);
        write32(argvVa, arg0Va);
        write32(argvVa + 4, 0);
        envVa = allocate(4);
        write32(envVa, 0);
    }
    if (arg(0)) write32(arg(0), 1);       // argc
    if (arg(1)) write32(arg(1), argvVa);  // argv
    if (arg(2)) write32(arg(2), envVa);   // envp
    ret(0, 0);
}
void crt_initterm_e() {
    uint32_t begin = arg(0), end = arg(1);
    for (uint32_t p = begin; p < end; p += 4) {
        if (uint32_t fn = read32(p)) {
            uint32_t rc = callGuest(fn, {});
            if (rc) { ret(rc, 0); return; }
        }
    }
    ret(0, 0);
}
void crt_p_fmode() { if (!pFmodeCell) { pFmodeCell = allocate(4); write32(pFmodeCell, 0x8000); } ret(pFmodeCell, 0); }
void crt_p_commode() { if (!pCommodeCell) { pCommodeCell = allocate(4); write32(pCommodeCell, 0); } ret(pCommodeCell, 0); }
void crt_onexit() { uint32_t fn = arg(0); if (fn) onexitList.push_back(fn); ret(fn, 0); }
void crt_dllonexit() { uint32_t fn = arg(0); ret(fn, 0); }
void crt_cexit() {
    while (!onexitList.empty()) { uint32_t fn = onexitList.back(); onexitList.pop_back(); callGuest(fn, {}); }
    ret(0, 0);
}
void crt_exit() { throw GuestStop("CRT _exit(" + std::to_string(int32_t(arg(0))) + ")"); }
void crt_abort() { throw GuestStop("CRT abort() from " + hex(g_cur_func)); }
void crt_amsg_exit() { throw GuestStop("CRT _amsg_exit(" + std::to_string(int32_t(arg(0))) + ")"); }
void crt_iob_func() { ret(ensureIob(), 0); }
void crt_controlfp_s() {
    uint32_t cur = arg(0), val = arg(1), mask = arg(2);
    g_fpu_cw = uint16_t((g_fpu_cw & ~mask) | (val & mask));
    if (cur) write32(cur, g_fpu_cw);
    ret(0, 0);
}
void crt_clearfp() { uint32_t prev = g_fpu_cw; ret(prev, 0); }
void crt_control87() { uint32_t val = arg(0), mask = arg(1); g_fpu_cw = uint16_t((g_fpu_cw & ~mask) | (val & mask)); ret(g_fpu_cw, 0); }

// --- Memory & strings ---
void crt_memcpy() { if (arg(2)) std::memcpy(ptr(arg(0), arg(2)), ptr(arg(1), arg(2)), arg(2)); ret(arg(0), 0); }
void crt_memset() { if (arg(2)) std::memset(ptr(arg(0), arg(2)), int(arg(1) & 0xff), arg(2)); ret(arg(0), 0); }
void crt_memcmp() { int r = arg(2) ? std::memcmp(ptr(arg(0), arg(2)), ptr(arg(1), arg(2)), arg(2)) : 0; ret(uint32_t(r < 0 ? -1 : r > 0 ? 1 : 0), 0); }
void crt_memcpy_s() {
    uint32_t dst = arg(0), dsz = arg(1), src = arg(2), cnt = arg(3);
    if (!cnt) { ret(0, 0); return; }
    if (!dst || !src || cnt > dsz) { ret(22, 0); return; }
    std::memcpy(ptr(dst, cnt), ptr(src, cnt), cnt); ret(0, 0);
}
void crt_memmove_s() {
    uint32_t dst = arg(0), dsz = arg(1), src = arg(2), cnt = arg(3);
    if (!cnt) { ret(0, 0); return; }
    if (!dst || !src || cnt > dsz) { ret(22, 0); return; }
    std::memmove(ptr(dst, cnt), ptr(src, cnt), cnt); ret(0, 0);
}
void crt_aligned_malloc() {
    uint32_t sz = arg(0), align = std::max<uint32_t>(arg(1), 16u);
    uint32_t raw = heaps->alloc(msvcrtHeap(), 0, sz + align + 4);
    if (!raw) { ret(0, 0); return; }
    uint32_t aligned = (raw + align - 1u) & ~(align - 1u);
    alignedAllocs[aligned] = {raw, sz};
    ret(aligned, 0);
}
void crt_aligned_free() {
    auto it = alignedAllocs.find(arg(0));
    if (it != alignedAllocs.end()) { heaps->free(msvcrtHeap(), it->second.first); alignedAllocs.erase(it); }
    ret(0, 0);
}
void crt_strlen() { ret(uint32_t(guestString(arg(0)).size()), 0); }
void crt_strcpy() { auto s = guestString(arg(1)); std::memcpy(ptr(arg(0), s.size() + 1), s.c_str(), s.size() + 1); ret(arg(0), 0); }
void crt_strcpy_s() {
    uint32_t dst = arg(0), dsz = arg(1), src = arg(2);
    if (!dst || !dsz || !src) { ret(22, 0); return; }
    auto s = guestString(src);
    if (s.size() + 1 > dsz) { *static_cast<char*>(ptr(dst, 1)) = 0; ret(34, 0); return; }
    std::memcpy(ptr(dst, s.size() + 1), s.c_str(), s.size() + 1); ret(0, 0);
}
void crt_strncpy() {
    uint32_t dst = arg(0), src = arg(1), n = arg(2);
    auto s = guestString(src);
    size_t copy = std::min<size_t>(s.size(), n);
    if (copy) std::memcpy(ptr(dst, copy), s.data(), copy);
    if (copy < n) std::memset(ptr(dst + uint32_t(copy), n - copy), 0, n - copy);
    ret(dst, 0);
}
void crt_strncpy_s() {
    uint32_t dst = arg(0), dsz = arg(1), src = arg(2), cnt = arg(3);
    if (!dst || !dsz) { ret(22, 0); return; }
    auto s = src ? guestString(src) : std::string{};
    size_t maxc = (cnt == UINT32_MAX) ? (dsz - 1) : std::min<size_t>(cnt, dsz - 1);
    size_t copy = std::min(s.size(), maxc);
    if (copy) std::memcpy(ptr(dst, copy), s.data(), copy);
    *static_cast<char*>(ptr(dst + uint32_t(copy), 1)) = 0;
    ret(0, 0);
}
void crt_strcat() {
    auto d = guestString(arg(0)), s = guestString(arg(1));
    std::memcpy(ptr(arg(0) + uint32_t(d.size()), s.size() + 1), s.c_str(), s.size() + 1);
    ret(arg(0), 0);
}
void crt_strncat() {
    auto d = guestString(arg(0)), s = guestString(arg(1));
    size_t copy = std::min<size_t>(s.size(), arg(2));
    if (copy) std::memcpy(ptr(arg(0) + uint32_t(d.size()), copy), s.data(), copy);
    *static_cast<char*>(ptr(arg(0) + uint32_t(d.size() + copy), 1)) = 0;
    ret(arg(0), 0);
}
void crt_strcmp() { int r = guestString(arg(0)).compare(guestString(arg(1))); ret(uint32_t(r < 0 ? -1 : r > 0 ? 1 : 0), 0); }
void crt_strcoll() { crt_strcmp(); }
void crt_strncmp() {
    uint32_t n = arg(2);
    auto a = guestString(arg(0)), b = guestString(arg(1));
    if (a.size() > n) a.resize(n);
    if (b.size() > n) b.resize(n);
    int r = a.compare(b); ret(uint32_t(r < 0 ? -1 : r > 0 ? 1 : 0), 0);
}
void crt_strnicmp() {
    uint32_t n = arg(2);
    auto a = lower(guestString(arg(0))), b = lower(guestString(arg(1)));
    if (a.size() > n) a.resize(n);
    if (b.size() > n) b.resize(n);
    int r = a.compare(b); ret(uint32_t(r < 0 ? -1 : r > 0 ? 1 : 0), 0);
}
void crt_strrchr() {
    uint32_t p = arg(0); char ch = char(arg(1));
    uint32_t last = 0;
    for (uint32_t i = 0;; ++i) {
        char c = *static_cast<char*>(ptr(p + i, 1));
        if (c == ch) last = p + i;
        if (!c) break;
    }
    ret(last, 0);
}
void crt_strstr() {
    auto hay = guestString(arg(0)), needle = guestString(arg(1));
    if (needle.empty()) { ret(arg(0), 0); return; }
    auto pos = hay.find(needle);
    ret(pos == std::string::npos ? 0u : arg(0) + uint32_t(pos), 0);
}
void crt_strcspn() {
    auto s = guestString(arg(0)), rej = guestString(arg(1));
    auto pos = s.find_first_of(rej);
    ret(pos == std::string::npos ? uint32_t(s.size()) : uint32_t(pos), 0);
}
void crt_strpbrk() {
    auto s = guestString(arg(0)), acc = guestString(arg(1));
    auto pos = s.find_first_of(acc);
    ret(pos == std::string::npos ? 0u : arg(0) + uint32_t(pos), 0);
}
static uint32_t crtStrtokState = 0;
void crt_strtok() {
    uint32_t s = arg(0) ? arg(0) : crtStrtokState;
    if (!s) { ret(0, 0); return; }
    auto delim = guestString(arg(1));
    while (char c = *static_cast<char*>(ptr(s, 1))) {
        if (delim.find(c) == std::string::npos) break;
        ++s;
    }
    if (!*static_cast<char*>(ptr(s, 1))) { crtStrtokState = 0; ret(0, 0); return; }
    uint32_t tok = s;
    while (char c = *static_cast<char*>(ptr(s, 1))) {
        if (delim.find(c) != std::string::npos) {
            *static_cast<char*>(ptr(s, 1)) = 0;
            crtStrtokState = s + 1;
            ret(tok, 0); return;
        }
        ++s;
    }
    crtStrtokState = 0; ret(tok, 0);
}
void crt_strtol() {
    auto s = guestString(arg(0));
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, int(arg(2)));
    if (arg(1)) write32(arg(1), arg(0) + uint32_t(end - s.c_str()));
    ret(uint32_t(int32_t(v)), 0);
}
void crt_strtoul() {
    auto s = guestString(arg(0));
    char* end = nullptr;
    unsigned long v = std::strtoul(s.c_str(), &end, int(arg(2)));
    if (arg(1)) write32(arg(1), arg(0) + uint32_t(end - s.c_str()));
    ret(uint32_t(v), 0);
}
void crt_strtod() {
    auto s = guestString(arg(0));
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (arg(1)) write32(arg(1), arg(0) + uint32_t(end - s.c_str()));
    retDouble(v);
}
void crt_ltoa() {
    int32_t v = int32_t(arg(0)); uint32_t out = arg(1); int radix = int(arg(2));
    char buf[64]{};
    if (radix == 16) std::snprintf(buf, sizeof buf, "%x", uint32_t(v));
    else if (radix == 8) std::snprintf(buf, sizeof buf, "%o", uint32_t(v));
    else std::snprintf(buf, sizeof buf, "%d", v);
    std::memcpy(ptr(out, std::strlen(buf) + 1), buf, std::strlen(buf) + 1);
    ret(out, 0);
}
void crt_itoa_s() {
    int32_t v = int32_t(arg(0)); uint32_t out = arg(1), sz = arg(2); int radix = int(arg(3));
    char buf[64]{};
    if (radix == 16) std::snprintf(buf, sizeof buf, "%x", uint32_t(v));
    else std::snprintf(buf, sizeof buf, "%d", v);
    if (std::strlen(buf) + 1 > sz) { ret(34, 0); return; }
    std::memcpy(ptr(out, std::strlen(buf) + 1), buf, std::strlen(buf) + 1);
    ret(0, 0);
}
void crt_sprintf() {
    auto s = formatGuestVaList(arg(1), g_esp + 12);
    std::memcpy(ptr(arg(0), s.size() + 1), s.c_str(), s.size() + 1);
    ret(uint32_t(s.size()), 0);
}
void crt_snprintf() {
    uint32_t dst = arg(0), cap = arg(1);
    auto s = formatGuestVaList(arg(2), g_esp + 16);
    if (dst && cap) writeCStringOut(dst, cap, s);
    ret(s.size() < cap ? uint32_t(s.size()) : UINT32_MAX, 0);
}
void crt_sprintf_s() {
    uint32_t dst = arg(0), cap = arg(1);
    auto s = formatGuestVaList(arg(2), g_esp + 16);
    if (dst && cap) writeCStringOut(dst, cap, s);
    ret(uint32_t(std::min<size_t>(s.size(), cap ? cap - 1 : 0)), 0);
}
void crt_vsprintf() {
    auto s = formatGuestVaList(arg(1), arg(2));
    std::memcpy(ptr(arg(0), s.size() + 1), s.c_str(), s.size() + 1);
    ret(uint32_t(s.size()), 0);
}
void crt_vsprintf_s() {
    uint32_t dst = arg(0), cap = arg(1);
    auto s = formatGuestVaList(arg(2), arg(3));
    if (dst && cap) writeCStringOut(dst, cap, s);
    ret(uint32_t(std::min<size_t>(s.size(), cap ? cap - 1 : 0)), 0);
}
void crt_vscprintf() { auto s = formatGuestVaList(arg(0), arg(1)); ret(uint32_t(s.size()), 0); }
void crt_vsnwprintf() {
    uint32_t dst = arg(0), cap = arg(1);
    std::string fmt = guestWideToUtf8(arg(2));
    writeGuestWide(dst, cap, fmt);
    ret(uint32_t(std::min<size_t>(fmt.size(), cap ? cap - 1 : 0)), 0);
}
void crt_printf() {
    auto s = formatGuestVaList(arg(0), g_esp + 8);
    NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSPS", "stdout: %s", s.c_str());
    ret(uint32_t(s.size()), 0);
}
void crt_fprintf() {
    auto s = formatGuestVaList(arg(1), g_esp + 12);
    FILE* f = getHostFile(arg(0));
    if (f && f != stdout && f != stderr && f != stdin) {
        std::fwrite(s.data(), 1, s.size(), f);
    } else {
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSPS", "stdio: %s", s.c_str());
    }
    ret(uint32_t(s.size()), 0);
}
void crt_sscanf() {
    auto input = guestString(arg(0)), fmt = guestString(arg(1));
    // Support common integer/float/string sscanf patterns cleanly.
    uint32_t cur = g_esp + 12;
    int assigned = 0;
    size_t ip = 0;
    for (size_t fp = 0; fp < fmt.size(); ++fp) {
        if (std::isspace(unsigned(fmt[fp]))) { while (ip < input.size() && std::isspace(unsigned(input[ip]))) ++ip; continue; }
        if (fmt[fp] != '%') { if (ip >= input.size() || input[ip] != fmt[fp]) break; ++ip; continue; }
        ++fp;
        bool star = false;
        if (fp < fmt.size() && fmt[fp] == '*') { star = true; ++fp; }
        while (fp < fmt.size() && std::isdigit(unsigned(fmt[fp]))) ++fp;
        if (fp < fmt.size() && (fmt[fp] == 'l' || fmt[fp] == 'h')) ++fp;
        if (fp >= fmt.size()) break;
        char c = fmt[fp];
        char* end = nullptr;
        if (c == 'd' || c == 'i' || c == 'u' || c == 'x' || c == 'X') {
            int base = (c == 'x' || c == 'X') ? 16 : (c == 'i' ? 0 : 10);
            long v = std::strtol(input.c_str() + ip, &end, base);
            if (end == input.c_str() + ip) break;
            ip = size_t(end - input.c_str());
            if (!star) { write32(read32(cur), uint32_t(v)); cur += 4; ++assigned; }
        } else if (c == 'f' || c == 'g' || c == 'e') {
            double v = std::strtod(input.c_str() + ip, &end);
            if (end == input.c_str() + ip) break;
            ip = size_t(end - input.c_str());
            if (!star) { float fv = float(v); uint32_t bits; std::memcpy(&bits, &fv, 4); write32(read32(cur), bits); cur += 4; ++assigned; }
        } else if (c == 's') {
            while (ip < input.size() && std::isspace(unsigned(input[ip]))) ++ip;
            size_t st = ip;
            while (ip < input.size() && !std::isspace(unsigned(input[ip]))) ++ip;
            if (ip == st) break;
            if (!star) {
                uint32_t out = read32(cur); cur += 4;
                std::string tok = input.substr(st, ip - st);
                std::memcpy(ptr(out, tok.size() + 1), tok.c_str(), tok.size() + 1);
                ++assigned;
            }
        } else break;
    }
    ret(uint32_t(assigned), 0);
}
void crt_getenv() { ret(0, 0); }
void crt_bsearch() {
    uint32_t key = arg(0), base = arg(1), nmemb = arg(2), size = arg(3), cmp = arg(4);
    uint32_t lo = 0, hi = nmemb;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        uint32_t elem = base + mid * size;
        int32_t r = int32_t(callGuest(cmp, {key, elem}));
        if (r == 0) { ret(elem, 0); return; }
        if (r < 0) hi = mid; else lo = mid + 1;
    }
    ret(0, 0);
}
void crt_abs() { int32_t v = int32_t(arg(0)); ret(uint32_t(v < 0 ? -v : v), 0); }
void crt_cos() { retDouble(std::cos(guestDouble(g_esp + 4))); }
void crt_sqrt() { retDouble(std::sqrt(guestDouble(g_esp + 4))); }
double crtSinFn(double x) { return std::sin(x); }
double crtCosFn(double x) { return std::cos(x); }
double crtTanFn(double x) { return std::tan(x); }
double crtAtanFn(double x) { return std::atan(x); }
double crtAtan2Fn(double x, double y) { return std::atan2(x, y); }
double crtLogFn(double x) { return std::log(x); }
double crtLog10Fn(double x) { return std::log10(x); }

// --- File & directory CRT ---
void crt_fopen() {
    auto path = gamePath(guestString(arg(0)), false);
    auto mode = guestString(arg(1));
    FILE* f = std::fopen(path.c_str(), mode.c_str());
    if (!f) { ret(0, 0); return; }
    uint32_t h = nextCrtFile++;
    crtFiles[h] = f;
    ret(h, 0);
}
void crt_fclose() {
    auto it = crtFiles.find(arg(0));
    if (it == crtFiles.end()) { ret(UINT32_MAX, 0); return; }
    int rc = std::fclose(it->second); crtFiles.erase(it);
    ret(uint32_t(rc), 0);
}
void crt_fread() {
    FILE* f = getHostFile(arg(3));
    uint64_t tot = uint64_t(arg(1)) * arg(2);
    if (!f || !tot) { ret(0, 0); return; }
    size_t n = std::fread(ptr(arg(0), tot), arg(1), arg(2), f);
    ret(uint32_t(n), 0);
}
void crt_fwrite() {
    FILE* f = getHostFile(arg(3));
    uint64_t tot = uint64_t(arg(1)) * arg(2);
    if (!f || !tot) { ret(0, 0); return; }
    if (f == stdout || f == stderr) {
        std::string s(static_cast<const char*>(ptr(arg(0), tot)), size_t(tot));
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSPS", "stdio: %s", s.c_str());
        ret(arg(2), 0); return;
    }
    size_t n = std::fwrite(ptr(arg(0), tot), arg(1), arg(2), f);
    ret(uint32_t(n), 0);
}
void crt_fseek() {
    FILE* f = getHostFile(arg(0));
    if (!f) { ret(UINT32_MAX, 0); return; }
    ret(uint32_t(std::fseek(f, int32_t(arg(1)), int(arg(2)))), 0);
}
void crt_fflush() { FILE* f = getHostFile(arg(0)); ret(f ? uint32_t(std::fflush(f)) : 0u, 0); }
void crt_rename() {
    auto a = gamePath(guestString(arg(0)), false), b = gamePath(guestString(arg(1)), false);
    ret(uint32_t(std::rename(a.c_str(), b.c_str())), 0);
}
void crt_remove() { auto a = gamePath(guestString(arg(0)), false); ret(uint32_t(std::remove(a.c_str())), 0); }
void crt_chmod() { auto a = gamePath(guestString(arg(0)), false); ret(uint32_t(::chmod(a.c_str(), int(arg(1) & 0777))), 0); }
void crt_mkdir() { auto a = gamePath(guestString(arg(0)), false); ret(uint32_t(::mkdir(a.c_str(), 0755)), 0); }
void crt_rmdir() { auto a = gamePath(guestString(arg(0)), false); ret(uint32_t(::rmdir(a.c_str())), 0); }
void crt_getcwd() { writeCStringOut(arg(0), arg(1), "C:\\nfsps"); ret(arg(0), 0); }
void crt_getdrive() { ret(3, 0); } // C:
void crt_fullpath() {
    auto s = guestString(arg(1));
    if (s.find(':') == std::string::npos) s = "C:\\nfsps\\" + s;
    uint32_t dst = arg(0) ? arg(0) : heaps->alloc(msvcrtHeap(), 0, uint32_t(s.size() + 1));
    if (dst) writeCStringOut(dst, arg(0) ? arg(2) : uint32_t(s.size() + 1), s);
    ret(dst, 0);
}
void crt_getdiskfree() {
    uint32_t out = arg(1);
    if (out) { write32(out, 1024 * 1024); write32(out + 4, 1024 * 1024); write32(out + 8, 8); write32(out + 12, 512); }
    ret(0, 0);
}
void crt_open() {
    auto path = gamePath(guestString(arg(0)), false);
    int oflag = int(arg(1));
    int pflags = (oflag & 3); // O_RDONLY/WRONLY/RDWR match
    if (oflag & 0x0100) pflags |= O_CREAT;
    if (oflag & 0x0200) pflags |= O_TRUNC;
    if (oflag & 0x0008) pflags |= O_APPEND;
    int fd = ::open(path.c_str(), pflags, 0644);
    if (fd < 0) { ret(UINT32_MAX, 0); return; }
    int gfd = nextCrtFd++; crtFds[gfd] = fd; ret(uint32_t(gfd), 0);
}
void crt_close() {
    auto it = crtFds.find(int(arg(0)));
    if (it == crtFds.end()) { ret(UINT32_MAX, 0); return; }
    int rc = ::close(it->second); crtFds.erase(it); ret(uint32_t(rc), 0);
}
void crt_read() {
    auto it = crtFds.find(int(arg(0))); if (it == crtFds.end()) { ret(UINT32_MAX, 0); return; }
    ssize_t n = ::read(it->second, ptr(arg(1), arg(2)), arg(2)); ret(uint32_t(n), 0);
}
void crt_write() {
    auto it = crtFds.find(int(arg(0))); if (it == crtFds.end()) { ret(UINT32_MAX, 0); return; }
    ssize_t n = ::write(it->second, ptr(arg(1), arg(2)), arg(2)); ret(uint32_t(n), 0);
}
void crt_lseek() {
    auto it = crtFds.find(int(arg(0))); if (it == crtFds.end()) { ret(UINT32_MAX, 0); return; }
    off_t p = ::lseek(it->second, int32_t(arg(1)), int(arg(2))); ret(uint32_t(p), 0);
}
void crt_filelength() {
    auto it = crtFds.find(int(arg(0))); struct stat st{};
    if (it == crtFds.end() || ::fstat(it->second, &st)) { ret(UINT32_MAX, 0); return; }
    ret(uint32_t(st.st_size), 0);
}
void crt_findfirst() { ret(UINT32_MAX, 0); } // fallback: no matching files
void crt_findnext() { ret(UINT32_MAX, 0); }
void crt_findclose() { ret(0, 0); }
void crt_tempnam() {
    static int seq = 0;
    std::string p = "C:\\nfsps\\tmp_" + std::to_string(++seq);
    uint32_t va = heaps->alloc(msvcrtHeap(), 0, uint32_t(p.size() + 1));
    if (va) std::memcpy(ptr(va, p.size() + 1), p.c_str(), p.size() + 1);
    ret(va, 0);
}

// --- Time ---
static uint32_t crtTmCell = 0;
static uint32_t writeGuestTm(const std::tm& t) {
    if (!crtTmCell) crtTmCell = allocate(36);
    int32_t fields[9] = {t.tm_sec, t.tm_min, t.tm_hour, t.tm_mday, t.tm_mon, t.tm_year, t.tm_wday, t.tm_yday, t.tm_isdst};
    std::memcpy(ptr(crtTmCell, 36), fields, 36);
    return crtTmCell;
}
void crt_clock() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    ret(uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(now).count()), 0);
}
void crt_time64() {
    int64_t t = int64_t(std::time(nullptr));
    if (arg(0)) { write32(arg(0), uint32_t(t)); write32(arg(0) + 4, uint32_t(uint64_t(t) >> 32)); }
    g_edx = uint32_t(uint64_t(t) >> 32);
    ret(uint32_t(t), 0);
}
void crt_ftime64() {
    auto now = std::chrono::system_clock::now().time_since_epoch();
    int64_t ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    int64_t s = ms / 1000; uint16_t rem = uint16_t(ms % 1000);
    uint32_t out = arg(0);
    write32(out, uint32_t(s)); write32(out + 4, uint32_t(uint64_t(s) >> 32));
    std::memcpy(ptr(out + 8, 2), &rem, 2);
    std::memset(ptr(out + 10, 6), 0, 6);
    ret(0, 0);
}
void crt_localtime64() {
    uint32_t p = arg(0);
    int64_t t = int64_t(uint64_t(read32(p)) | (uint64_t(read32(p + 4)) << 32));
    time_t tt = time_t(t); std::tm tm{}; localtime_r(&tt, &tm);
    ret(writeGuestTm(tm), 0);
}
void crt_localtime32() {
    time_t tt = time_t(int32_t(read32(arg(0)))); std::tm tm{}; localtime_r(&tt, &tm);
    ret(writeGuestTm(tm), 0);
}
void crt_gmtime64() {
    uint32_t p = arg(0);
    int64_t t = int64_t(uint64_t(read32(p)) | (uint64_t(read32(p + 4)) << 32));
    time_t tt = time_t(t); std::tm tm{}; gmtime_r(&tt, &tm);
    ret(writeGuestTm(tm), 0);
}
void crt_mktime64() {
    int32_t f[9]; std::memcpy(f, ptr(arg(0), 36), 36);
    std::tm tm{}; tm.tm_sec = f[0]; tm.tm_min = f[1]; tm.tm_hour = f[2]; tm.tm_mday = f[3];
    tm.tm_mon = f[4]; tm.tm_year = f[5]; tm.tm_isdst = f[8];
    int64_t t = int64_t(std::mktime(&tm));
    g_edx = uint32_t(uint64_t(t) >> 32);
    ret(uint32_t(t), 0);
}
void crt_mkgmtime64() {
    int32_t f[9]; std::memcpy(f, ptr(arg(0), 36), 36);
    std::tm tm{}; tm.tm_sec = f[0]; tm.tm_min = f[1]; tm.tm_hour = f[2]; tm.tm_mday = f[3];
    tm.tm_mon = f[4]; tm.tm_year = f[5];
    int64_t t = int64_t(timegm(&tm));
    g_edx = uint32_t(uint64_t(t) >> 32);
    ret(uint32_t(t), 0);
}
void crt_difftime64() {
    int64_t t1 = int64_t(uint64_t(read32(g_esp + 4)) | (uint64_t(read32(g_esp + 8)) << 32));
    int64_t t0 = int64_t(uint64_t(read32(g_esp + 12)) | (uint64_t(read32(g_esp + 16)) << 32));
    retDouble(double(t1 - t0));
}
void crt_asctime() {
    static uint32_t cell = 0;
    if (!cell) cell = allocate(32);
    int32_t f[9]; std::memcpy(f, ptr(arg(0), 36), 36);
    std::tm tm{}; tm.tm_sec = f[0]; tm.tm_min = f[1]; tm.tm_hour = f[2]; tm.tm_mday = f[3];
    tm.tm_mon = f[4]; tm.tm_year = f[5]; tm.tm_wday = f[6]; tm.tm_yday = f[7];
    char buf[32]{}; asctime_r(&tm, buf);
    std::memcpy(ptr(cell, 32), buf, 32); ret(cell, 0);
}
void crt_strtime() {
    time_t now = std::time(nullptr); std::tm tm{}; localtime_r(&now, &tm);
    char buf[16]{}; std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    std::memcpy(ptr(arg(0), 9), buf, 9); ret(arg(0), 0);
}
void crt_strdate() {
    time_t now = std::time(nullptr); std::tm tm{}; localtime_r(&now, &tm);
    char buf[16]{}; std::snprintf(buf, sizeof buf, "%02d/%02d/%02d", tm.tm_mon + 1, tm.tm_mday, tm.tm_year % 100);
    std::memcpy(ptr(arg(0), 9), buf, 9); ret(arg(0), 0);
}

// --- CRT Threads ---
void crt_beginthreadex() {
    // _beginthreadex(sec, stack, start, arglist, flags, thrdaddr) -> cdecl, same arg order as CreateThread!
    reapGuestThreads();
    uint32_t flags = arg(4), idOut = arg(5);
    auto thread = std::make_shared<GuestThread>();
    thread->id = nextThreadId++;
    thread->handle = nextThreadHandle++;
    thread->start = arg(2);
    thread->parameter = arg(3);
    thread->suspended = (flags & 4) ? 1 : 0;
    if (!recomp_lookup(thread->start) && !recomp_lookup_manual(thread->start) && !recomp_lookup_import(thread->start)) {
        lastError = 87; ret(0, 0); return;
    }
    thread->stack = allocate(4u << 20);
    thread->tib = allocate(4096);
    initGuestTib(thread->tib, thread->stack, thread->stack + (4u << 20), thread->id);
    pthread_attr_t attr;
    int err = pthread_attr_init(&attr);
    if (!err) {
        err = pthread_attr_setstacksize(&attr, 64u << 20);
        if (!err) err = pthread_create(&thread->native, &attr, guestThreadEntry, thread.get());
        pthread_attr_destroy(&attr);
    }
    if (err) {
        heaps->free(GuestHeaps::process, thread->stack);
        heaps->free(GuestHeaps::process, thread->tib);
        lastError = 8; ret(0, 0); return;
    }
    thread->started = true;
    guestThreads.push_back(thread);
    threadHandles.emplace(thread->handle, thread);
    if (idOut) write32(idOut, thread->id);
    ret(thread->handle, 0);
}
void crt_endthreadex() {
    throw GuestStop("Thread _endthreadex(" + std::to_string(arg(0)) + ")");
}

// --- C++ EH / RTTI / MSVC8 std::exception / std::basic_string ---
void crt_exc_handler() { ret(1, 0); } // ExceptionContinueSearch
void crt_cxx_throw() { throw GuestStop("Guest C++ throw obj=" + hex(arg(0)) + " info=" + hex(arg(1)) + " from " + hex(g_cur_func)); }
void crt_rtdynamic_cast() { ret(arg(0), 0); } // best-effort pass-through if ever invoked
void crt_std_exc_ctor() {
    uint32_t self = g_ecx;
    write32(self, 0); write32(self + 4, 0); write32(self + 8, 0);
    ret(self, 0);
}
void crt_std_exc_copy() {
    uint32_t self = g_ecx, other = arg(0);
    std::memcpy(ptr(self, 12), ptr(other, 12), 12);
    ret(self, 1);
}
void crt_std_exc_dtor() { ret(0, 0); }
void crt_setjmp3() { ret(0, 0); }
void crt_longjmp() { throw GuestStop("Guest longjmp(" + hex(arg(0)) + ", " + std::to_string(int32_t(arg(1))) + ")"); }

// MSVC8 std::basic_string<char> layout (28 bytes): +0 proxy/pad, +4 buf[16] or heap ptr, +20 size, +24 res
static void msvc8StrSet(uint32_t self, const std::string& s) {
    std::memset(ptr(self, 28), 0, 28);
    if (s.size() < 16) {
        if (!s.empty()) std::memcpy(ptr(self + 4, s.size()), s.data(), s.size());
        write32(self + 20, uint32_t(s.size()));
        write32(self + 24, 15u);
    } else {
        uint32_t cap = uint32_t((s.size() + 15) & ~size_t(15));
        uint32_t buf = heaps->alloc(msvcrtHeap(), 0, cap + 1);
        std::memcpy(ptr(buf, s.size() + 1), s.c_str(), s.size() + 1);
        write32(self + 4, buf);
        write32(self + 20, uint32_t(s.size()));
        write32(self + 24, cap);
    }
}
static std::string msvc8StrGet(uint32_t self) {
    uint32_t sz = read32(self + 20), res = read32(self + 24);
    uint32_t data = res >= 16 ? read32(self + 4) : (self + 4);
    if (!data || !sz) return {};
    return std::string(static_cast<const char*>(ptr(data, sz)), sz);
}
void msvcp80_str_ctor_cstr() { uint32_t self = g_ecx; msvc8StrSet(self, arg(0) ? guestString(arg(0)) : std::string{}); ret(self, 1); }
void msvcp80_str_ctor_copy() { uint32_t self = g_ecx; msvc8StrSet(self, arg(0) ? msvc8StrGet(arg(0)) : std::string{}); ret(self, 1); }
void msvcp80_str_dtor() {
    uint32_t self = g_ecx, res = read32(self + 24);
    if (res >= 16) { uint32_t buf = read32(self + 4); if (buf) heaps->free(msvcrtHeap(), buf); }
    write32(self + 20, 0); write32(self + 24, 15u); ret(0, 0);
}

// --- Missing Kernel32 ---
void k32_try_enter_cs() {
    uint32_t address = arg(0);
    if (!address) { ret(0, 1); return; }
    auto cs = criticalSections.find(address);
    if (cs == criticalSections.end()) {
        if (read32(address + 4) == UINT32_MAX && read32(address + 8) == 0 && read32(address + 12) == 0) {
            criticalSections[address] = std::make_shared<std::recursive_mutex>();
            cs = criticalSections.find(address);
        } else {
            ret(0, 1);
            return;
        }
    }
    if (!cs->second->try_lock()) { ret(0, 1); return; }
    auto count = read32(address + 8) + 1;
    write32(address + 8, count);
    write32(address + 4, count - 1);
    write32(address + 12, guestThreadId);
    if (count == 1) currentTrace().hold(address);
    ret(1, 1);
}
void k32_interlocked_xadd() { uint32_t p = arg(0), v = arg(1), old = read32(p); write32(p, old + v); ret(old, 2); }
void k32_pulse_event() { ret(1, 1); }
void k32_suspend_thread() { ret(0, 1); }
void k32_set_ideal_proc() { ret(0, 2); }
void k32_raise_exception() {
    uint32_t code = arg(0), nargs = arg(2), argsPtr = arg(3);
    if (code == 0x406D1388u) {  // MS_VC_EXCEPTION (SetThreadName debugger hint)
        std::string name;
        if (nargs >= 2 && argsPtr && memory->readable(argsPtr, 12)) {
            uint32_t szName = read32(argsPtr + 4);
            if (szName && memory->readable(szName, 1)) name = guestString(szName);
        }
        NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSPS", "SetThreadName('%s') from %08x", name.c_str(), g_cur_func);
        ret(0, 4);
        return;
    }
    throw GuestStop("RaiseException code=" + hex(code) + " from " + hex(g_cur_func));
}
void k32_rtl_unwind() { ret(0, 4); }
void k32_get_sys_dir() { uint32_t n = writeCStringOut(arg(0), arg(1), "C:\\Windows\\System32"); ret(n, 2); }
void k32_get_disk_free_ex() {
    auto put64 = [](uint32_t va, uint64_t v) { if (!va) return; write32(va, uint32_t(v)); write32(va + 4, uint32_t(v >> 32)); };
    put64(arg(1), 8ull << 30); put64(arg(2), 64ull << 30); put64(arg(3), 8ull << 30);
    ret(1, 4);
}
void k32_get_file_size_ex() {
    auto it = fileHandles.find(arg(0)); struct stat st{};
    if (it == fileHandles.end() || ::fstat(it->second, &st)) { lastError = 6; ret(0, 2); return; }
    uint64_t sz = uint64_t(st.st_size);
    write32(arg(1), uint32_t(sz)); write32(arg(1) + 4, uint32_t(sz >> 32));
    ret(1, 2);
}
void k32_set_file_ptr_ex() {
    auto it = fileHandles.find(arg(0));
    if (it == fileHandles.end()) { lastError = 6; ret(0, 5); return; }
    int64_t dist = int64_t(uint64_t(arg(1)) | (uint64_t(arg(2)) << 32));
    off_t pos = ::lseek(it->second, dist, int(arg(4)));
    if (pos < 0) { lastError = fileError(); ret(0, 5); return; }
    if (arg(3)) { write32(arg(3), uint32_t(pos)); write32(arg(3) + 4, uint32_t(uint64_t(pos) >> 32)); }
    ret(1, 5);
}
void k32_create_file_w() {
    auto p = gamePath(guestWideToUtf8(arg(0)), false);
    uint32_t access = arg(1), disp = arg(4);
    int flags = ((access & 0x40000000u) && (access & 0x80000000u)) ? O_RDWR : ((access & 0x40000000u) ? O_WRONLY : O_RDONLY);
    if (disp == 2) flags |= O_CREAT | O_TRUNC;
    else if (disp == 4) flags |= O_CREAT;
    else if (disp == 1) flags |= O_CREAT | O_EXCL;
    int fd = ::open(p.c_str(), flags, 0644);
    if (fd < 0) { lastError = fileError(); ret(UINT32_MAX, 7); return; }
    uint32_t h = nextFileHandle++; fileHandles[h] = fd; lastError = 0; ret(h, 7);
}
void k32_create_dir_w() { auto p = gamePath(guestWideToUtf8(arg(0)), false); ret(::mkdir(p.c_str(), 0755) == 0 ? 1u : 0u, 2); }
void k32_remove_dir_w() { auto p = gamePath(guestWideToUtf8(arg(0)), false); ret(::rmdir(p.c_str()) == 0 ? 1u : 0u, 1); }
void k32_delete_file_w() { auto p = gamePath(guestWideToUtf8(arg(0)), false); ret(::unlink(p.c_str()) == 0 ? 1u : 0u, 1); }
void k32_move_file_w() {
    auto a = gamePath(guestWideToUtf8(arg(0)), false), b = gamePath(guestWideToUtf8(arg(1)), false);
    ret(std::rename(a.c_str(), b.c_str()) == 0 ? 1u : 0u, 2);
}
void k32_find_first_w() { lastError = 2; ret(UINT32_MAX, 2); }
void k32_find_next_w() { lastError = 18; ret(0, 2); }
void k32_create_mutex_w() {
    uint32_t h = nextMutexHandle++; mutexHandles[h] = std::make_shared<GuestMutex>();
    lastError = 0; ret(h, 3);
}
void k32_create_file_mapping() { lastError = 120; ret(0, 6); }
void k32_map_view() { ret(0, 5); }
void k32_unmap_view() { ret(1, 1); }
void k32_format_message_a() { ret(0, 7); }
void k32_local_free() { if (arg(0)) heaps->free(msvcrtHeap(), arg(0)); ret(0, 1); }
void k32_get_temp_path_a() { ret(writeCStringOut(arg(1), arg(0), "C:\\nfsps\\"), 2); }
void k32_get_temp_name_a() { ret(writeCStringOut(arg(3), 260, "C:\\nfsps\\tmp0001.tmp"), 4); }
void k32_get_temp_name_w() { ret(writeGuestWide(arg(3), 260, "C:\\nfsps\\tmp0001.tmp"), 4); }
void k32_find_resource_w() { ret(0, 3); }
void k32_set_env_a() { ret(1, 2); }
void k32_set_std_handle() { ret(1, 2); }
void k32_get_string_type_a() { ret(0, 5); }
void k32_get_locale_info_a() { ret(writeCStringOut(arg(2), arg(3), "en-US"), 4); }
void k32_lcmap_string_a() { ret(0, 6); }
void k32_virtual_query() {
    uint32_t addr = arg(0), out = arg(1), sz = arg(2);
    if (!out || sz < 28) { ret(0, 3); return; }
    std::memset(ptr(out, 28), 0, 28);
    write32(out, addr & ~0xfffu);
    write32(out + 12, 0x100000u);
    write32(out + 16, 0x1000u); // MEM_COMMIT
    write32(out + 20, 0x40u);   // PAGE_EXECUTE_READWRITE
    ret(28, 3);
}
void k32_get_system_info() {
    uint32_t out = arg(0);
    if (out) {
        std::memset(ptr(out, 36), 0, 36);
        write32(out + 4, 4096u);        // dwPageSize
        write32(out + 8, 0x00010000u);  // lpMinimumApplicationAddress
        write32(out + 12, 0x7ffeffffu); // lpMaximumApplicationAddress
        write32(out + 16, 0xfu);        // dwActiveProcessorMask
        write32(out + 20, 4u);          // dwNumberOfProcessors
        write32(out + 24, 586u);        // dwProcessorType (Pentium)
        write32(out + 28, 0x10000u);    // dwAllocationGranularity
        write32(out + 32, 6u);          // wProcessorLevel=6, wProcessorRevision=0
    }
    ret(0, 1);
}

// --- Advapi32 (CSPRNG + SID) ---
void adv_crypt_acquire() { if (arg(0)) write32(arg(0), 0x50534352u); ret(1, 5); }
void adv_crypt_release() { ret(1, 2); }
void adv_crypt_gen_random() {
    uint32_t len = arg(1), buf = arg(2);
    if (len && buf) {
        ssize_t got = ::getrandom(ptr(buf, len), len, 0);
        if (got != ssize_t(len)) {
            uint8_t* p = static_cast<uint8_t*>(ptr(buf, len));
            for (uint32_t i = 0; i < len; ++i) p[i] = uint8_t(rand() & 0xff);
        }
    }
    ret(1, 3);
}
void adv_alloc_sid() { if (arg(10)) write32(arg(10), 0x50535349u); ret(1, 11); }
void adv_check_token() { if (arg(2)) write32(arg(2), 1); ret(1, 3); }
void adv_free_sid() { ret(0, 1); }

// --- User32 missing 3 ---
void u32_sys_params_info() { ret(1, 4); }
void u32_enum_display_settings() {
    uint32_t devmode = arg(2);
    if (arg(1) == 0 || arg(1) == 0xffffffffu) {
        if (devmode) {
            std::memset(ptr(devmode, 156), 0, 156);
            uint16_t sz = 156; std::memcpy(ptr(devmode + 36, 2), &sz, 2);
            write32(devmode + 40, 0x1c0000u); // DM_BITSPERPEL|DM_PELSWIDTH|DM_PELSHEIGHT
            write32(devmode + 104, 32);
            write32(devmode + 108, displayWidth.load());
            write32(devmode + 112, displayHeight.load());
            write32(devmode + 120, 60);
        }
        ret(1, 3); return;
    }
    ret(0, 3);
}
void u32_to_unicode() { ret(0, 6); }

// --- WS2_32 missing 5 ---
void ws_inet_addr() { ret(inet_addr(guestString(arg(0)).c_str()), 1); }
void ws_inet_ntoa() {
    static uint32_t cell = 0; if (!cell) cell = allocate(32);
    struct in_addr a{}; a.s_addr = arg(0);
    const char* s = inet_ntoa(a);
    writeCStringOut(cell, 32, s ? s : "0.0.0.0");
    ret(cell, 1);
}
void ws_getservbyname() { ret(0, 2); }
void ws_getservbyport() { ret(0, 2); }
void ws_gethostbyaddr() { ret(0, 3); }

// --- ole32 / rpcrt4 ---
void ole_co_create_guid() {
    uint32_t out = arg(0);
    if (!out) { ret(0x80070057u, 1); return; }
    uint8_t b[16]{};
    (void)::getrandom(b, sizeof b, 0);
    b[6] = uint8_t((b[6] & 0x0f) | 0x40);
    b[8] = uint8_t((b[8] & 0x3f) | 0x80);
    std::memcpy(ptr(out, 16), b, 16);
    ret(0, 1);
}
void rpc_uuid_to_string_a() {
    uint32_t u = arg(0), outPtr = arg(1);
    uint8_t b[16]; std::memcpy(b, ptr(u, 16), 16);
    char buf[64];
    std::snprintf(buf, sizeof buf, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        b[3],b[2],b[1],b[0], b[5],b[4], b[7],b[6], b[8],b[9], b[10],b[11],b[12],b[13],b[14],b[15]);
    uint32_t s = heaps->alloc(msvcrtHeap(), 0, uint32_t(std::strlen(buf) + 1));
    std::memcpy(ptr(s, std::strlen(buf) + 1), buf, std::strlen(buf) + 1);
    write32(outPtr, s);
    ret(0, 2);
}
void rpc_string_free_a() {
    if (arg(0)) { uint32_t p = read32(arg(0)); if (p) heaps->free(msvcrtHeap(), p); write32(arg(0), 0); }
    ret(0, 1);
}

// --- Clean GDI32 stubs for unused D3DX font/text code ---
template<unsigned N> void gdi_zero() { ret(0, N); }

const std::map<std::string, recomp_func_t> msvcr80Extra = {
    {"_beginthreadex", crt_beginthreadex}, {"_endthreadex", crt_endthreadex},
    {"bsearch", crt_bsearch}, {"_vsnwprintf", crt_vsnwprintf}, {"getenv", crt_getenv},
    {"_findclose", crt_findclose}, {"_findnext64i32", crt_findnext}, {"_findfirst64i32", crt_findfirst},
    {"_getdiskfree", crt_getdiskfree}, {"memmove_s", crt_memmove_s}, {"memcpy_s", crt_memcpy_s},
    {"??1exception@std@@UAE@XZ", crt_std_exc_dtor}, {"??0exception@std@@QAE@XZ", crt_std_exc_ctor},
    {"??0exception@std@@QAE@ABV01@@Z", crt_std_exc_copy}, {"??1type_info@@UAE@XZ", crt_std_exc_dtor},
    {"?_type_info_dtor_internal_method@type_info@@QAEXXZ", crt_std_exc_dtor},
    {"_invalid_parameter_noinfo", crt_noop0}, {"_invoke_watson", crt_abort},
    {"_crt_debugger_hook", crt_noop0}, {"_lock", crt_noop0}, {"_unlock", crt_noop0},
    {"_encode_pointer", crt_encode_decode_ptr}, {"_decode_pointer", crt_encode_decode_ptr},
    {"_onexit", crt_onexit}, {"__dllonexit", crt_dllonexit}, {"_cexit", crt_cexit}, {"_exit", crt_exit},
    {"_amsg_exit", crt_amsg_exit}, {"abort", crt_abort}, {"raise", crt_noop0},
    {"__getmainargs", crt_getmainargs}, {"_initterm_e", crt_initterm_e},
    {"_configthreadlocale", crt_noop0}, {"__setusermatherr", crt_noop0},
    {"__p__commode", crt_p_commode}, {"__p__fmode", crt_p_fmode}, {"__set_app_type", crt_noop0},
    {"__iob_func", crt_iob_func}, {"_controlfp_s", crt_controlfp_s}, {"_control87", crt_control87},
    {"_clearfp", crt_clearfp},
    {"_except_handler3", crt_exc_handler}, {"_except_handler4_common", crt_exc_handler},
    {"__CxxFrameHandler3", crt_exc_handler}, {"__CxxFrameHandler", crt_exc_handler},
    {"_CxxThrowException", crt_cxx_throw}, {"_XcptFilter", crt_noop0}, {"__RTDynamicCast", crt_rtdynamic_cast},
    {"_setjmp3", crt_setjmp3}, {"longjmp", crt_longjmp},
    {"memset", crt_memset}, {"memcpy", crt_memcpy}, {"memcmp", crt_memcmp},
    {"_aligned_malloc", crt_aligned_malloc}, {"_aligned_free", crt_aligned_free},
    {"strlen", crt_strlen}, {"strcpy", crt_strcpy}, {"strcpy_s", crt_strcpy_s},
    {"strncpy", crt_strncpy}, {"strncpy_s", crt_strncpy_s}, {"strcat", crt_strcat}, {"strncat", crt_strncat},
    {"strcmp", crt_strcmp}, {"strncmp", crt_strncmp}, {"_strnicmp", crt_strnicmp}, {"strcoll", crt_strcoll},
    {"strrchr", crt_strrchr}, {"strstr", crt_strstr}, {"strcspn", crt_strcspn}, {"strpbrk", crt_strpbrk},
    {"strtok", crt_strtok}, {"strtol", crt_strtol}, {"strtoul", crt_strtoul}, {"strtod", crt_strtod},
    {"_ltoa", crt_ltoa}, {"_itoa_s", crt_itoa_s}, {"isprint", crtCtype<std::isprint>},
    {"printf", crt_printf}, {"fprintf", crt_fprintf}, {"sscanf", crt_sscanf},
    {"sprintf", crt_sprintf}, {"_snprintf", crt_snprintf}, {"sprintf_s", crt_sprintf_s},
    {"vsprintf", crt_vsprintf}, {"vsprintf_s", crt_vsprintf_s}, {"_vscprintf", crt_vscprintf},
    {"abs", crt_abs}, {"cos", crt_cos}, {"sqrt", crt_sqrt},
    {"_CIsin", crtCI1<crtSinFn>}, {"_CIcos", crtCI1<crtCosFn>}, {"_CItan", crtCI1<crtTanFn>},
    {"_CIatan", crtCI1<crtAtanFn>}, {"_CIatan2", crtCI2<crtAtan2Fn>},
    {"_CIlog", crtCI1<crtLogFn>}, {"_CIlog10", crtCI1<crtLog10Fn>},
    {"fopen", crt_fopen}, {"fclose", crt_fclose}, {"fread", crt_fread}, {"fwrite", crt_fwrite},
    {"fseek", crt_fseek}, {"fflush", crt_fflush}, {"rename", crt_rename}, {"remove", crt_remove},
    {"_chmod", crt_chmod}, {"_mkdir", crt_mkdir}, {"_rmdir", crt_rmdir}, {"_getcwd", crt_getcwd},
    {"_getdrive", crt_getdrive}, {"_fullpath", crt_fullpath}, {"_tempnam", crt_tempnam},
    {"?_open@@YAHPBDHH@Z", crt_open}, {"_close", crt_close}, {"_read", crt_read},
    {"_write", crt_write}, {"_lseek", crt_lseek}, {"_filelength", crt_filelength},
    {"clock", crt_clock}, {"_time64", crt_time64}, {"_ftime64", crt_ftime64},
    {"_localtime64", crt_localtime64}, {"_localtime32", crt_localtime32}, {"_gmtime64", crt_gmtime64},
    {"_mktime64", crt_mktime64}, {"_mkgmtime64", crt_mkgmtime64}, {"_difftime64", crt_difftime64},
    {"asctime", crt_asctime}, {"_strtime", crt_strtime}, {"_strdate", crt_strdate},
};

const std::map<std::string, recomp_func_t> msvcp80Functions = {
    {"??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@@Z", msvcp80_str_ctor_copy},
    {"??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z", msvcp80_str_ctor_cstr},
    {"??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ", msvcp80_str_dtor},
};

const std::map<std::string, recomp_func_t> kernel32Extra = {
    {"SuspendThread", k32_suspend_thread}, {"CreateMutexW", k32_create_mutex_w},
    {"GetSystemDirectoryA", k32_get_sys_dir}, {"TryEnterCriticalSection", k32_try_enter_cs},
    {"GetDiskFreeSpaceExA", k32_get_disk_free_ex}, {"PulseEvent", k32_pulse_event},
    {"RemoveDirectoryW", k32_remove_dir_w}, {"CreateDirectoryW", k32_create_dir_w},
    {"FindNextFileW", k32_find_next_w}, {"FindFirstFileW", k32_find_first_w},
    {"MoveFileW", k32_move_file_w}, {"DeleteFileW", k32_delete_file_w},
    {"CreateFileW", k32_create_file_w}, {"GetFileSizeEx", k32_get_file_size_ex},
    {"SetFilePointerEx", k32_set_file_ptr_ex}, {"RaiseException", k32_raise_exception},
    {"InterlockedExchangeAdd", k32_interlocked_xadd}, {"SetThreadIdealProcessor", k32_set_ideal_proc},
    {"CreateFileMappingA", k32_create_file_mapping}, {"MapViewOfFile", k32_map_view},
    {"UnmapViewOfFile", k32_unmap_view}, {"FormatMessageA", k32_format_message_a},
    {"LocalFree", k32_local_free}, {"GetTempFileNameA", k32_get_temp_name_a},
    {"GetTempFileNameW", k32_get_temp_name_w}, {"GetTempPathA", k32_get_temp_path_a},
    {"FindResourceW", k32_find_resource_w}, {"RtlUnwind", k32_rtl_unwind},
    {"SetEnvironmentVariableA", k32_set_env_a}, {"SetStdHandle", k32_set_std_handle},
    {"GetStringTypeA", k32_get_string_type_a}, {"GetLocaleInfoA", k32_get_locale_info_a},
    {"VirtualQuery", k32_virtual_query}, {"GetSystemInfo", k32_get_system_info}, {"LCMapStringA", k32_lcmap_string_a},
};

const std::map<std::string, recomp_func_t> advapi32Extra = {
    {"CheckTokenMembership", adv_check_token}, {"FreeSid", adv_free_sid},
    {"CryptReleaseContext", adv_crypt_release}, {"CryptGenRandom", adv_crypt_gen_random},
    {"CryptAcquireContextA", adv_crypt_acquire}, {"AllocateAndInitializeSid", adv_alloc_sid},
};

const std::map<std::string, recomp_func_t> user32Extra = {
    {"SystemParametersInfoA", u32_sys_params_info},
    {"EnumDisplaySettingsA", u32_enum_display_settings},
    {"ToUnicode", u32_to_unicode},
};

const std::map<std::string, recomp_func_t> ws2Extra = {
    {"inet_addr", ws_inet_addr}, {"inet_ntoa", ws_inet_ntoa},
    {"getservbyname", ws_getservbyname}, {"gethostbyaddr", ws_gethostbyaddr},
    {"getservbyport", ws_getservbyport},
};

const std::map<std::string, recomp_func_t> gdi32Extra = {
    {"DeleteDC", gdi_zero<1>}, {"CreateDIBSection", gdi_zero<6>},
    {"GetGlyphOutlineA", gdi_zero<7>}, {"GetGlyphOutlineW", gdi_zero<7>},
    {"GetTextMetricsA", gdi_zero<2>}, {"GetTextMetricsW", gdi_zero<2>},
    {"GetObjectA", gdi_zero<3>}, {"GetObjectW", gdi_zero<3>},
    {"SelectObject", gdi_zero<2>}, {"GetCharacterPlacementA", gdi_zero<6>},
    {"GetCharacterPlacementW", gdi_zero<6>}, {"SetTextColor", gdi_zero<2>},
    {"SetBkColor", gdi_zero<2>}, {"SetBkMode", gdi_zero<2>},
    {"GetFontLanguageInfo", gdi_zero<1>}, {"CreateFontIndirectA", gdi_zero<1>},
    {"CreateFontIndirectW", gdi_zero<1>}, {"SetTextAlign", gdi_zero<2>},
    {"SetMapMode", gdi_zero<2>}, {"CreateCompatibleDC", gdi_zero<1>},
    {"ExtTextOutA", gdi_zero<8>}, {"ExtTextOutW", gdi_zero<8>},
    {"MoveToEx", gdi_zero<4>}, {"TranslateCharsetInfo", gdi_zero<3>},
    {"GetCurrentObject", gdi_zero<2>}, {"GetOutlineTextMetricsA", gdi_zero<3>},
};

uint32_t psCrtData(const std::string& name) {
    if (name == "__initenv") {
        if (!initenvCell) { initenvCell = allocate(8); write32(initenvCell, 0); write32(initenvCell + 4, 0); }
        return initenvCell;
    }
    return msvcrtData(name);
}

} // namespace ps
