/* Native C/NEON RenderThread engine for NFS ProStreet (v0.9.0).
 *
 * Replaces the hottest lifted x86 render-loop functions (verified in v084_rt_prof_race.txt):
 *   - sub_00706860 & duplicate sub_019f6540  (effect technique select + Begin/BeginPass + SetVertexDecl)
 *   - sub_00706ab0                           (draw dispatcher -> direct C calls)
 *   - sub_00706600                           (material/texture/float apply + inline sub_006fb010)
 *   - sub_00701b50                           (per-object matrices: NEON mat4_mul + direct ptr setters)
 *   - sub_004b7910                           (lighting/fog params: kills 391 x87 insns & g_mem spills)
 *   - sub_004b27e0_ring                      (ring-snapped particle/HUD batch drawer)
 *   - sub_00459f50                           (render list dispatch: direct C switch for 4ca760/790/740)
 *   - ps_bone_ovf_alloc / ps_bone_ovf_swap   (double-buffered 0xbfbe40 overflow arena + telemetry)
 *
 * Every stack pop / ret N matches raw nfs.exe bytes verified in this session:
 *   4b27e0: c2 04 00 (+8)   706600: c2 08 00 (+12)  706860/19f6540: c2 0c 00 (+16)
 *   701b50: c2 10 00 (+20)  706ab0: c2 14 00 (+24)  4b7910: c3 (+4)  459f50: c2 04 00 (+8)
 */
#include "rt.h"
#include "cpu.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

extern void plat_fatal_log(const char *msg);
extern uint32_t gh_alloc(uint32_t n, int zero, uint32_t align);

/* d3dx_effect.c direct APIs */
extern int ps_fx_set_raw_matrix4_ptr(uint32_t obj, uint32_t handle, const uint32_t *s);
extern int ps_fx_set_raw_matrices(uint32_t obj, uint32_t handle, uint32_t src_va, uint32_t count);
extern int ps_fx_set_raw_vec4_ptr(uint32_t obj, uint32_t handle, const uint32_t *s);
extern int ps_fx_set_raw_vec4(uint32_t obj, uint32_t handle, uint32_t src_va);
extern int ps_fx_set_texture(uint32_t obj, uint32_t handle, uint32_t tex);
extern int ps_fx_set_float(uint32_t obj, uint32_t handle, uint32_t fbits);
extern int ps_fx_get_technique(uint32_t obj, uint32_t idx, uint32_t *out_h);
extern int ps_fx_set_technique(uint32_t obj, uint32_t handle);
extern int ps_fx_begin(uint32_t obj, uint32_t out_passes_va);
extern int ps_fx_begin_pass(CPU *c, uint32_t obj, uint32_t pass);
extern int ps_fx_commit_changes(CPU *c, uint32_t obj);
extern int ps_fx_end_pass(uint32_t obj);
extern int ps_fx_end(uint32_t obj);

/* d3d9_bridge.cpp direct APIs */
extern int ps_fx_set_vertex_decl(uint32_t decl);
extern int ps_fx_set_rs(uint32_t rs, uint32_t val);
extern int ps_fx_set_stream_source(uint32_t s, uint32_t vb, uint32_t off, uint32_t str);
extern int ps_fx_set_indices(uint32_t ib);
extern int ps_d3d9_draw_prim(uint32_t prim, uint32_t startV, uint32_t primCnt);

/* Lifted guest helpers */
extern void sub_00701700(CPU *restrict c);
extern void sub_019f664a(CPU *restrict c);
extern void sub_00701930(CPU *restrict c);
extern void sub_00704c20(CPU *restrict c);
extern void sub_00700c90(CPU *restrict c);
extern void sub_00706550(CPU *restrict c);
extern void sub_0075fee0(CPU *restrict c);
extern void sub_0075fef0(CPU *restrict c);
extern void sub_006faee0(CPU *restrict c);
extern void sub_006fae30(CPU *restrict c);
extern void sub_006fb6c0(CPU *restrict c);
extern void sub_006fb1a0(CPU *restrict c);
extern void sub_004b5ef0(CPU *restrict c);
extern void sub_004b5f00(CPU *restrict c);
extern void sub_004b5350(CPU *restrict c);
extern void sub_004be670(CPU *restrict c);
extern void sub_00433f10(CPU *restrict c);
extern void sub_00434280(CPU *restrict c);
extern void sub_00432450(CPU *restrict c);

extern void *D3DXMatrixMultiply(void *pOut, const void *pM1, const void *pM2);

static int ps_mat_bad_kind(uint32_t va) {
    if (!va || va >= 0xffffffc0u || !mem_range_committed(va, 64u)) return 0;
    const uint32_t *m = (const uint32_t *)(g_mem + va);
    if (m[0] == 0xaaaaaaaau || m[12] == 0xaaaaaaaau || m[13] == 0xaaaaaaaau || m[14] == 0xaaaaaaaau) return 1;
    uint32_t xy = (m[0] | m[4] | m[8] | m[1] | m[5] | m[9]) & 0x7fffffffu;
    uint32_t z  = (m[2] | m[6] | m[10]) & 0x7fffffffu;
    if (xy == 0u && z != 0u) return 2;
    if (m[2] == 0xbf80001du) return 3;
    return 0;
}

static void ps_log_mat12(const char *tag, uint32_t fn, uint32_t obj, uint32_t va, int kind) {
    if (!va || va >= 0xffffffc0u || !mem_range_committed(va, 64u)) return;
    const uint32_t *m = (const uint32_t *)(g_mem + va);
    char buf[280];
    snprintf(buf, sizeof buf,
             "[MAT:%s] fn=%08x obj=%08x va=%08x k=%d m=%08x %08x %08x / %08x %08x %08x / %08x %08x %08x t=%08x %08x %08x",
             tag, fn, obj, va, kind,
             m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10], m[12], m[13], m[14]);
    plat_fatal_log(buf);
}

void ps_diag_78d_entry(CPU *restrict c, uint32_t fn, uint32_t obj) {
    static int s_init[2] = {0, 0};
    static int s_bad = 0;
    int slot = (fn == 0x0078d990u) ? 0 : 1;
    uint32_t arg0 = (c->esp && c->esp < 0xfffffff8u && mem_range_committed(c->esp + 4u, 4u)) ? MR32(c->esp + 4u) : 0u;
    uint32_t m1c0 = (obj && obj < 0xfffffe3cu && mem_range_committed(obj + 0x1c0u, 4u)) ? MR32(obj + 0x1c0u) : 0u;
    uint32_t p30  = (obj && obj < 0xffffffc0u) ? (obj + 0x30u) : 0u;
    uint32_t p419c = (obj && obj < 0xffffbe60u) ? (obj + 0x419cu) : 0u;
    uint32_t a419c = (arg0 && arg0 < 0xffffbe60u) ? (arg0 + 0x419cu) : 0u;
    uint32_t p1c0_0 = m1c0;
    uint32_t p1c0_40 = (m1c0 && m1c0 < 0xffffffbcu) ? (m1c0 + 0x40u) : 0u;
    int k30 = ps_mat_bad_kind(p30);
    int k419c = ps_mat_bad_kind(p419c);
    int ka419c = ps_mat_bad_kind(a419c);
    int k1c0_0 = ps_mat_bad_kind(p1c0_0);
    int k1c0_40 = ps_mat_bad_kind(p1c0_40);
    int any_bad = k30 | k419c | ka419c | k1c0_0 | k1c0_40;
    if (__builtin_expect(__atomic_load_n(&s_init[slot], __ATOMIC_RELAXED) < 3, 0)) {
        if (__atomic_fetch_add(&s_init[slot], 1, __ATOMIC_RELAXED) < 3) {
            uint32_t dmg = (obj && obj < 0xffffb850u && mem_range_committed(obj + 0x47acu, 4u)) ? MR32(obj + 0x47acu) : 0u;
            uint32_t bp  = (obj && obj < 0xffffb7acu && mem_range_committed(obj + 0x4850u, 4u)) ? MR32(obj + 0x4850u) : 0u;
            char buf[200];
            snprintf(buf, sizeof buf,
                     "[E:%08x] obj=%08x arg0=%08x m1c0=%08x dmg=%08x bp=%08x k=%d/%d/%d/%d/%d",
                     fn, obj, arg0, m1c0, dmg, bp, k30, k419c, ka419c, k1c0_0, k1c0_40);
            plat_fatal_log(buf);
            ps_log_mat12("o30", fn, obj, p30, k30);
            ps_log_mat12("o419c", fn, obj, p419c, k419c);
            ps_log_mat12("1c0+40", fn, obj, p1c0_40, k1c0_40);
        }
    }
    if (__builtin_expect(any_bad && __atomic_load_n(&s_bad, __ATOMIC_RELAXED) < 16, 0)) {
        if (__atomic_fetch_add(&s_bad, 1, __ATOMIC_RELAXED) < 16) {
            if (k30) ps_log_mat12("o30!", fn, obj, p30, k30);
            if (k419c) ps_log_mat12("o419c!", fn, obj, p419c, k419c);
            if (ka419c) ps_log_mat12("a419c!", fn, arg0, a419c, ka419c);
            if (k1c0_0) ps_log_mat12("1c0+0!", fn, obj, p1c0_0, k1c0_0);
            if (k1c0_40) ps_log_mat12("1c0+40!", fn, obj, p1c0_40, k1c0_40);
        }
    }
}

