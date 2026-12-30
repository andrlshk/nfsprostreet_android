/* The platform layer for Linux and macOS (platform.h): guest memory as a
 * reserved mapping committed with mprotect, the SIGSEGV handler that commits
 * pages on demand and reports real faults, and no frame, input or sound
 * output (PROSTREET_WAVDUMP writes the sound to files). */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "rt.h"
#include "platform.h"

#include <errno.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <ucontext.h>
#if !defined(__ANDROID__)
#include <execinfo.h>
#endif
#if defined(__aarch64__)
#include <asm/sigcontext.h>
#endif
#include <unistd.h>

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0x4000
#endif

/* win32.c: top of the guest heap arena (fault diagnostics). */
extern uint32_t gh_break(void);

/* ------------------------------------------------------------------ */
/* guest memory                                                        */

uint8_t *plat_mem_reserve(uint64_t size) {
    void *p = mmap(0, (size_t)size, PROT_NONE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "mem: cannot reserve 4 GB: %s\n", strerror(errno));
        exit(1);
    }
    return (uint8_t *)p;
}

int plat_mem_commit(uint8_t *p, size_t n) {
    return mprotect(p, n, PROT_READ | PROT_WRITE);
}

int plat_mem_readonly(uint8_t *p, size_t n) {
    return mprotect(p, n, PROT_READ);
}

static uint32_t g_wwatch_lo = 0, g_wwatch_hi = 0;
static int g_wwatch_armed = 0;
static uint32_t g_jm_watch_addr = 0;
static uint32_t g_jm_watch_page = 0;
static int g_jm_watch_page_armed = 0;

uint32_t ps_jm_watch_addr(void) { return g_jm_watch_addr; }

extern uint32_t gh_alloc(uint32_t n, int zero, uint32_t align);

void ps_vec_erase_oob_log(uint32_t vec, uint32_t begin, uint32_t size, uint32_t cap,
                          uint32_t first, uint32_t last, uint32_t eip) {
    static int _n = 0;
    if (_n++ >= 8) return;
    char _m[200];
    snprintf(_m, sizeof _m, "vec_erase_oob: vec=%08x begin=%08x size=%u cap=%u first=%08x last=%08x eip=%08x",
             vec, begin, size, cap, first, last, eip);
#if defined(__ANDROID__)
    { extern void plat_fatal_log(const char *msg); plat_fatal_log(_m); }
#else
    fprintf(stderr, "%s\n", _m);
#endif
}

void ps_arm_jm_watch(uint32_t jm_va) {
    if (!g_mem || jm_va < 0x10000u || jm_va >= 0x70000000u) return;
    g_jm_watch_addr = jm_va;
    g_wwatch_lo = jm_va - 0x40u;
    g_wwatch_hi = jm_va + 0x20u;
    g_wwatch_armed = 1;
    uint32_t plo = jm_va & ~0x3FFFu;
    g_jm_watch_page = plo;
    if (mprotect(g_mem + plo, 0x4000, PROT_READ) == 0) {
        g_jm_watch_page_armed = 1;
#if defined(__ANDROID__)
        {
            extern void plat_fatal_log(const char *msg);
            char _m[160];
            snprintf(_m, sizeof _m, "JM_WATCH armed jm=%08x range=[%08x..%08x) page=%08x",
                     jm_va, g_wwatch_lo, g_wwatch_hi, plo);
            plat_fatal_log(_m);
        }
#endif
    }
}

static volatile uint32_t g_bmat_watch_lo = 0, g_bmat_watch_hi = 0, g_bmat_watch_page = 0;
static volatile int g_bmat_watch_armed = 0;
static volatile int g_bmat_watch_need_rearm = 0;
static volatile int g_bmat_watch_disabled = 0;
static volatile int g_bmat_wp_lk = 0;
static volatile uint32_t g_bmat_wp_hits = 0;
static volatile uint32_t g_bmat_wp_logs = 0;

void ps_arm_bmat_watch(uint32_t addr, uint32_t len) {
    if (!g_mem || !len || addr < 0x10000u || addr >= 0x70000000u) return;
    static int s_armed_once = 0;
    if (__atomic_exchange_n(&s_armed_once, 1, __ATOMIC_SEQ_CST)) return;
    uint32_t plo = addr & ~0x0FFFu;
    g_bmat_watch_lo = addr;
    g_bmat_watch_hi = addr + len;
    g_bmat_watch_page = plo;
    if (mprotect(g_mem + plo, 0x1000u, PROT_READ) == 0) {
        __atomic_store_n(&g_bmat_watch_armed, 1, __ATOMIC_RELEASE);
#if defined(__ANDROID__)
        {
            extern void plat_fatal_log(const char *msg);
            char _m[160];
            snprintf(_m, sizeof _m, "S30_WATCH armed range=[%08x..%08x) page=%08x sz=1000",
                     addr, addr + len, plo);
            plat_fatal_log(_m);
        }
#endif
    }
}

void ps_jm_copy_check(uint32_t dst, uint32_t src, uint32_t len, uint32_t caller, const char *who) {
    uint32_t jm = g_jm_watch_addr;
    if (__builtin_expect(!jm || !len, 1)) return;
    if (__builtin_expect(dst < jm + 0x28u && (dst + len) > (jm - 8u) && (dst + len) >= dst, 0)) {
        static int n = 0;
        if (n++ < 12) {
#if defined(__ANDROID__)
            extern void plat_fatal_log(const char *msg);
            char _m[256];
            uint32_t w0 = mem_is_committed(jm - 8u) ? MR32(jm - 8u) : 0u;
            uint32_t w1 = mem_is_committed(jm) ? MR32(jm) : 0u;
            uint32_t w2 = mem_is_committed(jm + 0x14u) ? MR32(jm + 0x14u) : 0u;
            snprintf(_m, sizeof _m, "JM_COPY_HIT[%s] dst=%08x src=%08x len=%u caller=%08x jm=%08x [jm-8=%08x jm=%08x w0=%08x]",
                     who ? who : "?", dst, src, len, caller, jm, w0, w1, w2);
            plat_fatal_log(_m);
#endif
        }
    }
}

/* ---- 4 KB mprotect(PROT_READ) write-watch for 0x00fec280 ---- */
static const uint32_t k_fec_addr = 0x00fec280u;
static const uint32_t k_fec_page = 0x00fec000u;
static const size_t   k_fec_psz  = 0x1000u;
static const uint32_t k_fec_max_hits = 2000000u;
static volatile int      g_fec_watch_armed = 0;
static volatile int      g_fec_watch_need_rearm = 0;
static volatile int      g_fec_watch_disabled = 0;
static volatile int      g_fec_wp_lk = 0;
static volatile uint32_t g_fec_wp_hits = 0;
static volatile uint32_t g_fec_wp_target_logs = 0;
static uint32_t          g_fec_noise_va[4] = {};
static uint32_t          g_fec_noise_cnt[4] = {};