void ps_diag_slot_entry(CPU *restrict c, uint32_t fn) {
    static int s_init[2] = {0, 0};
    static int s_bad[2] = {0, 0};
    int slot = (fn == 0x0043951bu) ? 0 : 1;
    uint32_t ebp = c->ebp;
    uint32_t p8  = (ebp && ebp < 0xfffffff4u && mem_range_committed(ebp + 0x08u, 4u)) ? MR32(ebp + 0x08u) : 0u;
    uint32_t p10 = (ebp && ebp < 0xfffffff0u && mem_range_committed(ebp + 0x10u, 4u)) ? MR32(ebp + 0x10u) : 0u;
    uint32_t p18 = (ebp && ebp < 0xffffffe8u && mem_range_committed(ebp + 0x18u, 4u)) ? MR32(ebp + 0x18u) : 0u;
    int k10 = (slot == 0) ? ps_mat_bad_kind(p10) : 0;
    int k18 = (slot == 0) ? ps_mat_bad_kind(p18) : 0;
    int p8_10 = (slot == 1 && p8 && p8 < 0xffffffecu && mem_range_committed(p8 + 0x10u, 4u)) ? (int)MR32(p8 + 0x10u) : 0;
    if (__builtin_expect(__atomic_load_n(&s_init[slot], __ATOMIC_RELAXED) < 3, 0)) {
        if (__atomic_fetch_add(&s_init[slot], 1, __ATOMIC_RELAXED) < 3) {
            char buf[200];
            snprintf(buf, sizeof buf,
                     "[S:%08x] eax=%08x ecx=%08x esi=%08x ebp=%08x a8=%08x a10=%08x a18=%08x p8_10=%08x k=%d/%d",
                     fn, c->eax, c->ecx, c->esi, ebp, p8, p10, p18, (uint32_t)p8_10, k10, k18);
            plat_fatal_log(buf);
        }
    }
    if (__builtin_expect((k10 || k18) && __atomic_load_n(&s_bad[slot], __ATOMIC_RELAXED) < 8, 0)) {
        if (__atomic_fetch_add(&s_bad[slot], 1, __ATOMIC_RELAXED) < 8) {
            if (k10) ps_log_mat12("7734_p10!", fn, p8, p10, k10);
            if (k18) ps_log_mat12("7734_p18!", fn, p8, p18, k18);
        }
    }
}

/* Fast native replacement for SecuROM thunk 0x01c30000 (called by sub_00432410):
 * 0x01c30000 swaps (a,b) -> 0x006f7ec0(dst,b,a) -> D3DXMatrixMultiply(dst,b,a), cdecl.
 * Split BADMUL logs for 0xaaaaaaaa (aa) and wiped-.x/.y (xy); no mprotect. */
void ps_re_sub_01c30000(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t ret = MR32(sp);
    uint32_t dst = MR32(sp + 4u);
    uint32_t a   = MR32(sp + 8u);
    uint32_t b   = MR32(sp + 12u);
    if (__builtin_expect(dst && a && b &&
            (((dst & 0x3fffu) <= 0x3fc0u && mem_is_committed(dst)) || mem_range_committed(dst, 64u)) &&
            (((a   & 0x3fffu) <= 0x3fc0u && mem_is_committed(a))   || mem_range_committed(a, 64u))   &&
            (((b   & 0x3fffu) <= 0x3fc0u && mem_is_committed(b))   || mem_range_committed(b, 64u)), 1)) {
        const uint32_t *ua = (const uint32_t *)(g_mem + a);
        const uint32_t *ub = (const uint32_t *)(g_mem + b);
        static int s_mul_aa = 0, s_mul_xy = 0;
        if (__builtin_expect(__atomic_load_n(&s_mul_aa, __ATOMIC_RELAXED) < 4 ||
                             __atomic_load_n(&s_mul_xy, __ATOMIC_RELAXED) < 4, 0)) {
            int bad = 0;
            uint32_t axy = (ua[0] | ua[4] | ua[8] | ua[1] | ua[5] | ua[9]) & 0x7fffffffu;
            uint32_t az  = (ua[2] | ua[6] | ua[10]) & 0x7fffffffu;
            uint32_t bxy = (ub[0] | ub[4] | ub[8] | ub[1] | ub[5] | ub[9]) & 0x7fffffffu;
            uint32_t bz  = (ub[2] | ub[6] | ub[10]) & 0x7fffffffu;
            if (ua[0] == 0xaaaaaaaau || ua[12] == 0xaaaaaaaau || ub[0] == 0xaaaaaaaau || ub[12] == 0xaaaaaaaau) bad = 1;
            else if ((axy == 0u && az != 0u) || (bxy == 0u && bz != 0u)) bad = 2;
            if ((bad == 1 && __atomic_fetch_add(&s_mul_aa, 1, __ATOMIC_RELAXED) < 4) ||
                (bad == 2 && __atomic_fetch_add(&s_mul_xy, 1, __ATOMIC_RELAXED) < 4)) {
                char buf[448];
                snprintf(buf, sizeof buf,
                         "BADMUL(%d) ret=%08x dst=%08x a=%08x b=%08x | a=%08x %08x %08x / %08x %08x %08x / %08x %08x %08x t=%08x %08x %08x | b=%08x %08x %08x / %08x %08x %08x / %08x %08x %08x t=%08x %08x %08x",
                         bad, ret, dst, a, b,
                         ua[0],ua[1],ua[2], ua[4],ua[5],ua[6], ua[8],ua[9],ua[10], ua[12],ua[13],ua[14],
                         ub[0],ub[1],ub[2], ub[4],ub[5],ub[6], ub[8],ub[9],ub[10], ub[12],ub[13],ub[14]);
                plat_fatal_log(buf);
            }
        }
        D3DXMatrixMultiply(g_mem + dst, g_mem + b, g_mem + a);
    }
    c->eax = dst;
    c->eip = ret;
    c->esp = sp + 4u;
}

/* ---------- helpers ---------- */
static inline void re_call_vtable(CPU *restrict c, uint32_t ret_va, uint32_t fn,
                                  uint32_t new_esp, uint32_t ecx_val, uint32_t eax_val, uint32_t edx_val) {
    c->esp = new_esp - 4u;
    MR32(c->esp) = ret_va;
    c->eax = eax_val; c->ecx = ecx_val; c->edx = edx_val;
    dispatch_indirect(c, fn);
}

/* sub_0080acb2 in nfs.exe is D3DXMatrixMultiplyTranspose (IAT 0x9675c8), NOT D3DXMatrixMultiply! */
static inline void re_mat4_mul_transpose(float *restrict out, const float *restrict a, const float *restrict b) {
#if defined(__aarch64__) && defined(__ARM_NEON)
    float32x4_t b0 = vld1q_f32(b + 0);
    float32x4_t b1 = vld1q_f32(b + 4);
    float32x4_t b2 = vld1q_f32(b + 8);
    float32x4_t b3 = vld1q_f32(b + 12);
    float32x4_t a0 = vld1q_f32(a + 0);
    float32x4_t a1 = vld1q_f32(a + 4);
    float32x4_t a2 = vld1q_f32(a + 8);
    float32x4_t a3 = vld1q_f32(a + 12);
    float32x4_t p0 = vfmaq_laneq_f32(vfmaq_laneq_f32(vfmaq_laneq_f32(vmulq_laneq_f32(b0, a0, 0), b1, a0, 1), b2, a0, 2), b3, a0, 3);
    float32x4_t p1 = vfmaq_laneq_f32(vfmaq_laneq_f32(vfmaq_laneq_f32(vmulq_laneq_f32(b0, a1, 0), b1, a1, 1), b2, a1, 2), b3, a1, 3);
    float32x4_t p2 = vfmaq_laneq_f32(vfmaq_laneq_f32(vfmaq_laneq_f32(vmulq_laneq_f32(b0, a2, 0), b1, a2, 1), b2, a2, 2), b3, a2, 3);
    float32x4_t p3 = vfmaq_laneq_f32(vfmaq_laneq_f32(vfmaq_laneq_f32(vmulq_laneq_f32(b0, a3, 0), b1, a3, 1), b2, a3, 2), b3, a3, 3);
    float32x4x2_t t01 = vtrnq_f32(p0, p1);
    float32x4x2_t t23 = vtrnq_f32(p2, p3);
    vst1q_f32(out + 0,  vcombine_f32(vget_low_f32(t01.val[0]),  vget_low_f32(t23.val[0])));
    vst1q_f32(out + 4,  vcombine_f32(vget_low_f32(t01.val[1]),  vget_low_f32(t23.val[1])));
    vst1q_f32(out + 8,  vcombine_f32(vget_high_f32(t01.val[0]), vget_high_f32(t23.val[0])));
    vst1q_f32(out + 12, vcombine_f32(vget_high_f32(t01.val[1]), vget_high_f32(t23.val[1])));
#else
    for (int r = 0; r < 4; r++)
        for (int col = 0; col < 4; col++)
            out[col * 4 + r] = a[r * 4 + 0] * b[0 + col] + a[r * 4 + 1] * b[4 + col]
                             + a[r * 4 + 2] * b[8 + col] + a[r * 4 + 3] * b[12 + col];
#endif
}

/* ---------- 0xbfbe40 double-buffered overflow arena + telemetry ---------- */
enum { OVF_ARENA_SIZE = 512u * 1024u };
static uint32_t g_ovf_base[2] = { 0u, 0u };
static uint32_t g_ovf_cur[2]  = { 0u, 0u };
static uint32_t g_ovf_slot    = 0u;
static uint32_t g_ovf_logs    = 0u;
static uint32_t g_drop_logs   = 0u;

uint32_t ps_bone_ovf_alloc(uint32_t aligned_bytes, uint32_t cur, uint32_t end, uint32_t tot_ovf) {
    uint32_t slot = __atomic_load_n(&g_ovf_slot, __ATOMIC_ACQUIRE) & 1u;
    if (__builtin_expect(!g_ovf_base[slot], 0)) {
        g_ovf_base[slot] = gh_alloc(OVF_ARENA_SIZE, 1, 16);
        g_ovf_cur[slot] = 0u;
    }
    uint32_t out = 0u;
    if (g_ovf_base[slot] && aligned_bytes <= OVF_ARENA_SIZE - g_ovf_cur[slot]) {
        out = g_ovf_base[slot] + g_ovf_cur[slot];
        g_ovf_cur[slot] += aligned_bytes;
    }
    if (__builtin_expect(g_ovf_logs < 16u, 0)) {
        g_ovf_logs++;
        char buf[192];
        snprintf(buf, sizeof buf, "BONE_OVF #%u: cur=%08x end=%08x req=%u tot_ovf=%u arena_slot=%u off=%u out=%08x",
                 g_ovf_logs, cur, end, aligned_bytes, tot_ovf, slot, g_ovf_cur[slot], out);
        plat_fatal_log(buf);
    }
    return out;
}

void ps_bone_ovf_swap(void) {
    uint32_t next = (__atomic_load_n(&g_ovf_slot, __ATOMIC_RELAXED) + 1u) & 1u;
    g_ovf_cur[next] = 0u;
    __atomic_store_n(&g_ovf_slot, next, __ATOMIC_RELEASE);
}

void ps_note_bone_drop(uint32_t src_va, uint32_t cnt, uint32_t hash) {
    if (__builtin_expect(g_drop_logs < 16u, 0)) {
        g_drop_logs++;
        char buf[160];
        snprintf(buf, sizeof buf, "BONE_DROP #%u: ptr=0 cnt=%u hash=%08x bfbe4c=%u bfbe50=%u",
                 g_drop_logs, cnt, hash, MR32(0xbfbe4cu), MR32(0xbfbe50u));
        plat_fatal_log(buf);
    }
    (void)src_va;
}

/* ---------- inline sub_006fb010 (cull mode) ---------- */
static inline void re_set_cull_mode(CPU *restrict c, uint32_t sp_scratch, uint32_t arg0, uint32_t arg1) {
    uint32_t mode = 1u;
    if ((MR8(arg0) & 2u) != 0u && MR8(0xa6189bu) != 0u) {
        uint32_t b1 = (arg1 >> 18) & 1u;
        uint32_t b2 = (MR32(0xa63c98u) == 2u) ? 1u : 0u;
        mode = (b1 ^ b2) ? 2u : 3u;
    }
    if (MR32(0xabff40u) == mode) return;
    MR32(0xabff40u) = mode;
    if (__builtin_expect(ps_fx_set_rs(0x16u, mode), 1)) return;
    uint32_t dev = MR32(0xbfc10cu);
    uint32_t fn = MR32(MR32(dev) + 0xe4u);
    uint32_t s = sp_scratch - 12u;
    MR32(s) = dev; MR32(s + 4u) = 0x16u; MR32(s + 8u) = mode;
    re_call_vtable(c, 0x6fb069u, fn, s, dev, fn, MR32(dev));
}

/* ---------- sub_00706860 ---------- */
static void re_706860_core(CPU *restrict c, uint32_t esi, uint32_t arg_pass, uint32_t arg_str, uint32_t arg_flag, uint32_t sp_scratch) {
    uint32_t target_str = 0u;
    if ((arg_flag & 0x20000000u) != 0u) {
        uint32_t ov = MR32(0xac10b0u);
        if (ov) target_str = ov;
        else target_str = (MR8(0xac10c0u) != 0u) ? 0x991610u : 0x991600u;
    } else {
        uint32_t ov = MR32(0xac10acu);
        target_str = ov ? ov : arg_str;
    }

    uint32_t tech_ent = 0u;
    if (target_str != 0u) {
        uint32_t begin = MR32(esi + 0x1cf8u);
        uint32_t end = MR32(esi + 0x1cfcu);
        if (end >= begin + 28u && mem_is_committed(target_str)) {
            const char *ts = (const char *)(g_mem + target_str);
            uint32_t tlen = (uint32_t)strlen(ts);
            for (uint32_t p = begin; p + 28u <= end; p += 28u) {
                uint32_t rb = MR32(p), re = MR32(p + 4u);
                if ((re - rb) == tlen && (tlen == 0u || (rb && memcmp(g_mem + rb, ts, tlen) == 0))) {
                    tech_ent = p;
                    break;
                }
            }
        }
    } else if (MR32(0xac10b4u) == 1u || arg_flag != 0u) {
        if (MR32(esi + 0x1d34u) != 0xffffffffu)
            tech_ent = esi + 0x1d24u;
        else
            tech_ent = esi + 0x1cccu;
    } else {
        tech_ent = esi + 0x1cccu;
    }

    if (!tech_ent) {
        if (MR8(0xacd900u) == 0u) MR8(0xacd900u) = 1u;
        tech_ent = esi + 0x1cccu;
    }

    uint32_t cur_fx = MR32(0xac10c4u);
    if (cur_fx == esi) {
        /* sub_00704c20(esi+0x1d08, tech_ent) */
        uint32_t s = sp_scratch - 8u;
        MR32(s) = esi + 0x1d08u; MR32(s + 4u) = tech_ent;
        c->esp = s - 4u; MR32(c->esp) = 0x706972u;
        sub_00704c20(c);
        if ((uint8_t)c->eax != 0u) return;
    }

    if (cur_fx != 0u) {
        uint32_t old_obj = MR32(cur_fx + 0x18u);
        if (__builtin_expect(!ps_fx_end_pass(old_obj), 0)) {
            uint32_t fn = MR32(MR32(old_obj) + 0x108u);
            uint32_t s = sp_scratch - 4u; MR32(s) = old_obj;
            re_call_vtable(c, 0x706992u, fn, s, old_obj, old_obj, fn);
        }
        old_obj = MR32(cur_fx + 0x18u);
        if (__builtin_expect(!ps_fx_end(old_obj), 0)) {
            uint32_t fn = MR32(MR32(old_obj) + 0x10cu);
            uint32_t s = sp_scratch - 4u; MR32(s) = old_obj;
            re_call_vtable(c, 0x7069a1u, fn, s, old_obj, fn, old_obj);
        }
        uint32_t vfn = MR32(MR32(cur_fx) + 0x14u);
        re_call_vtable(c, 0x7069aau, vfn, sp_scratch, cur_fx, vfn, MR32(cur_fx));
        MR32(0xac10c4u) = 0u;
    }

    uint32_t fx_obj = MR32(esi + 0x18u);
    uint32_t tidx = MR32(tech_ent + 0x10u);
    if (__builtin_expect(!fx_obj, 0)) {
        char buf[192];
        snprintf(buf, sizeof buf, "RE_BAD_FX: esi=%08x cur_fx=%08x tech_ent=%08x tidx=%08x pass=%u str=%08x flag=%08x esp=%08x ret=%08x",
                 esi, cur_fx, tech_ent, tidx, arg_pass, arg_str, arg_flag, sp_scratch + 16u, MR32(sp_scratch + 16u));
        plat_fatal_log(buf);
    }
    uint32_t th = 0u;
    if (__builtin_expect(!ps_fx_get_technique(fx_obj, tidx, &th), 0)) {
        uint32_t fn = MR32(MR32(fx_obj) + 0x30u);
        uint32_t s = sp_scratch - 8u; MR32(s) = fx_obj; MR32(s + 4u) = tidx;
        re_call_vtable(c, 0x7069c3u, fn, s, tidx, fn, MR32(fx_obj));
        th = c->eax;
    }
    if (__builtin_expect(!ps_fx_set_technique(fx_obj, th), 0)) {
        uint32_t fn = MR32(MR32(fx_obj) + 0xe8u);
        uint32_t s = sp_scratch - 8u; MR32(s) = fx_obj; MR32(s + 4u) = th;
        re_call_vtable(c, 0x7069d2u, fn, s, fx_obj, fn, MR32(fx_obj));
    }
    MR32(0xac10c4u) = esi;
    {
        uint32_t vfn = MR32(MR32(esi) + 0x10u);
        re_call_vtable(c, 0x7069e1u, vfn, sp_scratch, esi, vfn, MR32(esi));
    }
    uint32_t decl = MR32(esi + 0x1cu);
    if (__builtin_expect(!ps_fx_set_vertex_decl(decl), 0)) {
        uint32_t dev = MR32(0xbfc10cu);
        uint32_t fn = MR32(MR32(dev) + 0x15cu);
        uint32_t s = sp_scratch - 8u; MR32(s) = dev; MR32(s + 4u) = decl;
        re_call_vtable(c, 0x7069f5u, fn, s, MR32(dev), fn, decl);
    }
    uint32_t np_va = sp_scratch - 4u;
    if (__builtin_expect(!ps_fx_begin(fx_obj, np_va), 0)) {
        uint32_t fn = MR32(MR32(fx_obj) + 0xfcu);
        uint32_t s = np_va - 12u; MR32(s) = fx_obj; MR32(s + 4u) = np_va; MR32(s + 8u) = 1u;
        re_call_vtable(c, 0x706a0au, fn, s, MR32(fx_obj), fn, np_va);
    }
    MR32(esi + 0x10u) = MR32(np_va);
    if (__builtin_expect(!ps_fx_begin_pass(c, fx_obj, arg_pass), 0)) {
        uint32_t fn = MR32(MR32(fx_obj) + 0x100u);
        uint32_t s = sp_scratch - 8u; MR32(s) = fx_obj; MR32(s + 4u) = arg_pass;
        re_call_vtable(c, 0x706a24u, fn, s, fn, arg_pass, MR32(fx_obj));
    }
}