void ps_fec_copy_check(uint32_t dst, uint32_t src, uint32_t len, uint32_t caller, const char *who) {
    if (__builtin_expect(!len, 1)) return;
    if (__builtin_expect(dst < k_fec_addr + 4u && (dst + len) > k_fec_addr && (dst + len) >= dst, 0)) {
        static int n = 0;
        if (n++ < 16) {
#if defined(__ANDROID__)
            extern void plat_fatal_log(const char *msg);
            char _m[256];
            uint32_t oldv = mem_is_committed(k_fec_addr) ? MR32(k_fec_addr) : 0u;
            uint32_t srcv = (src && mem_is_committed(src)) ? MR32(src) : 0u;
            snprintf(_m, sizeof _m, "WATCH_COPY fec280[%s] dst=%08x src=%08x len=%u old=%08x src0=%08x eip=%08x",
                     who ? who : "?", dst, src, len, oldv, srcv, caller);
            plat_fatal_log(_m);
#endif
        }
    }
}

void ps_arm_fec_watch(int en) {
    if (!en || !g_mem || __atomic_load_n(&g_fec_watch_disabled, __ATOMIC_RELAXED)) return;
    if (!mem_is_committed(k_fec_addr)) return;
    static int s_once = 0;
    if (__atomic_exchange_n(&s_once, 1, __ATOMIC_SEQ_CST)) return;
    if (mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ) == 0) {
        __atomic_store_n(&g_fec_watch_armed, 1, __ATOMIC_RELEASE);
#if defined(__ANDROID__)
        {
            extern void plat_fatal_log(const char *msg);
            char _m[160];
            snprintf(_m, sizeof _m, "WATCH_WP fec280 armed page=%08x sz=%zx cur=%08x",
                     k_fec_page, k_fec_psz, MR32(k_fec_addr));
            plat_fatal_log(_m);
        }
#endif
    } else {
#if defined(__ANDROID__)
        extern void plat_fatal_log(const char *msg);
        char _m[160];
        snprintf(_m, sizeof _m, "WATCH_WP fec280 mprotect RO failed errno=%d", errno);
        plat_fatal_log(_m);
#endif
    }
}

void ps_rearm_fec_watch(void) {
    if (!__atomic_load_n(&g_fec_watch_disabled, __ATOMIC_RELAXED) &&
        __atomic_exchange_n(&g_fec_watch_need_rearm, 0, __ATOMIC_ACQ_REL) &&
        g_mem && mem_is_committed(k_fec_addr)) {
        if (mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ) == 0)
            __atomic_store_n(&g_fec_watch_armed, 1, __ATOMIC_RELEASE);
    }
    if (!__atomic_load_n(&g_bmat_watch_disabled, __ATOMIC_RELAXED) &&
        __atomic_exchange_n(&g_bmat_watch_need_rearm, 0, __ATOMIC_ACQ_REL) &&
        g_mem && g_bmat_watch_page && mem_is_committed(g_bmat_watch_lo)) {
        if (mprotect(g_mem + g_bmat_watch_page, 0x1000u, PROT_READ) == 0)
            __atomic_store_n(&g_bmat_watch_armed, 1, __ATOMIC_RELEASE);
    }
}

#if defined(__aarch64__)
static inline uint64_t a64_get_rn(const ucontext_t *uc, uint32_t rn) {
    return (rn == 31u) ? (uint64_t)uc->uc_mcontext.sp : (uint64_t)uc->uc_mcontext.regs[rn];
}
static inline void a64_set_rn(ucontext_t *uc, uint32_t rn, uint64_t v) {
    if (rn == 31u) uc->uc_mcontext.sp = v;
    else uc->uc_mcontext.regs[rn] = v;
}
static inline uint64_t a64_get_rt(const ucontext_t *uc, uint32_t rt) {
    return (rt == 31u) ? 0ull : (uint64_t)uc->uc_mcontext.regs[rt];
}
static inline int64_t a64_sext(uint64_t v, int bits) {
    uint64_t s = 1ull << (bits - 1);
    return (int64_t)((v ^ s) - s);
}
static struct fpsimd_context *a64_find_fpsimd(ucontext_t *uc) {
    char *lo = (char *)uc->uc_mcontext.__reserved;
    char *hi = lo + sizeof(uc->uc_mcontext.__reserved);
    struct _aarch64_ctx *h = (struct _aarch64_ctx *)lo;
    while ((char *)h + sizeof *h <= hi && h->magic && h->size >= sizeof *h &&
           h->size <= (size_t)(hi - (char *)h)) {
        if (h->magic == FPSIMD_MAGIC && h->size >= sizeof(struct fpsimd_context))
            return (struct fpsimd_context *)h;
        h = (struct _aarch64_ctx *)((char *)h + h->size);
    }
    return 0;
}
/* Decode and execute common ARM64 store instructions while page is RW.
 * Returns 1 if emulated (pc advanced by 4), 0 if unsupported. */