void ps_re_sub_00706860(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t esi = c->ecx;
    uint32_t arg_pass = MR32(sp + 4u);
    uint32_t arg_str  = MR32(sp + 8u);
    uint32_t arg_flag = MR32(sp + 12u);
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    c->esi = esi;
    re_706860_core(c, esi, arg_pass, arg_str, arg_flag, sp - 16u);
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 16u; /* POP32(eip) + ret 12 */
}

/* ---------- sub_00706600 ---------- */
static void re_706600_core(CPU *restrict c, uint32_t edi, uint32_t s1, uint32_t s2, uint32_t sp_scratch) {
    if (__builtin_expect(MR8(0xac10c0u) != 0u, 0)) {
        re_set_cull_mode(c, sp_scratch, s1, s2);
        return;
    }
    uint32_t w0 = MR32(s1),        w1 = MR32(s1 + 0x04u);
    uint32_t w2 = MR32(s1 + 0x20u), w3 = MR32(s1 + 0x24u);
    uint32_t w4 = MR32(s1 + 0x28u), w5 = MR32(s1 + 0x2cu);
    uint32_t w6 = MR32(s1 + 0x30u);
    uint32_t diff = (MR32(0xac10a4u) ^ edi) | (MR32(0xac10a0u) ^ s2)
                  | (MR32(0xacb6dcu) ^ w0)  | (MR32(0xacb6e0u) ^ w1)
                  | (MR32(0xacb6fcu) ^ w2)  | (MR32(0xacb700u) ^ w3)
                  | (MR32(0xacb704u) ^ w4)  | (MR32(0xacb708u) ^ w5)
                  | (MR32(0xacb70cu) ^ w6);
    if (__builtin_expect(diff == 0u, 1)) return;

    MR32(0xac10a4u) = edi; MR32(0xac10a0u) = s2;
    MR32(0xacb6dcu) = w0;  MR32(0xacb6e0u) = w1;
    MR32(0xacb6fcu) = w2;  MR32(0xacb700u) = w3;
    MR32(0xacb704u) = w4;  MR32(0xacb708u) = w5;
    MR32(0xacb70cu) = w6;

    re_set_cull_mode(c, sp_scratch, s1, s2);
    {
        static uint32_t s_sr_calls = 0, s_sr_l6 = 0;
        uint32_t n = ++s_sr_calls;
        int trace_6 = (MR32(0xabb510u) == 6u && s_sr_l6 < 6u && (n % 250u == 0u));
        uint32_t pre_cull = MR32(0xabff40u), pre_c98 = MR32(0xa63c98u);
        uint32_t s = sp_scratch - 4u; MR32(s) = s1;
        c->ecx = edi; c->esp = s - 4u; MR32(c->esp) = 0x7066e4u;
        sub_006fb6c0(c);
        if (trace_6) {
            s_sr_l6++;
            char buf[220];
            snprintf(buf, sizeof buf, "SR5_6fb6c0#%u: edi=%08x s1=%08x(w0=%08x w1=%08x) s2=%08x cull=%u->%u c98=%u->%u",
                     s_sr_l6, edi, s1, w0, w1, s2, pre_cull, MR32(0xabff40u), pre_c98, MR32(0xa63c98u));
            plat_fatal_log(buf);
        }
    }
    int32_t ntex = (int32_t)MR32(s1 + 0x8u);
    uint32_t fx_obj = MR32(edi + 0x18u);
    for (int32_t i = 0; i < ntex; i++) {
        uint32_t p = s1 + 0xcu + (uint32_t)i * 4u;
        uint32_t h = MR32(p), tx = MR32(p + 0x14u);
        if (__builtin_expect(!ps_fx_set_texture(fx_obj, h, tx), 0)) {
            uint32_t fn = MR32(MR32(fx_obj) + 0xd0u);
            uint32_t s = sp_scratch - 12u;
            MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = tx;
            re_call_vtable(c, 0x70670bu, fn, s, h, fx_obj, fn);
        }
    }
    {
        static uint32_t s_sr_c7 = 0, s_sr_l7 = 0;
        uint32_t n = ++s_sr_c7;
        int trace_7 = (MR32(0xabb510u) == 6u && s_sr_l7 < 6u && (n % 250u == 0u));
        uint32_t mat = MR32(s1 + 0x4u);
        uint32_t pre_cull = MR32(0xabff40u), pre_c98 = MR32(0xa63c98u);
        uint32_t s = sp_scratch - 4u; MR32(s) = mat;
        c->ecx = edi; c->esp = s - 4u; MR32(c->esp) = 0x706729u;
        sub_00701930(c);
        if (trace_7) {
            s_sr_l7++;
            char buf[220];
            snprintf(buf, sizeof buf, "SR5_701930#%u: edi=%08x mat=%08x cull=%u->%u c98=%u->%u",
                     s_sr_l7, edi, mat, pre_cull, MR32(0xabff40u), pre_c98, MR32(0xa63c98u));
            plat_fatal_log(buf);
        }
    }
    uint32_t h_a88 = MR32(edi + 0x1a88u);
    if (h_a88 != 0u) {
        if ((int8_t)(uint8_t)s2 < 0) {
            int32_t prev = (int32_t)MRF32(0xa64868u);
            MR32(0xa64868u) = MR32(0x990730u);
            if (prev != 6) {
                uint32_t fb = MR32(0x990730u);
                if (__builtin_expect(!ps_fx_set_float(fx_obj, h_a88, fb), 0)) {
                    uint32_t fn = MR32(MR32(fx_obj) + 0x78u);
                    uint32_t s = sp_scratch - 12u;
                    MR32(s) = fx_obj; MR32(s + 4u) = h_a88; MR32(s + 8u) = fb;
                    re_call_vtable(c, 0x70676fu, fn, s, h_a88, fx_obj, fn);
                }
            }
        } else {
            int32_t prev = (int32_t)MRF32(0xa64868u);
            MR32(0xa64868u) = 0x3f800000u;
            if (prev != 1) {
                if (__builtin_expect(!ps_fx_set_float(fx_obj, h_a88, 0x3f800000u), 0)) {
                    uint32_t fn = MR32(MR32(fx_obj) + 0x78u);
                    uint32_t s = sp_scratch - 12u;
                    MR32(s) = fx_obj; MR32(s + 4u) = h_a88; MR32(s + 8u) = 0x3f800000u;
                    re_call_vtable(c, 0x7067a6u, fn, s, fn, h_a88, MR32(fx_obj));
                }
            }
        }
    }
    if (__builtin_expect(MR32(0xabb510u) == 6u, 0)) {
        uint32_t h_cb8 = MR32(edi + 0x1cb8u);
        if (h_cb8 != 0u) {
            uint32_t fctx = MR32(0xac6f14u);
            if (MR32(fctx + 0x2cu) == 0u) {
                int32_t prev = (int32_t)MRF32(0xa63c08u);
                MR32(0xa63c08u) = 0u;
                if (prev != 0 && !ps_fx_set_float(fx_obj, h_cb8, 0u)) {
                    uint32_t fn = MR32(MR32(fx_obj) + 0x78u);
                    uint32_t s = sp_scratch - 12u;
                    MR32(s) = fx_obj; MR32(s + 4u) = h_cb8; MR32(s + 8u) = 0u;
                    re_call_vtable(c, 0x7067fbu, fn, s, h_cb8, fx_obj, fn);
                }
            } else {
                int32_t bval = (int32_t)(int8_t)MR8(MR32(s1 + 0x4u) + 0x3cu);
                uint32_t s = sp_scratch - 4u; MR32(s) = (uint32_t)bval;
                c->esp = s - 4u; MR32(c->esp) = 0x70680fu;
                sub_0075fee0(c);
                c->ecx = c->eax; c->esp = s - 4u; MR32(c->esp) = 0x706816u;
                sub_0075fef0(c);
                float fv = (float)c->st[c->top & 7];
                c->top = (c->top + 1) & 7;
                int32_t prev = (int32_t)MRF32(0xa63c08u);
                MRF32(0xa63c08u) = fv;
                if (prev != (int32_t)fv) {
                    uint32_t fb; memcpy(&fb, &fv, 4u);
                    if (!ps_fx_set_float(fx_obj, h_cb8, fb)) {
                        uint32_t fn = MR32(MR32(fx_obj) + 0x78u);
                        uint32_t s2p = sp_scratch - 12u;
                        MR32(s2p) = fx_obj; MR32(s2p + 4u) = h_cb8; MR32(s2p + 8u) = fb;
                        re_call_vtable(c, 0x70684cu, fn, s2p, fn, h_cb8, MR32(fx_obj));
                    }
                }
            }
        }
    }
}

void ps_re_sub_00706600(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t edi = c->ecx;
    uint32_t s1 = MR32(sp + 4u);
    uint32_t s2 = MR32(sp + 8u);
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    re_706600_core(c, edi, s1, s2, sp - 16u);
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 12u; /* POP32(eip) + ret 8 */
}

/* ---------- sub_00701700 fast early-out wrapper ---------- */
static inline void re_701700_call(CPU *restrict c, uint32_t esi, uint32_t arg2, uint32_t arg3, uint32_t sp_scratch) {
    uint32_t fctx = MR32(0xac6f14u);
    if (__builtin_expect(!fctx || MR32(fctx + 0x58u) == 0u || MR8(0xac10c1u) != 0u ||
                         MR32(0xac10b4u) == 1u || MR32(esi + 0x1ba0u) == 0u, 1))
        return;
    uint32_t sp1 = sp_scratch - 8u;
    MR32(sp1) = arg2; MR32(sp1 + 4u) = arg3;
    c->ebx = arg3; c->esi = esi; c->edi = arg2;
    c->ecx = esi; c->esp = sp1 - 4u; MR32(c->esp) = 0x706ac4u;
    sub_00701700(c);
}

/* ---------- sub_00701690 direct native helper ---------- */
static inline void re_701690_direct(CPU *restrict c, uint32_t arg1, uint32_t arg2, uint32_t sp_scratch) {
    uint32_t esi = arg1 + 0x52u;
    uint32_t vidx = MR32(esi - 10u);
    uint32_t vtbl = MR32(MR32(0xffd6e4u));
    uint32_t vb = MR32((vidx << 4) + vtbl + 4u);
    uint32_t stride = (uint32_t)MR16(esi) & 0x7fffu;
    if (__builtin_expect(!ps_fx_set_stream_source(0u, vb, 0u, stride), 0)) {
        uint32_t dev = MR32(0xbfc10cu);
        uint32_t vt = MR32(dev);
        uint32_t fn = MR32(vt + 0x190u);
        uint32_t s = sp_scratch - 20u;
        MR32(s) = dev; MR32(s + 4u) = 0u; MR32(s + 8u) = vb; MR32(s + 12u) = 0u; MR32(s + 16u) = stride;
        re_call_vtable(c, 0x7016ceu, fn, s, dev, fn, vt);
    }
    if (__builtin_expect(!ps_fx_set_indices(arg2), 0)) {
        uint32_t dev = MR32(0xbfc10cu);
        uint32_t vt = MR32(dev);
        uint32_t fn = MR32(vt + 0x1a0u);
        uint32_t s = sp_scratch - 8u;
        MR32(s) = dev; MR32(s + 4u) = arg2;
        re_call_vtable(c, 0x7016e8u, fn, s, vt, fn, dev);
    }
}

/* ---------- sub_00706ab0 ---------- */
void ps_re_sub_00706ab0(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t arg2 = MR32(sp + 8u);
    uint32_t arg3 = MR32(sp + 12u);
    uint32_t arg4 = MR32(sp + 16u);
    uint32_t arg5 = MR32(sp + 20u);
    uint32_t esi = c->ecx;
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    c->ebx = arg3; c->esi = esi; c->edi = arg2;
    re_701700_call(c, esi, arg2, arg3, sp - 12u);
    re_706600_core(c, esi, arg2, arg3, sp - 16u);
    {
        uint32_t fn = MR32(MR32(esi) + 4u);
        uint32_t sp3 = sp - 28u;
        MR32(sp3) = arg4; MR32(sp3 + 4u) = arg5; MR32(sp3 + 8u) = 0u; MR32(sp3 + 12u) = arg2;
        re_call_vtable(c, 0x706ae3u, fn, sp3, esi, fn, arg4);
    }
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 24u; /* POP32(eip) + ret 20 (nfs.exe: c2 14 00) */
}

/* ---------- sub_00701b50 ---------- */
static inline void re_set_mat4(CPU *restrict c, uint32_t sp_scratch, uint32_t fx_obj, uint32_t h, const float *m, uint32_t ret_va) {
    if (__builtin_expect(ps_fx_set_raw_matrix4_ptr(fx_obj, h, (const uint32_t *)m), 1)) return;
    uint32_t gva = sp_scratch - 64u;
    memcpy(g_mem + gva, m, 64u);
    uint32_t fn = MR32(MR32(fx_obj) + 0x138u);
    uint32_t s = gva - 20u;
    MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = gva; MR32(s + 12u) = 0u; MR32(s + 16u) = 64u;
    re_call_vtable(c, ret_va, fn, s, fx_obj, h, fn);
}

static inline void re_set_vec4(CPU *restrict c, uint32_t sp_scratch, uint32_t fx_obj, uint32_t h, const float *v, uint32_t ret_va) {
    if (__builtin_expect(ps_fx_set_raw_vec4_ptr(fx_obj, h, (const uint32_t *)v), 1)) return;
    uint32_t gva = sp_scratch - 16u;
    memcpy(g_mem + gva, v, 16u);
    uint32_t fn = MR32(MR32(fx_obj) + 0x138u);
    uint32_t s = gva - 20u;
    MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = gva; MR32(s + 12u) = 0u; MR32(s + 16u) = 16u;
    re_call_vtable(c, ret_va, fn, s, fx_obj, h, fn);
}

void ps_re_sub_00701b50(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t edi = MR32(sp + 4u);
    uint32_t ebx = MR32(sp + 8u);
    uint32_t flag = (uint8_t)MR8(sp + 12u);
    uint32_t esi = c->ecx;
    uint32_t d_edi = MR32(0xacd8f8u) - edi;
    uint32_t d_ebx = MR32(0xac1090u) - ebx;
    uint32_t d_esi = MR32(0xac1094u) - esi;
    if (__builtin_expect((d_edi | d_ebx | d_esi) == 0u, 1)) {
        c->eax = 0u; c->ecx = 0u; c->edx = 0u;
        c->cf = 0; c->pf = 1; c->af = 0; c->zf = 1; c->sf = 0; c->of = 0;
        c->eip = MR32(sp);
        c->esp = sp + 20u; /* POP32(eip) + ret 16 */
        return;
    }
    MR32(0xacd8f8u) = edi;
    MR32(0xac1090u) = ebx;
    MR32(0xac1094u) = esi;

    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    uint32_t sp_s = (sp - 16u) & ~15u;
    uint32_t fx_obj = MR32(esi + 0x18u);

    c->ecx = ebx; c->esp = sp_s - 4u; MR32(c->esp) = 0x701ba9u;
    sub_004b5ef0(c);
    uint32_t view_m;
    if (flag) {
        c->ecx = ebx; c->esp = sp_s - 4u; MR32(c->esp) = 0x701bb6u;
        sub_004b5f00(c);
        view_m = c->eax;
    } else {
        view_m = ebx + 0x180u;
    }
    float tmp_m[16];
    re_mat4_mul_transpose(tmp_m, (const float *)(g_mem + edi), (const float *)(g_mem + view_m));
    re_set_mat4(c, sp_s, fx_obj, MR32(esi + 0x14c0u), tmp_m, 0x701beeu);

    if (MR8(0xac10c0u) != 0u) goto done;

    c->esp = sp_s - 8u; MR32(c->esp + 4u) = 0x1fu; MR32(c->esp) = 0x701c08u;
    sub_004b5350(c);
    c->ecx = c->eax; c->esp = sp_s - 4u; MR32(c->esp) = 0x701c12u;
    sub_004b5ef0(c);

    uint32_t h_1628 = MR32(esi + 0x1628u);
    if (h_1628 && d_edi) {
        /* Exact nfs.exe 0x701c22 layout: contiguous 4x4 matrix at va_o[0..64):
         *   row0 = normalize(edi+0x00), row1 = normalize(edi+0x10), row2 = cross(row0, row1), row3 = (0,0,0,1). */
        uint32_t va_o = sp_s - 64u;
        uint32_t va_a = va_o, va_b = va_o + 16u, va_c = va_o + 32u;
        uint32_t s = va_o - 8u;
        MR32(s) = va_a; MR32(s + 4u) = edi;
        c->esp = s - 4u; MR32(c->esp) = 0x701c2du; sub_00433f10(c);
        MR32(s) = va_b; MR32(s + 4u) = edi + 0x10u;
        c->esp = s - 4u; MR32(c->esp) = 0x701c3bu; sub_00433f10(c);
        s = va_o - 12u;
        MR32(s) = va_c; MR32(s + 4u) = va_a; MR32(s + 8u) = va_b;
        c->esp = s - 4u; MR32(c->esp) = 0x701c4fu; sub_00434280(c);
        MR32(va_o + 48u) = 0u; MR32(va_o + 52u) = 0u; MR32(va_o + 56u) = 0u; MR32(va_o + 60u) = 0x3f800000u;
        re_set_mat4(c, va_o, fx_obj, h_1628, (const float *)(g_mem + va_o), 0x701c70u);
    }

    uint32_t h_4f8 = MR32(esi + 0x4f8u);
    if (h_4f8) {
        re_mat4_mul_transpose(tmp_m, (const float *)(g_mem + edi), (const float *)(g_mem + ebx + 0x100u));
        re_set_mat4(c, sp_s, fx_obj, h_4f8, tmp_m, 0x701ca9u);
    }

    uint32_t h_4d0 = MR32(esi + 0x4d0u);
    if (h_4d0) {
        const float *src = (const float *)(g_mem + edi);
        float tr_m[16];
        for (int r = 0; r < 4; r++)
            for (int col = 0; col < 4; col++)
                tr_m[col * 4 + r] = src[r * 4 + col];
        re_set_mat4(c, sp_s, fx_obj, h_4d0, tr_m, 0x701cdeu);
    }

    if (MR32(MR32(0xac6f14u) + 0x58u) != 0u) {
        static uint32_t s_sr_c5 = 0, s_sr_l5 = 0;
        int trace_5 = (++s_sr_c5 >= 5000u && s_sr_l5 < 3u);
        c->esp = sp_s - 8u; MR32(c->esp + 4u) = 0x1du; MR32(c->esp) = 0x701cf5u;
        sub_004b5350(c);
        uint32_t r5350 = c->eax;
        c->ecx = r5350; c->esp = sp_s - 4u; MR32(c->esp) = 0x701cffu;
        sub_004b5ef0(c);
        uint32_t m_sh = c->eax;
        if (trace_5) {
            s_sr_l5++;
            const float *mf = (m_sh && mem_range_committed(m_sh, 64u)) ? (const float *)(g_mem + m_sh) : NULL;
            char buf[260];
            snprintf(buf, sizeof buf, "SR5_5350_5ef0#%u: 1d->%08x 5ef0->%08x r0=(%.3g,%.3g,%.3g,%.3g) r3=(%.3g,%.3g,%.3g,%.3g)",
                     s_sr_l5, r5350, m_sh,
                     mf ? mf[0] : 0.f, mf ? mf[1] : 0.f, mf ? mf[2] : 0.f, mf ? mf[3] : 0.f,
                     mf ? mf[12] : 0.f, mf ? mf[13] : 0.f, mf ? mf[14] : 0.f, mf ? mf[15] : 0.f);
            plat_fatal_log(buf);
        }
        uint32_t h_1948 = MR32(esi + 0x1948u);
        uint32_t h_1920 = MR32(esi + 0x1920u);
        if (h_1948 || h_1920) {
            /* nfs.exe 0x701d0a & 0x701d3d both call D3DXMatrixMultiplyTranspose(world, m_sh). */
            re_mat4_mul_transpose(tmp_m, (const float *)(g_mem + edi), (const float *)(g_mem + m_sh));
            if (h_1948) re_set_mat4(c, sp_s, fx_obj, h_1948, tmp_m, 0x701d34u);
            if (h_1920) re_set_mat4(c, sp_s, fx_obj, h_1920, tmp_m, 0x701d67u);
        }
        uint32_t h_1998 = MR32(esi + 0x1998u);
        if (h_1998 && d_ebx) {
            static uint32_t s_sr_l2 = 0;
            c->ebx = ebx; c->esp = sp_s - 4u; MR32(c->esp) = 0x701d7cu; sub_004be670(c);
            uint32_t b_idx = c->eax;
            uint32_t src_m = (b_idx << 6) + 0xd75f00u;
            uint32_t va_o = sp_s - 64u;
            uint32_t s = va_o - 8u; MR32(s) = va_o; MR32(s + 4u) = src_m;
            c->esp = s - 4u; MR32(c->esp) = 0x701d8fu; sub_00432450(c);
            if (s_sr_l2 < 2u && mem_range_committed(src_m, 64u) && mem_range_committed(va_o, 64u)) {
                s_sr_l2++;
                const float *si = (const float *)(g_mem + src_m);
                const float *so = (const float *)(g_mem + va_o);
                char buf[380];
                snprintf(buf, sizeof buf, "SR5_432450#%u: bidx=%u src=[%.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g] out=[%.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g]",
                         s_sr_l2, b_idx,
                         si[0],si[1],si[2],si[3], si[4],si[5],si[6],si[7], si[8],si[9],si[10],si[11], si[12],si[13],si[14],si[15],
                         so[0],so[1],so[2],so[3], so[4],so[5],so[6],so[7], so[8],so[9],so[10],so[11], so[12],so[13],so[14],so[15]);
                plat_fatal_log(buf);
            }
            re_set_mat4(c, va_o, fx_obj, h_1998, (const float *)(g_mem + va_o), 0x701db0u);
        }
    }

    uint32_t h_d18 = MR32(esi + 0xd18u), h_d40 = MR32(esi + 0xd40u);
    if (h_d18 || h_d40) {
        uint32_t v60 = sp_s - 32u, v70 = sp_s - 16u;
        uint32_t s = v60 - 16u;
        MR32(s) = ebx; MR32(s + 4u) = edi; MR32(s + 8u) = v60; MR32(s + 12u) = v70;
        c->ecx = esi; c->esp = s - 4u; MR32(c->esp) = 0x701dd8u;
        sub_006fb1a0(c);
        if (h_d18) re_set_vec4(c, v60, fx_obj, h_d18, (const float *)(g_mem + v60), 0x701dfau);
        if (h_d40 && d_edi) re_set_vec4(c, v60, fx_obj, h_d40, (const float *)(g_mem + v70), 0x701e23u);
    }

done:
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 20u; /* POP32(eip) + ret 16 */
}