static int a64_emul_store(ucontext_t *uc, uint32_t insn, uintptr_t *out_addr, uint32_t *out_len) {
    uint32_t sz = (insn >> 30) & 3u;
    uint32_t rn = (insn >> 5) & 31u;
    uint32_t rt = insn & 31u;
    uint64_t base = a64_get_rn(uc, rn);
    /* STR/STRB/STRH unsigned imm: [31:30]=size [29:22]=0xe4 -> 0x39000000 */
    if ((insn & 0x3fc00000u) == 0x39000000u) {
        uint64_t off = (uint64_t)((insn >> 10) & 0xfffu) << sz;
        uintptr_t addr = (uintptr_t)(base + off);
        uint64_t val = a64_get_rt(uc, rt);
        uint32_t n = 1u << sz;
        memcpy((void *)addr, &val, n);
        if (out_addr) *out_addr = addr;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* STUR / STR pre / STR post (GPR, simm9): [29:21]=0x1c0 */
    if ((insn & 0x3fe00000u) == 0x38000000u) {
        uint32_t mode = (insn >> 10) & 3u;
        if (mode == 2u) return 0; /* STTR unprivileged */
        int64_t imm9 = a64_sext((insn >> 12) & 0x1ffu, 9);
        uint64_t eff = (mode == 1u) ? base : (uint64_t)((int64_t)base + imm9);
        uint64_t val = a64_get_rt(uc, rt);
        uint32_t n = 1u << sz;
        memcpy((void *)(uintptr_t)eff, &val, n);
        if (mode == 1u || mode == 3u)
            a64_set_rn(uc, rn, (uint64_t)((int64_t)base + imm9));
        if (out_addr) *out_addr = (uintptr_t)eff;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* STR (register offset, GPR): [29:21]=0x1c1, [11:10]=2 */
    if ((insn & 0x3fe00c00u) == 0x38200800u) {
        uint32_t rm = (insn >> 16) & 31u;
        uint32_t opt = (insn >> 13) & 7u;
        uint32_t sbit = (insn >> 12) & 1u;
        uint64_t idx = (rm == 31u) ? 0ull : (uint64_t)uc->uc_mcontext.regs[rm];
        switch (opt) {
            case 2u: idx = (uint64_t)(uint32_t)idx; break;              /* UXTW */
            case 3u: break;                                             /* LSL  */
            case 6u: idx = (uint64_t)(int64_t)(int32_t)idx; break;      /* SXTW */
            case 7u: break;                                             /* SXTX */
            default: return 0;
        }
        if (sbit) idx <<= sz;
        uintptr_t addr = (uintptr_t)(base + idx);
        uint64_t val = a64_get_rt(uc, rt);
        uint32_t n = 1u << sz;
        memcpy((void *)addr, &val, n);
        if (out_addr) *out_addr = addr;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* STLR/STLXR? Only plain STLR (0x089ffc00 | (sz<<30)) */
    if ((insn & 0x3ffffc00u) == 0x089ffc00u) {
        uint64_t val = a64_get_rt(uc, rt);
        uint32_t n = 1u << sz;
        if (n == 1u) __atomic_store_n((uint8_t *)(uintptr_t)base, (uint8_t)val, __ATOMIC_RELEASE);
        else if (n == 2u) __atomic_store_n((uint16_t *)(uintptr_t)base, (uint16_t)val, __ATOMIC_RELEASE);
        else if (n == 4u) __atomic_store_n((uint32_t *)(uintptr_t)base, (uint32_t)val, __ATOMIC_RELEASE);
        else __atomic_store_n((uint64_t *)(uintptr_t)base, (uint64_t)val, __ATOMIC_RELEASE);
        if (out_addr) *out_addr = (uintptr_t)base;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* STP/STNP (GPR 32/64-bit, offset/pre/post) */
    if ((insn & 0x7fc00000u) == 0x29000000u || (insn & 0x7fc00000u) == 0x29800000u ||
        (insn & 0x7fc00000u) == 0x28800000u || (insn & 0x7fc00000u) == 0x28000000u ||
        (insn & 0x7fc00000u) == 0xa9000000u || (insn & 0x7fc00000u) == 0xa9800000u ||
        (insn & 0x7fc00000u) == 0xa8800000u || (insn & 0x7fc00000u) == 0xa8000000u) {
        int is64 = (insn >> 31) & 1u;
        uint32_t elem = is64 ? 8u : 4u;
        uint32_t mode = (insn >> 23) & 3u; /* 0=STNP, 1=post, 2=off, 3=pre */
        int64_t imm = a64_sext((insn >> 15) & 0x7fu, 7) * (int64_t)elem;
        uint32_t rt2 = (insn >> 10) & 31u;
        uint64_t eff = (mode == 1u) ? base : (uint64_t)((int64_t)base + imm);
        uint64_t v1 = a64_get_rt(uc, rt);
        uint64_t v2 = a64_get_rt(uc, rt2);
        memcpy((void *)(uintptr_t)eff, &v1, elem);
        memcpy((void *)(uintptr_t)(eff + elem), &v2, elem);
        if (mode == 1u || mode == 3u)
            a64_set_rn(uc, rn, (uint64_t)((int64_t)base + imm));
        if (out_addr) *out_addr = (uintptr_t)eff;
        if (out_len) *out_len = elem * 2u;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* SIMD/FP STR unsigned imm (b/h/s/d/q) */
    if ((insn & 0x3fc00000u) == 0x3d000000u || (insn & 0xffc00000u) == 0x3d800000u) {
        struct fpsimd_context *fp = a64_find_fpsimd(uc);
        if (!fp) return 0;
        uint32_t is_q = (insn >> 23) & 1u;
        uint32_t shift = is_q ? 4u : sz;
        uint32_t n = 1u << shift;
        uint64_t off = (uint64_t)((insn >> 10) & 0xfffu) << shift;
        uintptr_t addr = (uintptr_t)(base + off);
        memcpy((void *)addr, &fp->vregs[rt], n);
        if (out_addr) *out_addr = addr;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* SIMD/FP STUR / STR pre / STR post (b/h/s/d/q) */
    if ((insn & 0x3fe00000u) == 0x3c000000u || (insn & 0xffe00000u) == 0x3c800000u) {
        struct fpsimd_context *fp = a64_find_fpsimd(uc);
        if (!fp) return 0;
        uint32_t mode = (insn >> 10) & 3u;
        if (mode == 2u) return 0;
        uint32_t is_q = (insn >> 23) & 1u;
        uint32_t n = is_q ? 16u : (1u << sz);
        int64_t imm9 = a64_sext((insn >> 12) & 0x1ffu, 9);
        uint64_t eff = (mode == 1u) ? base : (uint64_t)((int64_t)base + imm9);
        memcpy((void *)(uintptr_t)eff, &fp->vregs[rt], n);
        if (mode == 1u || mode == 3u)
            a64_set_rn(uc, rn, (uint64_t)((int64_t)base + imm9));
        if (out_addr) *out_addr = (uintptr_t)eff;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* SIMD/FP STR (register offset, b/h/s/d/q): e.g. 0xbc314a80 = str s0, [x20, w17, uxtw] */
    if ((insn & 0x3fe00c00u) == 0x3c200800u || (insn & 0xffe00c00u) == 0x3ca00800u) {
        struct fpsimd_context *fp = a64_find_fpsimd(uc);
        if (!fp) return 0;
        uint32_t rm = (insn >> 16) & 31u;
        uint32_t opt = (insn >> 13) & 7u;
        uint32_t sbit = (insn >> 12) & 1u;
        uint32_t is_q = (insn >> 23) & 1u;
        uint32_t shift = is_q ? 4u : sz;
        uint32_t n = 1u << shift;
        uint64_t idx = (rm == 31u) ? 0ull : (uint64_t)uc->uc_mcontext.regs[rm];
        switch (opt) {
            case 2u: idx = (uint64_t)(uint32_t)idx; break;              /* UXTW */
            case 3u: break;                                             /* LSL  */
            case 6u: idx = (uint64_t)(int64_t)(int32_t)idx; break;      /* SXTW */
            case 7u: break;                                             /* SXTX */
            default: return 0;
        }
        if (sbit) idx <<= shift;
        uintptr_t addr = (uintptr_t)(base + idx);
        memcpy((void *)addr, &fp->vregs[rt], n);
        if (out_addr) *out_addr = addr;
        if (out_len) *out_len = n;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    /* SIMD/FP STP s/d/q (offset/pre/post) */
    if ((insn & 0x3e400000u) == 0x2c000000u) {
        struct fpsimd_context *fp = a64_find_fpsimd(uc);
        if (!fp) return 0;
        uint32_t mode = (insn >> 23) & 3u; /* 0=STNP, 1=post, 2=off, 3=pre */
        uint32_t opc = (insn >> 30) & 3u;
        if (opc > 2u) return 0;
        uint32_t elem = 4u << opc; /* 4=s, 8=d, 16=q */
        int64_t imm = a64_sext((insn >> 15) & 0x7fu, 7) * (int64_t)elem;
        uint32_t rt2 = (insn >> 10) & 31u;
        uint64_t eff = (mode == 1u) ? base : (uint64_t)((int64_t)base + imm);
        memcpy((void *)(uintptr_t)eff, &fp->vregs[rt], elem);
        memcpy((void *)(uintptr_t)(eff + elem), &fp->vregs[rt2], elem);
        if (mode == 1u || mode == 3u)
            a64_set_rn(uc, rn, (uint64_t)((int64_t)base + imm));
        if (out_addr) *out_addr = (uintptr_t)eff;
        if (out_len) *out_len = elem * 2u;
        uc->uc_mcontext.pc += 4u;
        return 1;
    }
    return 0;
}
#endif

/* ------------------------------------------------------------------ */
/* fault reporting                                                     */

static uint8_t g_altstack[256 * 1024];

void plat_altstack_install(void) {
    stack_t ss;
    memset(&ss, 0, sizeof ss);
    ss.ss_sp = g_altstack;
    ss.ss_size = sizeof g_altstack;
    ss.ss_flags = 0;
    if (sigaltstack(&ss, 0) != 0)
        fprintf(stderr, "mem: sigaltstack: %s\n", strerror(errno));
}

#if defined(__ANDROID__)
extern void plat_fatal_log(const char *msg);
#endif
static void fault_report(int sig, siginfo_t *si, void *uc_) {
    ucontext_t *uc = (ucontext_t *)uc_;
    static __thread int in_fault = 0;
    if (in_fault++) {
        fprintf(stderr, "\n*** RECURSIVE FAULT in signal handler! sig=%d addr=%p\n", sig, si ? si->si_addr : 0);
        _exit(4);
    }
    uintptr_t host_addr = (uintptr_t)si->si_addr;
    uint32_t guest_va = 0;
    int in_guest = 0;
    if (g_mem) {
        uintptr_t base = (uintptr_t)g_mem;
        uintptr_t off = host_addr - base;
        if (off < GSZ) { guest_va = (uint32_t)off; in_guest = 1; }
    }
    int is_write = 0;
    if (uc) {
#if defined(__x86_64__) && defined(REG_ERR)
        is_write = (uc->uc_mcontext.gregs[REG_ERR] & 0x2) != 0;
#elif defined(__aarch64__)
        /* ESR_EL1 data-abort syndrome: WnR (bit 6) is set for a write */
        {
            char *lo = (char *)uc->uc_mcontext.__reserved, *hi = lo + sizeof(uc->uc_mcontext.__reserved);
            struct _aarch64_ctx *h = (struct _aarch64_ctx *)lo;
            /* each record's header must fit before it is read, and its size
             * must keep the next one inside the reserved area */
            while ((char *)h + sizeof *h <= hi && h->magic && h->size >= sizeof *h &&
                   h->size <= (size_t)(hi - (char *)h)) {
                if (h->magic == ESR_MAGIC && h->size >= sizeof(struct esr_context)) {
                    is_write = (((struct esr_context *)h)->esr >> 6) & 1;
                    break;
                }
                h = (struct _aarch64_ctx *)((char *)h + h->size);
            }
        }
#endif
    }
    if (__atomic_load_n(&g_fec_watch_armed, __ATOMIC_ACQUIRE) && in_guest && is_write &&
        (guest_va & ~0xFFFu) == k_fec_page) {
#if defined(__aarch64__) && defined(__ANDROID__)
        while (__atomic_exchange_n(&g_fec_wp_lk, 1, __ATOMIC_ACQUIRE)) { }
        uint32_t hits = __atomic_add_fetch(&g_fec_wp_hits, 1u, __ATOMIC_RELAXED);
        if (hits > k_fec_max_hits) {
            mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ | PROT_WRITE);
            __atomic_store_n(&g_fec_watch_armed, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&g_fec_watch_disabled, 1, __ATOMIC_RELEASE);
            __atomic_store_n(&g_fec_wp_lk, 0, __ATOMIC_RELEASE);
            char _cm[240];
            snprintf(_cm, sizeof _cm, "WATCH_WP fec280 cap reached (%u hits), disabled RW noise=[%08x:%u %08x:%u %08x:%u %08x:%u]",
                     hits, g_fec_noise_va[0], g_fec_noise_cnt[0], g_fec_noise_va[1], g_fec_noise_cnt[1],
                     g_fec_noise_va[2], g_fec_noise_cnt[2], g_fec_noise_va[3], g_fec_noise_cnt[3]);
            plat_fatal_log(_cm);
            in_fault = 0;
            return;
        }
        uint32_t oldv = mem_is_committed(k_fec_addr) ? MR32(k_fec_addr) : 0u;
        uint32_t insn = uc ? *(const uint32_t *)(uintptr_t)uc->uc_mcontext.pc : 0u;
        mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ | PROT_WRITE);
        uintptr_t em_addr = 0;
        uint32_t em_len = 0;
        int ok = uc ? a64_emul_store(uc, insn, &em_addr, &em_len) : 0;
        if (!ok) {
            __atomic_store_n(&g_fec_watch_armed, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&g_fec_watch_need_rearm, 1, __ATOMIC_RELEASE);
            __atomic_store_n(&g_fec_wp_lk, 0, __ATOMIC_RELEASE);
            static uint32_t s_unsup_ops[8];
            static uint32_t s_unsup_n = 0;
            int seen = 0;
            for (uint32_t _ui = 0; _ui < s_unsup_n; _ui++) {
                if (s_unsup_ops[_ui] == insn) { seen = 1; break; }
            }
            if (!seen && s_unsup_n < 8u) {
                s_unsup_ops[s_unsup_n++] = insn;
                char _um[220];
                char _pc[96] = "";
                uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0u;
                if (uc) {
                    Dl_info _di;
                    uintptr_t _p = (uintptr_t)uc->uc_mcontext.pc;
                    uintptr_t _lr = (uintptr_t)uc->uc_mcontext.regs[30];
                    if (dladdr((void *)_p, &_di) && _di.dli_fbase)
                        snprintf(_pc, sizeof _pc, "pc=+0x%lx lr=+0x%lx",
                                 (unsigned long)(_p - (uintptr_t)_di.dli_fbase),
                                 (unsigned long)(_lr - (uintptr_t)_di.dli_fbase));
                }
                snprintf(_um, sizeof _um, "WATCH_WP_UNSUP insn=%08x va=%08x pc_fn=%08x %s eip=%08x (set RW + need_rearm)",
                         insn, guest_va, _pcfn, _pc, g_cur_cpu ? g_cur_cpu->eip : 0u);
                plat_fatal_log(_um);
            }
            in_fault = 0;
            return;
        }
        uint32_t newv = mem_is_committed(k_fec_addr) ? MR32(k_fec_addr) : 0u;
        mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ);
        __atomic_store_n(&g_fec_wp_lk, 0, __ATOMIC_RELEASE);
        uint32_t ev_va = em_addr ? (uint32_t)(em_addr - (uintptr_t)g_mem) : guest_va;
        uint32_t ev_end = ev_va + (em_len ? em_len : 1u);
        int overlaps = (ev_va < k_fec_addr + 4u && ev_end > k_fec_addr);
        if (!overlaps && newv == oldv) {
            int placed = 0;
            for (int _ni = 0; _ni < 4; _ni++) {
                if (g_fec_noise_va[_ni] == ev_va) { g_fec_noise_cnt[_ni]++; placed = 1; break; }
            }
            if (!placed) {
                for (int _ni = 0; _ni < 4; _ni++) {
                    if (g_fec_noise_cnt[_ni] == 0u) { g_fec_noise_va[_ni] = ev_va; g_fec_noise_cnt[_ni] = 1u; break; }
                }
            }
        }
        if (overlaps || newv != oldv) {
            uint32_t lc = __atomic_add_fetch(&g_fec_wp_target_logs, 1u, __ATOMIC_RELAXED);
            if (lc <= 24u || newv == 0x20000000u || (oldv == 1u && newv == 0u)) {
                char _m[420];
                char _pc[96] = "";
                uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0u;
                if (uc) {
                    Dl_info _di;
                    uintptr_t _p = (uintptr_t)uc->uc_mcontext.pc;
                    uintptr_t _lr = (uintptr_t)uc->uc_mcontext.regs[30];
                    if (dladdr((void *)_p, &_di) && _di.dli_fbase)
                        snprintf(_pc, sizeof _pc, "pc=+0x%lx lr=+0x%lx",
                                 (unsigned long)(_p - (uintptr_t)_di.dli_fbase),
                                 (unsigned long)(_lr - (uintptr_t)_di.dli_fbase));
                }
                snprintf(_m, sizeof _m,
                         "WATCH_WP fec280: va=%08x len=%u old=%08x new=%08x insn=%08x hits=%u pc_fn=%08x %s eip=%08x esp=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x ebp=%08x",
                         ev_va, em_len, oldv, newv, insn, hits, _pcfn, _pc,
                         g_cur_cpu ? g_cur_cpu->eip : 0u, g_cur_cpu ? g_cur_cpu->esp : 0u,
                         g_cur_cpu ? g_cur_cpu->eax : 0u, g_cur_cpu ? g_cur_cpu->ecx : 0u,
                         g_cur_cpu ? g_cur_cpu->edx : 0u, g_cur_cpu ? g_cur_cpu->ebx : 0u,
                         g_cur_cpu ? g_cur_cpu->esi : 0u, g_cur_cpu ? g_cur_cpu->edi : 0u,
                         g_cur_cpu ? g_cur_cpu->ebp : 0u);
                plat_fatal_log(_m);
                if (g_cur_cpu && mem_is_committed(g_cur_cpu->esp)) {
                    char _stk[256];
                    int _sp = snprintf(_stk, sizeof _stk, "WATCH_WP_STK:");
                    for (uint32_t _o = 0; _o <= 160u && _sp < (int)sizeof _stk - 12; _o += 4u) {
                        if (!mem_is_committed(g_cur_cpu->esp + _o)) break;
                        uint32_t _v = MR32(g_cur_cpu->esp + _o);
                        if (_v >= 0x00401000u && _v < 0x00967000u)
                            _sp += snprintf(_stk + _sp, sizeof _stk - (size_t)_sp, " %08x", _v);
                    }
                    plat_fatal_log(_stk);
                }
                if (newv == 0x20000000u) {
                    mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ | PROT_WRITE);
                    __atomic_store_n(&g_fec_watch_armed, 0, __ATOMIC_RELEASE);
                    __atomic_store_n(&g_fec_watch_disabled, 1, __ATOMIC_RELEASE);
                }
            }
        }
#else
        mprotect(g_mem + k_fec_page, k_fec_psz, PROT_READ | PROT_WRITE);
        __atomic_store_n(&g_fec_watch_armed, 0, __ATOMIC_RELEASE);
#endif
        in_fault = 0;
        return;
    }
    if (__atomic_load_n(&g_bmat_watch_armed, __ATOMIC_ACQUIRE) && in_guest && is_write &&
        (guest_va & ~0x0FFFu) == g_bmat_watch_page) {
#if defined(__aarch64__) && defined(__ANDROID__)
        while (__atomic_exchange_n(&g_bmat_wp_lk, 1, __ATOMIC_ACQUIRE)) { }
        uint32_t hits = __atomic_add_fetch(&g_bmat_wp_hits, 1u, __ATOMIC_RELAXED);
        if (hits > 200000u) {
            mprotect(g_mem + g_bmat_watch_page, 0x1000u, PROT_READ | PROT_WRITE);
            __atomic_store_n(&g_bmat_watch_armed, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&g_bmat_watch_disabled, 1, __ATOMIC_RELEASE);
            __atomic_store_n(&g_bmat_wp_lk, 0, __ATOMIC_RELEASE);
            char _cm[128];
            snprintf(_cm, sizeof _cm, "S30_WATCH cap reached (%u hits), disabled RW", hits);
            plat_fatal_log(_cm);
            in_fault = 0;
            return;
        }
        uint32_t oldv = mem_is_committed(guest_va) ? MR32(guest_va) : 0u;
        int old_r1_nz = 0, old_r2_nz = 0;
        if (mem_range_committed(g_bmat_watch_lo, 0x30u)) {
            old_r1_nz = ((MR32(g_bmat_watch_lo + 0x10u) | MR32(g_bmat_watch_lo + 0x14u) | MR32(g_bmat_watch_lo + 0x18u)) & 0x7fffffffu) != 0u;
            old_r2_nz = ((MR32(g_bmat_watch_lo + 0x20u) | MR32(g_bmat_watch_lo + 0x24u) | MR32(g_bmat_watch_lo + 0x28u)) & 0x7fffffffu) != 0u;
        }
        uint32_t insn = uc ? *(const uint32_t *)(uintptr_t)uc->uc_mcontext.pc : 0u;
        mprotect(g_mem + g_bmat_watch_page, 0x1000u, PROT_READ | PROT_WRITE);
        uintptr_t em_addr = 0; uint32_t em_len = 0;
        int ok = uc ? a64_emul_store(uc, insn, &em_addr, &em_len) : 0;
        if (!ok) {
            static int s_s30_unsup = 0;
            if (!s_s30_unsup++) {
                char _um[128];
                uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0u;
                snprintf(_um, sizeof _um, "S30_WATCH_UNSUP insn=%08x va=%08x pc_fn=%08x", insn, guest_va, _pcfn);
                plat_fatal_log(_um);
            }
            __atomic_store_n(&g_bmat_watch_armed, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&g_bmat_watch_need_rearm, 1, __ATOMIC_RELEASE);
            __atomic_store_n(&g_bmat_wp_lk, 0, __ATOMIC_RELEASE);
            in_fault = 0;
            return;
        }
        uint32_t ev_va = em_addr ? (uint32_t)(em_addr - (uintptr_t)g_mem) : guest_va;
        uint32_t ev_end = ev_va + (em_len ? em_len : 1u);
        uint32_t newv = mem_is_committed(ev_va) ? MR32(ev_va) : 0u;
        int overlaps = (ev_va < g_bmat_watch_hi && ev_end > g_bmat_watch_lo);
        int stop = 0;
        if (overlaps) {
            uint32_t off = (ev_va >= g_bmat_watch_lo) ? (ev_va - g_bmat_watch_lo) : 0u;
            uint32_t r1_0 = MR32(g_bmat_watch_lo + 0x10u), r1_1 = MR32(g_bmat_watch_lo + 0x14u), r1_2 = MR32(g_bmat_watch_lo + 0x18u);
            uint32_t r2_0 = MR32(g_bmat_watch_lo + 0x20u), r2_1 = MR32(g_bmat_watch_lo + 0x24u), r2_2 = MR32(g_bmat_watch_lo + 0x28u);
            int new_r1_z = ((r1_0|r1_1|r1_2) & 0x7fffffffu) == 0u;
            int new_r2_z = ((r2_0|r2_1|r2_2) & 0x7fffffffu) == 0u;
            int bad_row = (newv == 0xaaaaaaaau) ||
                          (old_r1_nz && new_r1_z) ||
                          (old_r2_nz && new_r2_z) ||
                          (off == 0x28u && new_r1_z && new_r2_z && (MR32(g_bmat_watch_lo + 0x08u) & 0x7fffffffu) != 0u);
            if (bad_row) {
                uint32_t lc = __atomic_add_fetch(&g_bmat_wp_logs, 1u, __ATOMIC_RELAXED);
                if (lc <= 8u) {
                    char _m[480];
                    char _pc[96] = "";
                    uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0u;
                    if (uc) {
                        Dl_info _di;
                        uintptr_t _p = (uintptr_t)uc->uc_mcontext.pc;
                        uintptr_t _lr = (uintptr_t)uc->uc_mcontext.regs[30];
                        if (dladdr((void *)_p, &_di) && _di.dli_fbase)
                            snprintf(_pc, sizeof _pc, "pc=+0x%lx lr=+0x%lx",
                                     (unsigned long)(_p - (uintptr_t)_di.dli_fbase),
                                     (unsigned long)(_lr - (uintptr_t)_di.dli_fbase));
                    }
                    snprintf(_m, sizeof _m, "S30_WATCH_HIT va=%08x (s+%x) len=%u old=%08x new=%08x bad=1 hits=%u pc_fn=%08x %s eip=%08x esi=%08x edi=%08x m=[%08x %08x %08x | %08x %08x %08x | %08x %08x %08x]",
                             ev_va, (unsigned)off, em_len, oldv, newv, hits, _pcfn, _pc,
                             g_cur_cpu ? g_cur_cpu->eip : 0,
                             g_cur_cpu ? g_cur_cpu->esi : 0, g_cur_cpu ? g_cur_cpu->edi : 0,
                             MR32(g_bmat_watch_lo + 0x00u), MR32(g_bmat_watch_lo + 0x04u), MR32(g_bmat_watch_lo + 0x08u),
                             r1_0, r1_1, r1_2, r2_0, r2_1, r2_2);
                    plat_fatal_log(_m);
                    if (g_cur_cpu && mem_is_committed(g_cur_cpu->esp)) {
                        char _stk[256]; int _sp = snprintf(_stk, sizeof _stk, "S30_WATCH_STK:");
                        for (uint32_t _o = 0; _o <= 160u && _sp < (int)sizeof _stk - 12; _o += 4u) {
                            if (!mem_is_committed(g_cur_cpu->esp + _o)) break;
                            uint32_t _v = MR32(g_cur_cpu->esp + _o);
                            if (_v >= 0x00401000u && _v < 0x00967000u)
                                _sp += snprintf(_stk + _sp, sizeof _stk - (size_t)_sp, " %08x", _v);
                        }
                        plat_fatal_log(_stk);
                    }
                }
                if (lc >= 8u) stop = 1;
            }
        }
        if (stop) {
            __atomic_store_n(&g_bmat_watch_armed, 0, __ATOMIC_RELEASE);
            __atomic_store_n(&g_bmat_watch_disabled, 1, __ATOMIC_RELEASE);
        } else {
            mprotect(g_mem + g_bmat_watch_page, 0x1000u, PROT_READ);
        }
        __atomic_store_n(&g_bmat_wp_lk, 0, __ATOMIC_RELEASE);
#else
        mprotect(g_mem + g_bmat_watch_page, 0x1000u, PROT_READ | PROT_WRITE);
        __atomic_store_n(&g_bmat_watch_armed, 0, __ATOMIC_RELEASE);
#endif
        in_fault = 0;
        return;
    }
    if (g_jm_watch_page_armed && in_guest && is_write &&
        (guest_va & ~0x3FFFu) == g_jm_watch_page &&
        !(guest_va >= g_wwatch_lo && guest_va < g_wwatch_hi)) {
        mprotect(g_mem + g_jm_watch_page, 0x4000, PROT_READ | PROT_WRITE);
        g_jm_watch_page_armed = 0;
#if defined(__ANDROID__)
        {
            char _m[220];
            uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0;
            snprintf(_m, sizeof _m, "JM_PAGE_MISS va=%08x jm=%08x pc_fn=%08x eip=%08x (page set RW; JM_COPY_HIT stays active)",
                     guest_va, g_jm_watch_addr, _pcfn, g_cur_cpu ? g_cur_cpu->eip : 0);
            plat_fatal_log(_m);
        }
#endif
        in_fault = 0;
        return;
    }
    if (g_wwatch_armed && in_guest && is_write &&
        guest_va >= g_wwatch_lo && guest_va < g_wwatch_hi) {
        fprintf(stderr, "\n*** GUEST WRITE WATCH hit guest_va=0x%08x host=%p\n",
                guest_va, si->si_addr);
#if defined(__ANDROID__)
        {
            char _m[320];
            uint32_t _pcfn = uc ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0;
            uint32_t _wm8 = mem_is_committed(g_jm_watch_addr - 8u) ? MR32(g_jm_watch_addr - 8u) : 0;
            uint32_t _w0  = mem_is_committed(g_jm_watch_addr) ? MR32(g_jm_watch_addr) : 0;
            uint32_t _w14 = mem_is_committed(g_jm_watch_addr + 0x14u) ? MR32(g_jm_watch_addr + 0x14u) : 0;
            snprintf(_m, sizeof _m, "JM_WATCH_HIT va=%08x (jm%+d) pc_fn=%08x eip=%08x esp=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x [jm-8=%08x jm=%08x +14=%08x]",
                     guest_va, (int)(guest_va - g_jm_watch_addr), _pcfn,
                     g_cur_cpu ? g_cur_cpu->eip : 0, g_cur_cpu ? g_cur_cpu->esp : 0,
                     g_cur_cpu ? g_cur_cpu->eax : 0, g_cur_cpu ? g_cur_cpu->ecx : 0,
                     g_cur_cpu ? g_cur_cpu->edx : 0, g_cur_cpu ? g_cur_cpu->ebx : 0,
                     g_cur_cpu ? g_cur_cpu->esi : 0, g_cur_cpu ? g_cur_cpu->edi : 0,
                     _wm8, _w0, _w14);
            plat_fatal_log(_m);
            if (g_cur_cpu && mem_is_committed(g_cur_cpu->esp)) {
                char _stk[256]; int _p = snprintf(_stk, sizeof _stk, "JM_WATCH_STK:");
                for (uint32_t _off = 0; _off <= 96 && _p < (int)sizeof _stk - 12; _off += 4u) {
                    if (!mem_is_committed(g_cur_cpu->esp + _off)) break;
                    uint32_t _v = MR32(g_cur_cpu->esp + _off);
                    if (_v >= 0x00401000u && _v < 0x00967000u)
                        _p += snprintf(_stk + _p, sizeof _stk - (size_t)_p, " %08x", _v);
                }
                plat_fatal_log(_stk);
            }
        }
#endif
#if defined(__x86_64__)
        if (uc) {
            greg_t *g = uc->uc_mcontext.gregs;
            fprintf(stderr, "    host PC %p  (guest function 0x%08x)\n",
                    (void *)g[REG_RIP], guest_fn_from_host((void *)g[REG_RIP]));
            fprintf(stderr, "    eax=%08lx ecx=%08lx edx=%08lx ebx=%08lx\n",
                    (unsigned long)g[REG_RAX], (unsigned long)g[REG_RCX],
                    (unsigned long)g[REG_RDX], (unsigned long)g[REG_RBX]);
            fprintf(stderr, "    esp=%08lx ebp=%08lx esi=%08lx di=%08lx\n",
                    (unsigned long)g[REG_RSP], (unsigned long)g[REG_RBP],
                    (unsigned long)g[REG_RSI], (unsigned long)g[REG_RDI]);
        }
#elif defined(__aarch64__)
        if (uc) {
            fprintf(stderr, "    host PC %p  (guest function 0x%08x)\n",
                    (void *)uc->uc_mcontext.pc,
                    guest_fn_from_host((void *)uc->uc_mcontext.pc));
        }
#endif
        if (g_cur_cpu) {
            CPU *c = g_cur_cpu;
            fprintf(stderr, "    cpu: eip=%08x esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x\n",
                    c->eip, c->esp, c->ebp, c->eax, c->ecx, c->edx);
            fprintf(stderr, "    cpu: ebx=%08x esi=%08x edi=%08x\n", c->ebx, c->esi, c->edi);
            if (mem_is_committed(c->esp)) guest_backtrace(c, 24);
        }
        rtlog_dump(24);
        uint64_t plo = (uint64_t)guest_va & ~0x3FFFu;
        mprotect(g_mem + plo, 0x4000, PROT_READ | PROT_WRITE);
        g_wwatch_armed = 0; /* catch first write, then allow progress */
        fprintf(stderr, "    watch: page %08llx set RW, continuing\n",
                (unsigned long long)plo);
        in_fault = 0;
        return;
    }
    /* Auto-commit page at fault address in guest address space and continue silently or with log */
    if (in_guest && guest_va >= 0x10000 && guest_va < 0x70000000) {
        mem_commit(guest_va, 0x4000);
        in_fault = 0;
        return;
    }
    fprintf(stderr, "\n*** GUEST FAULT: %s at host %p guest_va=%s%08x\n",
            sig == SIGSEGV ? "SIGSEGV" : sig == SIGBUS ? "SIGBUS" :
            sig == SIGILL ? "SIGILL" : sig == SIGFPE ? "SIGFPE" : "signal",
            si->si_addr, in_guest ? "0x" : "(none) ", in_guest ? guest_va : 0u);
#if defined(__ANDROID__)
    {
        char _fmsg[320];
        char _pcmsg[192] = "";
        uint32_t _pcfn = (uc) ? guest_fn_from_host((void *)uc->uc_mcontext.pc) : 0;
        if (uc) {
            Dl_info _di;
            uintptr_t _pc = (uintptr_t)uc->uc_mcontext.pc;
            uintptr_t _lr = (uintptr_t)uc->uc_mcontext.regs[30];
            if (dladdr((void *)_pc, &_di) && _di.dli_fbase) {
                uintptr_t _base = (uintptr_t)_di.dli_fbase;
                snprintf(_pcmsg, sizeof _pcmsg, "host_pc_off=+0x%lx lr_off=+0x%lx base=%p",
                         (unsigned long)(_pc - _base), (unsigned long)(_lr - _base), _di.dli_fbase);
            } else {
                snprintf(_pcmsg, sizeof _pcmsg, "host_pc=%p lr=%p", (void *)_pc, (void *)_lr);
            }
        }
        snprintf(_fmsg, sizeof _fmsg, "GUEST FAULT sig=%d guest_va=%08x in_guest=%d pc_fn=%08x eip=%08x esp=%08x eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x ebp=%08x",
                 sig, guest_va, in_guest, _pcfn,
                 g_cur_cpu ? g_cur_cpu->eip : 0, g_cur_cpu ? g_cur_cpu->esp : 0,
                 g_cur_cpu ? g_cur_cpu->eax : 0, g_cur_cpu ? g_cur_cpu->ebx : 0,
                 g_cur_cpu ? g_cur_cpu->ecx : 0, g_cur_cpu ? g_cur_cpu->edx : 0,
                 g_cur_cpu ? g_cur_cpu->esi : 0, g_cur_cpu ? g_cur_cpu->edi : 0,
                 g_cur_cpu ? g_cur_cpu->ebp : 0);
        plat_fatal_log(_fmsg);
        if (_pcmsg[0]) plat_fatal_log(_pcmsg);
        {
            extern void ps_dump_ea_free_ring_force(uint32_t a0, uint32_t a1, int force);
            ps_dump_ea_free_ring_force(g_cur_cpu ? g_cur_cpu->esi : 0u, g_cur_cpu ? g_cur_cpu->ebx : 0u, 1);
        }
        {
            int _cfd = open("/sdcard/nfsps/last_crash.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (_cfd >= 0) {
                char _cb[1024];
                int _cn = snprintf(_cb, sizeof _cb, "%s\n%s\n", _fmsg, _pcmsg);
                if (_cn > 0) (void)write(_cfd, _cb, (size_t)_cn);
                if (g_cur_cpu && mem_is_committed(g_cur_cpu->esp)) {
                    int _lp = snprintf(_cb, sizeof _cb, "returns:");
                    for (uint32_t _o = 0; _o <= 256u && _lp < (int)sizeof _cb - 12; _o += 4u) {
                        if (!mem_is_committed(g_cur_cpu->esp + _o)) break;
                        uint32_t _v = MR32(g_cur_cpu->esp + _o);
                        if (_v >= 0x00401000u && _v < 0x00967000u)
                            _lp += snprintf(_cb + _lp, sizeof _cb - (size_t)_lp, " %08x", _v);
                    }
                    _lp += snprintf(_cb + _lp, sizeof _cb - (size_t)_lp, "\n");
                    (void)write(_cfd, _cb, (size_t)_lp);
                }
                close(_cfd);
            }
        }
    }
#endif
#if defined(__x86_64__)
    if (uc) {
        greg_t *g = uc->uc_mcontext.gregs;
        fprintf(stderr, "    host PC %p  (guest function 0x%08x)\n",
                (void *)g[REG_RIP], guest_fn_from_host((void *)g[REG_RIP]));
        fprintf(stderr, "    eax=%08lx ecx=%08lx edx=%08lx ebx=%08lx\n",
                (unsigned long)g[REG_RAX], (unsigned long)g[REG_RCX],
                (unsigned long)g[REG_RDX], (unsigned long)g[REG_RBX]);
        fprintf(stderr, "    esp=%08lx ebp=%08lx esi=%08lx di=%08lx\n",
                (unsigned long)g[REG_RSP], (unsigned long)g[REG_RBP],
                (unsigned long)g[REG_RSI], (unsigned long)g[REG_RDI]);
    }
#elif defined(__aarch64__) && !defined(__ANDROID__)
    if (uc) {
        fprintf(stderr, "    host PC %p  (guest function 0x%08x)\n",
                (void *)uc->uc_mcontext.pc,
                guest_fn_from_host((void *)uc->uc_mcontext.pc));
        /* host call chain, innermost first; resolve with `nm -n out/prostreet` */
        void *bt[32];
        int n = backtrace(bt, 32);
        fprintf(stderr, "    host backtrace:");
        for (int i = 0; i < n; i++) fprintf(stderr, " %p", bt[i]);
        fprintf(stderr, "\n");
    }
#elif defined(__aarch64__)
    if (uc) {
        fprintf(stderr, "    host PC %p  (guest function 0x%08x)\n",
                (void *)uc->uc_mcontext.pc,
                guest_fn_from_host((void *)uc->uc_mcontext.pc));
    }
#endif
    if (g_cur_cpu) {
        CPU *c = g_cur_cpu;
        fprintf(stderr, "    cpu: eip=%08x esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x\n",
                c->eip, c->esp, c->ebp, c->eax, c->ecx, c->edx);
        fprintf(stderr, "    cpu: ebx=%08x esi=%08x edi=%08x\n",
                c->ebx, c->esi, c->edi);
        fprintf(stderr, "    fault guest_va=%08x in_guest=%d committed=%d heap_brk=%08x\n",
                guest_va, in_guest, in_guest ? mem_is_committed(guest_va) : 0, gh_break());
        fprintf(stderr, "    cpu: ptr=%p fs_base=%08x gs_base=%08x  (fs:[0] -> %08x)\n",
                (void *)c, c->fs_base, c->gs_base,
                c->fs_base ? MR32(c->fs_base) : 0);
        if (mem_is_committed(c->esp))
            guest_backtrace(c, 24);
    } else {
        fprintf(stderr, "    cpu: <none> (g_cur_cpu not set on this thread)\n");
    }
    rtlog_dump(24);
    _exit(4);
}

void plat_fault_install(void) {
#if defined(__aarch64__) && !defined(__ANDROID__)
    /* backtrace() loads its unwinder (and takes the loader lock) on first
     * use; do that here, so the fatal report only walks the stack. */
    { void *bt[2]; (void)backtrace(bt, 2); }
#endif
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = fault_report;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, 0);
    sigaction(SIGBUS, &sa, 0);
    sigaction(SIGILL, &sa, 0);
    sigaction(SIGFPE, &sa, 0);
}

void plat_watch_writes(uint32_t lo, uint32_t hi) {
    if (hi <= lo || !g_mem) return;
    g_wwatch_lo = lo;
    g_wwatch_hi = hi;
    g_wwatch_armed = 1;
    uint64_t plo = (uint64_t)lo & ~0x3FFFu;
    uint64_t phi = ((uint64_t)hi + 0x3FFFu) & ~0x3FFFu;
    if (phi > GSZ) phi = GSZ;
    if (mprotect(g_mem + plo, (size_t)(phi - plo), PROT_READ) != 0)
        fprintf(stderr, "mem: watch mprotect RO failed [%08x,%08x): %s\n", lo, hi, strerror(errno));
    else
        fprintf(stderr, "mem: watch writes [%08x,%08x) pages [%08llx,%08llx)\n",
                lo, hi, (unsigned long long)plo, (unsigned long long)phi);
}

uint32_t plat_process_id(void) { return (uint32_t)getpid(); }

#if !defined(__ANDROID__)
/* ------------------------------------------------------------------ */
/* frame and input: nothing is shown and no host keyboard is read      */

void plat_present(unsigned long frame) { (void)frame; }

void plat_input_poll(uint8_t *state, uint32_t size) { (void)state; (void)size; }

void plat_gpu_ring(void *ctl, uint32_t size) { (void)ctl; (void)size; }

void plat_frame(const uint8_t *bgra, uint32_t w, uint32_t h, uint32_t pitch, long frame) {
    (void)bgra; (void)w; (void)h; (void)pitch; (void)frame;
}

/* ------------------------------------------------------------------ */
/* sound: nothing is played.  PROSTREET_WAVDUMP=1 appends every
 * unlocked range to out/audio/dsbuf_<buf>.pcm, with its format in the
 * .txt next to it.                                                     */

static int wavdump_on(void) {
    static int wav = -1;
    if (wav < 0) { const char *e = getenv("PROSTREET_WAVDUMP"); wav = e && *e == '1'; }
    return wav;
}

void plat_audio_create(uint32_t buf, uint32_t rate, uint32_t channels, uint32_t bits, uint32_t bytes) {
    (void)buf; (void)rate; (void)channels; (void)bits; (void)bytes;
}

void plat_audio_play(uint32_t buf, int playing) { (void)buf; (void)playing; }

void plat_audio_unlock(uint32_t buf, uint32_t offset, const uint8_t *data, uint32_t n) {
    (void)offset;
    if (!wavdump_on()) return;
    char name[64];
    mkdir("out", 0755); mkdir("out/audio", 0755);
    snprintf(name, sizeof name, "out/audio/dsbuf_%08x.txt", buf);
    FILE *f = fopen(name, "r");
    if (f) fclose(f);
    else if ((f = fopen(name, "w"))) {
        /* the format is kept in the buffer object: +28 channels | bits << 16, +32 rate (com.c) */
        fprintf(f, "rate %u channels %u bits %u\n", MR32(buf + 32), MR32(buf + 28) & 0xffff, MR32(buf + 28) >> 16);
        fclose(f);
    }
    snprintf(name, sizeof name, "out/audio/dsbuf_%08x.pcm", buf);
    if ((f = fopen(name, "ab"))) { fwrite(data, 1, n, f); fclose(f); }
}
#endif