/* ---------- sub_004b7910 (replaces 391 x87 insns & g_mem spills) ---------- */
static inline void re_set_idx_vec4(CPU *restrict c, uint32_t sp_scratch, uint32_t edi, uint32_t idx, const float *v) {
    uint32_t fx_obj = MR32(edi + 0x18u);
    uint32_t h = MR32(edi + idx * 0x28u + 0x48u);
    if (__builtin_expect(ps_fx_set_raw_vec4_ptr(fx_obj, h, (const uint32_t *)v), 1)) return;
    if (!h || !fx_obj) return;
    uint32_t gva = sp_scratch - 16u;
    memcpy(g_mem + gva, v, 16u);
    uint32_t fn = MR32(MR32(fx_obj) + 0x138u);
    uint32_t s = gva - 20u;
    MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = gva; MR32(s + 12u) = 0u; MR32(s + 16u) = 16u;
    re_call_vtable(c, 0x6fb134u, fn, s, fx_obj, h, fn);
}

void ps_re_sub_004b7910(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t ecx = c->ecx;
    uint32_t edi = c->edi; /* nfs.exe 0x4ca710 passes effect wrapper in edi, object container in ecx! */
    uint32_t obj = MR32(ecx + 0x8u);
    if (__builtin_expect(MR32(0xac0c18u) == obj, 1)) {
        c->eip = MR32(sp);
        c->esp = sp + 4u;
        return;
    }
    MR32(0xac0c18u) = obj;
    uint32_t base = obj + 0x54u;
    const float *f = (const float *)(g_mem + base);
    /* Direct register-only FP (exact double intermediates matching x87 semantics). */
    double s10 = (double)MRF32(obj + 0x64u);
    float v40[4] = {
        (float)((double)f[0x14/4] * s10),
        (float)((double)f[0x18/4] * s10),
        (float)((double)f[0x1c/4] * s10),
        MRF32(obj + 0x84u)
    };
    double s20 = (double)f[0x20/4];
    float v80[4] = {
        (float)((double)f[0x24/4] * s20 - (double)v40[0]),
        (float)((double)f[0x28/4] * s20 - (double)v40[1]),
        (float)((double)f[0x2c/4] * s20 - (double)v40[2]),
        (float)((double)f[0x34/4] - (double)v40[3])
    };
    double k1 = (double)MRF32(0xa9b920u);
    double s44 = (double)f[0x44/4];
    double s44k = s44 * k1;
    float v30[4] = {
        (float)((double)f[0x48/4] * s44k),
        (float)((double)f[0x4c/4] * s44k),
        (float)((double)f[0x50/4] * s44k),
        0.0f
    };
    double s54k = (double)f[0x54/4] * k1;
    float va0[4] = {
        (float)((double)f[0x58/4] * s54k - (double)v30[0]),
        (float)((double)f[0x5c/4] * s54k - (double)v30[1]),
        (float)((double)f[0x60/4] * s54k - (double)v30[2]),
        0.0f
    };
    double k05 = MRF64(0x9fa7b0u);
    double s9ck = (double)f[0x9c/4] * k05;
    float v20[4] = {
        (float)((double)f[0xa0/4] * s9ck),
        (float)((double)f[0xa4/4] * s9ck),
        (float)((double)f[0xa8/4] * s9ck),
        0.0f
    };
    double sack = (double)f[0xac/4] * k05;
    float v50[4] = {
        (float)((double)f[0xb0/4] * sack - (double)v20[0]),
        (float)((double)f[0xb4/4] * sack - (double)v20[1]),
        (float)((double)f[0xb8/4] * sack - (double)v20[2]),
        0.0f
    };
    double keps = MRF64(0x9fac40u);
    float v10[4] = {
        (float)((double)f[0x00/4] + keps),
        (float)((double)f[0x38/4] + keps),
        (float)((double)f[0x90/4] + keps),
        (float)((double)f[0x64/4] + keps)
    };
    float min_f = MRF32(0x9fad20u);
    float f94 = f[0x94/4], f04 = f[0x04/4];
    float c8 = (f94 <= min_f) ? min_f : f94;
    float cc = (f04 <= min_f) ? min_f : f04;
    float v70[4] = { f04, f94, (float)(1.0 / (double)cc), (float)(1.0 / (double)c8) };
    float v90[4] = { f[0x08/4], f[0x3c/4], f[0xbc/4], (float)((double)f[0xc0/4] - (double)f[0xbc/4]) };
    float vb0[4] = { f[0x0c/4], f[0x40/4], f[0x98/4], f[0xc4/4] };
    float f38 = f[0x38/4];
    float v60[4] = { f38, f38, f38, f38 };

    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    uint32_t sp_s = sp - 16u;
    re_set_idx_vec4(c, sp_s, edi, 0x2du, v40);
    re_set_idx_vec4(c, sp_s, edi, 0x2eu, v80);
    re_set_idx_vec4(c, sp_s, edi, 0x74u, v30);
    re_set_idx_vec4(c, sp_s, edi, 0x76u, va0);
    re_set_idx_vec4(c, sp_s, edi, 0x35u, v20);
    re_set_idx_vec4(c, sp_s, edi, 0x34u, v50);
    if (MR32(edi + 0x1290u)) re_set_idx_vec4(c, sp_s, edi, 0x75u, v60);
    if (MR32(edi + 0x8b8u)) {
        uint32_t fx_obj = MR32(edi + 0x18u);
        uint32_t h = MR32(edi + 0x8b8u);
        uint32_t fb; memcpy(&fb, &f[0x90/4], 4u);
        if (!ps_fx_set_float(fx_obj, h, fb)) {
            uint32_t fn = MR32(MR32(fx_obj) + 0x78u);
            uint32_t s = sp_s - 12u;
            MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = fb;
            re_call_vtable(c, 0x4b7d3cu, fn, s, fx_obj, h, fn);
        }
    }
    if (MR32(edi + 0x390u)) re_set_idx_vec4(c, sp_s, edi, 0x15u, v10);
    if (MR32(edi + 0x3b8u)) re_set_idx_vec4(c, sp_s, edi, 0x16u, v70);
    if (MR32(edi + 0x3e0u)) re_set_idx_vec4(c, sp_s, edi, 0x17u, v90);
    if (MR32(edi + 0x408u)) re_set_idx_vec4(c, sp_s, edi, 0x18u, vb0);

    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 4u;
}

/* ---------- sub_004b27e0_ring ---------- */
void ps_re_sub_004b27e0_ring(CPU *restrict c, uint32_t snap_ring) {
    uint32_t sp = c->esp;
    uint32_t pass = c->edx;
    uint32_t sp_arg0 = MR32(sp + 4u);
    if (__builtin_expect(snap_ring >= 5u, 0))
        snap_ring = __atomic_load_n((const uint32_t *)(g_mem + 0xac7900u), __ATOMIC_ACQUIRE) % 5u;
    if ((int32_t)pass == -1 || (int32_t)pass >= 15) {
        c->eip = MR32(sp); c->esp = sp + 8u; return;
    }
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    uint32_t ebp = (snap_ring * 15u + pass) * 12u + 0xac7968u;
    uint32_t sp_s = sp - 24u;
    {
        c->ecx = 0xac6ec0u; c->ebp = ebp; c->esp = sp_s - 4u; MR32(c->esp) = 0x4b2819u;
        sub_00700c90(c);
        if ((uint8_t)c->eax != 0u) goto out;
    }
    uint32_t start = MR32(ebp), end = MR32(ebp + 4u);
    if (end <= start) goto out;

    uint32_t vb_idx = MR32(snap_ring * 4u + 0xac7904u);
    uint32_t vb_tbl = MR32(MR32(0xffd6e4u));
    uint32_t vb = MR32((vb_idx << 4) + vb_tbl + 4u);
    uint32_t l_off = MR32(snap_ring * 4u + 0xac7918u) << 5;
    uint32_t l_sz  = MR32(snap_ring * 4u + 0xac792cu) << 5;
    uint32_t l_ptr_va = sp_s - 4u;
    {
        uint32_t fn = MR32(MR32(vb) + 0x2cu);
        uint32_t s = l_ptr_va - 20u;
        MR32(s) = vb; MR32(s + 4u) = l_off; MR32(s + 8u) = l_sz; MR32(s + 12u) = l_ptr_va; MR32(s + 16u) = 0x1800u;
        re_call_vtable(c, 0x4b2873u, fn, s, fn, l_ptr_va, MR32(vb));
    }
    uint32_t dst_va = MR32(l_ptr_va), src_va = MR32(0xac7d0cu);
    if (dst_va && src_va && l_sz) memcpy(g_mem + dst_va, g_mem + src_va, l_sz);
    {
        uint32_t fn = MR32(MR32(vb) + 0x30u);
        uint32_t s = sp_s - 4u; MR32(s) = vb;
        re_call_vtable(c, 0x4b2890u, fn, s, MR32(vb), fn, l_sz);
    }
    uint32_t dev = MR32(MR32(0xac6ed4u));
    if (__builtin_expect(!ps_fx_set_stream_source(0u, vb, 0u, 0x20u), 0)) {
        uint32_t fn = MR32(MR32(dev) + 0x190u);
        uint32_t s = sp_s - 20u;
        MR32(s) = dev; MR32(s + 4u) = 0u; MR32(s + 8u) = vb; MR32(s + 12u) = 0u; MR32(s + 16u) = 0x20u;
        re_call_vtable(c, 0x4b28a9u, fn, s, MR32(dev), fn, vb);
    }
    uint32_t base_ent = MR32(snap_ring * 4u + 0xac7940u);
    uint32_t cull = MR32(ebp + 8u);
    for (uint32_t i = start; i < end; i++) {
        uint32_t ent = base_ent + i * 24u;
        uint32_t fx_wrap = MR32(ent + 0xcu);
        c->esi = ent;
        re_706860_core(c, fx_wrap, 0u, 0u, 0u, sp_s - 8u);
        uint32_t mat = MR32(ent + 0x10u);
        if (mat) {
            uint32_t s = sp_s - 4u; MR32(s) = mat;
            c->ecx = fx_wrap; c->esp = s - 4u; MR32(c->esp) = 0x4b28f6u;
            sub_00706550(c);
        }
        if (MR32(0xabff40u) != cull) {
            MR32(0xabff40u) = cull;
            if (__builtin_expect(!ps_fx_set_rs(0x16u, cull), 0)) {
                uint32_t fn = MR32(MR32(dev) + 0xe4u);
                uint32_t s = sp_s - 12u; MR32(s) = dev; MR32(s + 4u) = 0x16u; MR32(s + 8u) = cull;
                re_call_vtable(c, 0x4b2914u, fn, s, cull, MR32(dev), fn);
            }
        }
        uint32_t cb_arg = MR32(ent + 0x14u);
        if (cb_arg) {
            uint32_t fn = MR32(MR32(fx_wrap) + 4u);
            uint32_t s = sp_s - 16u;
            MR32(s) = cb_arg; MR32(s + 4u) = sp_arg0; MR32(s + 8u) = 0u; MR32(s + 12u) = 0u;
            re_call_vtable(c, 0x4b292eu, fn, s, fx_wrap, fn, MR32(fx_wrap));
        }
        uint32_t fx_obj = MR32(fx_wrap + 0x18u);
        if (__builtin_expect(!ps_fx_commit_changes(c, fx_obj), 0)) {
            uint32_t fn = MR32(MR32(fx_obj) + 0x104u);
            uint32_t s = sp_s - 4u; MR32(s) = fx_obj;
            re_call_vtable(c, 0x6fb07eu, fn, s, fx_obj, fn, MR32(fx_obj));
        }
        uint32_t mode = MR32(ent);
        if (mode == 0u) {
            uint32_t sv = MR32(ent + 8u);
            if (__builtin_expect(!ps_d3d9_draw_prim(6u, sv, 2u), 0)) {
                uint32_t fn = MR32(MR32(dev) + 0x144u);
                uint32_t s = sp_s - 16u; MR32(s) = dev; MR32(s + 4u) = 6u; MR32(s + 8u) = sv; MR32(s + 12u) = 2u;
                re_call_vtable(c, 0x4b2986u, fn, s, sv, fn, MR32(dev));
            }
        } else if (mode == 1u) {
            uint32_t sv = MR32(ent + 8u), cnt = MR32(ent + 4u) - 1u;
            if (__builtin_expect(!ps_d3d9_draw_prim(3u, sv, cnt), 0)) {
                uint32_t fn = MR32(MR32(dev) + 0x144u);
                uint32_t s = sp_s - 16u; MR32(s) = dev; MR32(s + 4u) = 3u; MR32(s + 8u) = sv; MR32(s + 12u) = cnt;
                re_call_vtable(c, 0x4b2986u, fn, s, sv, fn, MR32(dev));
            }
        } else if (mode == 2u) {
            uint32_t sv = MR32(ent + 8u);
            if (__builtin_expect(!ps_d3d9_draw_prim(5u, sv, 2u), 0)) {
                uint32_t fn = MR32(MR32(dev) + 0x144u);
                uint32_t s = sp_s - 16u; MR32(s) = dev; MR32(s + 4u) = 5u; MR32(s + 8u) = sv; MR32(s + 12u) = 2u;
                re_call_vtable(c, 0x4b2986u, fn, s, sv, fn, MR32(dev));
            }
        }
    }
out:
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 8u; /* POP32(eip) + ret 4 */
}

/* ---------- sub_00459f50 (direct C dispatch for 4ca760 / 4ca790 / 4ca740) ---------- */
static void re_459f50_core(CPU *restrict c, uint32_t esi, uint32_t arg1, uint32_t sp_scratch) {
    uint32_t cur = MR32(esi + 0x50u);
    uint32_t end = MR32(esi + 0x4cu);
    while (cur < end) {
        uint32_t cnt = MR32(esi);
        MR32(esi) = cnt - 1u;
        if (cnt == 0u) break;
        uint32_t fn = MR32(cur);
        if (fn == 0x004ca760u) {
            uint32_t src = MR32(cur + 8u);
            if (!src) {
                ps_note_bone_drop(cur, MR32(cur + 0xcu), MR32(cur + 0x10u));
            } else {
                uint32_t hsh = MR32(cur + 0x10u);
                if (MR32(0xac0c24u) != hsh) {
                    MR32(0xac0c24u) = hsh;
                    uint32_t fx_obj = MR32(arg1 + 0x18u);
                    uint32_t h = MR32(arg1 + (0x0au * 5u) * 8u + 0x48u);
                    uint32_t mcnt = MR32(cur + 0xcu);
                    if (__builtin_expect(!ps_fx_set_raw_matrices(fx_obj, h, src, mcnt), 0)) {
                        uint32_t vfn = MR32(MR32(fx_obj) + 0x138u);
                        uint32_t s = sp_scratch - 20u;
                        MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = src; MR32(s + 12u) = 0u; MR32(s + 16u) = mcnt << 6;
                        re_call_vtable(c, 0x6fb19au, vfn, s, fx_obj, h, vfn);
                    }
                }
            }
        } else if (fn == 0x004ca790u) {
            uint32_t src = MR32(cur + 8u);
            if (!src) {
                ps_note_bone_drop(cur, MR32(cur + 0xcu), 0xeeeeeeeeu);
            } else {
                MR32(0xac0c24u) = 0xeaeaeaeau;
                uint32_t fx_obj = MR32(arg1 + 0x18u);
                uint32_t h = MR32(arg1 + (0x0au * 5u) * 8u + 0x48u);
                uint32_t mcnt = MR32(cur + 0xcu);
                if (__builtin_expect(!ps_fx_set_raw_matrices(fx_obj, h, src, mcnt), 0)) {
                    uint32_t vfn = MR32(MR32(fx_obj) + 0x138u);
                    uint32_t s = sp_scratch - 20u;
                    MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = src; MR32(s + 12u) = 0u; MR32(s + 16u) = mcnt << 6;
                    re_call_vtable(c, 0x6fb19au, vfn, s, fx_obj, h, vfn);
                }
            }
        } else if (fn == 0x004ca740u) {
            uint32_t src = MR32(cur + 8u) + 0x10u;
            uint32_t fx_obj = MR32(arg1 + 0x18u);
            uint32_t h = MR32(arg1 + (0x93u * 5u) * 8u + 0x48u);
            if (__builtin_expect(!ps_fx_set_raw_vec4(fx_obj, h, src), 0)) {
                uint32_t vfn = MR32(MR32(fx_obj) + 0x138u);
                uint32_t s = sp_scratch - 20u;
                MR32(s) = fx_obj; MR32(s + 4u) = h; MR32(s + 8u) = src; MR32(s + 12u) = 0u; MR32(s + 16u) = 16u;
                re_call_vtable(c, 0x6fb134u, vfn, s, fx_obj, h, vfn);
            }
        } else {
            uint32_t sp2 = sp_scratch - 8u;
            MR32(sp2) = cur;
            MR32(sp2 + 4u) = arg1;
            sp2 -= 4u; MR32(sp2) = 0x459f74u;
            c->eax = cnt; c->ecx = cnt - 1u; c->edx = fn; c->ebx = arg1; c->esi = esi; c->edi = cur; c->esp = sp2;
            dispatch_indirect(c, fn);
        }
        cur += MR32(cur + 4u);
        MR32(esi + 0x50u) = cur;
        end = MR32(esi + 0x4cu);
    }
}

void ps_re_sub_00459f50(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi, od = c->edi;
    re_459f50_core(c, c->esi, MR32(sp + 4u), sp);
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = od;
    c->eip = MR32(sp);
    c->esp = sp + 8u; /* POP32(eip) + ret 4 */
}

/* ---------- fused SecuROM draw chain: 0x019f6540 -> 706860 -> 706ab0 -> 19f65d8 -> 459f50 -> 19f65fa -> 701690 -> 0x19f664a ---------- */
static inline void re_19f65fa_tail(CPU *restrict c, uint32_t edi, uint32_t sp_saved) {
    uint32_t ecx = MR32(edi + 8u);
    if (__builtin_expect(MR32(ecx + 0x1808u) != 0u, 0)) {
        uint32_t val = (~(MR32(edi + 4u) >> 23)) & 1u;
        uint32_t s = sp_saved - 8u;
        MR32(s) = 0x98u; MR32(s + 4u) = val;
        c->ecx = ecx; c->edx = val; c->esp = s - 4u; MR32(c->esp) = 0x19f6629u;
        dispatch_indirect(c, 0x6fb0b0u);
    }
    re_701690_direct(c, MR32(edi), MR32(edi + 0x44u), sp_saved - 8u);
}

void ps_re_sub_019f65fa(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t edi = c->edi;
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi;
    re_19f65fa_tail(c, edi, sp);
    c->ebx = ob; c->ebp = op; c->esi = os; c->edi = edi;
    c->esp = sp;
    sub_019f664a(c);
}

void ps_re_sub_019f6540(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t edi = c->edi;
    uint32_t eax_ptr = c->eax;
    uint32_t ob = c->ebx, op = c->ebp, os = c->esi;
    uint32_t view_ptr = MR32(sp + 4u); /* arg1: eView* (0x00fec280) */
    uint32_t out_b    = MR32(sp + 8u); /* arg2: uint32_t* out_pass_flags (nfs.exe: push ebx; mov ebx, [esp+0x0c]) */
    uint32_t sp_saved = sp - 8u;
    MR32(sp - 4u) = ob;
    MR32(sp - 8u) = os;
    uint32_t flags = MR32(edi + 4u);
    uint32_t pass_v_in = (uint32_t)MR8(edi + 0x4cu);
    uint32_t pass_v = pass_v_in;
    uint32_t ast_ret = 0u;
    uint32_t in_ecx = c->ecx;
    if (__builtin_expect((flags & 0x20000000u) != 0u, 0)) {
        uint32_t sp_t = sp_saved - 4u;
        MR32(sp_t) = eax_ptr;
        sp_t -= 4u; MR32(sp_t) = sp_saved - 4u;
        sp_t -= 4u; MR32(sp_t) = 0x19ec2bbu;
        sp_t -= 4u; MR32(sp_t) = 0x19f6569u;
        c->eax = 0x10fa200u; c->edx = 0u; c->ebx = out_b; c->esi = pass_v; c->esp = sp_t;
        dispatch_indirect(c, 0x10fa200u);
        ast_ret = c->eax;
        pass_v |= ast_ret;
        eax_ptr = MR32(sp_saved - 4u);
    }
    if (__builtin_expect((flags & 0x20000000u) != 0u && view_ptr == 0x00fec280u, 0)) {
        static int s_ok_log = 0;
        if (s_ok_log < 2) {
            s_ok_log++;
            char _fb[240];
            snprintf(_fb, sizeof _fb,
                     "RE_19F6540_OK: edi=%08x view=%08x out_b=%08x fl=%08x pin=%u ast=%08x pout=%08x fec=%08x fec4=%08x",
                     edi, view_ptr, out_b, flags, pass_v_in, ast_ret, pass_v,
                     MR32(0x00fec280u), MR32(0x00fec284u));
            plat_fatal_log(_fb);
        }
    }
    if (__builtin_expect(out_b == 0x00fec280u, 0)) {
        static int s_fec_first = 0, s_fec_flg = 0;
        if ((!s_fec_first++) || (((flags & 0x20000000u) != 0u || pass_v != 0u) && s_fec_flg < 8)) {
            if ((flags & 0x20000000u) != 0u || pass_v != 0u) s_fec_flg++;
            char _fb[280];
            snprintf(_fb, sizeof _fb,
                     "FEC_19F6540: edi=%08x fl=%08x pin=%u ast=%08x pout=%08x eaxp=%08x ecx=%08x sp=%08x stk=[%08x %08x %08x %08x] fec=%08x fec4=%08x aa=%08x",
                     edi, flags, pass_v_in, ast_ret, pass_v, eax_ptr, in_ecx, sp,
                     mem_is_committed(sp) ? MR32(sp) : 0u,
                     mem_is_committed(sp + 4u) ? MR32(sp + 4u) : 0u,
                     mem_is_committed(sp + 8u) ? MR32(sp + 8u) : 0u,
                     mem_is_committed(sp + 12u) ? MR32(sp + 12u) : 0u,
                     MR32(0x00fec280u), MR32(0x00fec284u), MR32(0x00aa9638u));
            plat_fatal_log(_fb);
        }
    }
    uint32_t old_fx = MR32(eax_ptr);
    uint32_t fx_wrap = MR32(edi + 8u);
    MR32(eax_ptr) = fx_wrap;
    uint32_t old_b = MR32(out_b);
    MR32(out_b) = pass_v;
    uint32_t sp_scratch = sp_saved - 16u;
    if (old_fx != fx_wrap || old_b != pass_v) {
        re_706860_core(c, fx_wrap, 0u, MR32(0x19f2c58u), pass_v, sp_scratch);
    }
    /* inline sub_00706ab0(ecx=fx_wrap, arg1=[edi], arg2=edi+0x10, arg3=[edi+4], arg4=[edi+0xc], arg5=[sp+4]) */
    uint32_t arg2 = edi + 0x10u;
    uint32_t arg3 = flags;
    uint32_t arg4 = MR32(edi + 0xcu);
    uint32_t arg5 = view_ptr;
    re_701700_call(c, fx_wrap, arg2, arg3, sp_scratch);
    re_706600_core(c, fx_wrap, arg2, arg3, sp_scratch);
    {
        uint32_t fn = MR32(MR32(fx_wrap) + 4u);
        uint32_t sp3 = sp_scratch - 16u;
        MR32(sp3) = arg4; MR32(sp3 + 4u) = arg5; MR32(sp3 + 8u) = 0u; MR32(sp3 + 12u) = arg2;
        re_call_vtable(c, 0x706ae3u, fn, sp3, fx_wrap, fn, arg4);
    }
    /* inline 0x019f65d8 -> 0x459f50 */
    re_459f50_core(c, edi + 0x50u, MR32(edi + 8u), sp_scratch);
    /* inline 0x019f65fa -> 0x6fb0b0 (if flag) + 0x701690 */
    re_19f65fa_tail(c, edi, sp_saved);
    /* hand off to 0x019f664a directly with exact register & stack layout */
    c->ebx = edi + 0x10u;
    c->ebp = op;
    c->esi = edi + 0x50u;
    c->edi = edi;
    c->esp = sp_saved;
    sub_019f664a(c);
}

/* Native ARM64 NEON replacement for lifted CRT memcpy (sub_00906870, 1.55% of .so).
 * Exact cdecl ABI verified in shard_0020.c: [esp+4]=dst, [esp+8]=src, [esp+12]=len;
 * returns eax=dst+len, edx=src+len, ecx=0; preserves ebx, esi, edi, ebp. */
void sub_00906870(CPU *restrict c) {
    uint32_t sp = c->esp;
    uint32_t dst = MR32(sp + 4u);
    uint32_t src = MR32(sp + 8u);
    uint32_t len = MR32(sp + 12u);
    if (len) {
        if ((uint32_t)(dst - src) < len)
            memmove(g_mem + dst, g_mem + src, len);
        else
            memcpy(g_mem + dst, g_mem + src, len);
    }
    c->eax = dst + len;
    c->edx = src + len;
    c->ecx = 0u;
    c->zf = 1u; c->pf = 1u; c->cf = 0u; c->af = 0u; c->sf = 0u; c->of = 0u;
    c->eip = MR32(sp);
    c->esp = sp + 4u;
}
