/* ID3DXEffect for compiled fx_2_0 effects (magic 0xFEFF0901) — v0.9.0 zero-copy compiled path.
 *
 * Key upgrades over v0.8.4:
 *  - Canonical FxParamVal / FxTexSlot shared across pooled effects with O(1) exact
 *    VS/PS upload-cache invalidation (kills global g_fx_shared_gen & fx->gen thrashing).
 *  - Separate vsStateEpoch / psStateEpoch and 16-bit extSampDirtyMask so PS texture /
 *    sampler changes never blow away VS constants (and vice versa).
 *  - Pre-compiled flat FxCompConst / FxCompSamp arrays per FxShader and FxCompRS per FxPass
 *    (eliminates fx->params[k->param] indirection, rs_of() switches, and redundant 0xac0dc8 writes).
 *  - 4-register (64-byte matrix) unrolled NEON diff+copy for cnt > 4 in fx_inline_const_write.
 *  - Direct host-pointer setters ps_fx_set_raw_*_ptr for native ps_render_engine.c.
 *  - Value-equality guards in SetBool/Int/Float/Vector/Matrix to suppress spurious bumps.
 *  - Expanded BADMAT trap on car bone palettes (NaN, >1e6, all-zero, |det3x3|<1e-6, bad c3.w).
 */
#include "rt.h"
#include "cpu.h"
#include "ps_vk_d3d9_router.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <pthread.h>
#include <time.h>
#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

extern uint32_t gh_alloc(uint32_t n, int zero, uint32_t align);
extern void gh_free(uint32_t p);
extern uint32_t com_get_device(void);
extern uint32_t com_new_shader(uint32_t bytecode, uint32_t size);
extern void plat_fatal_log(const char *msg);
extern int ps_sh_lin_enabled(void);
extern int ps_no_fx_cache(void);
extern int ps_fx_saverestore_enabled(void);
extern int ps_fix_allz_bone_enabled(void);
extern void ps_d3d9_get_rs_raw(uint32_t rs, uint32_t *out_val, uint8_t *out_ok);
extern void ps_d3d9_get_samp_raw(uint32_t st, uint32_t tp, uint32_t *out_val, uint8_t *out_ok);
extern void ps_d3d9_get_vsc_raw(uint32_t reg, float out_v[4], uint8_t *out_ok);
extern void ps_d3d9_get_psc_raw(uint32_t reg, float out_v[4], uint8_t *out_ok);
extern void ps_d3d9_restore_tex(uint32_t st, uint32_t tex, uint8_t was_valid);
extern void ps_d3d9_restore_vs(uint32_t vs, uint8_t was_valid);
extern void ps_d3d9_restore_ps(uint32_t ps, uint8_t was_valid);

static int fx_str_has_ci(const char *s, const char *sub) {
    if (!s || !sub || !*sub) return 0;
    for (; *s; s++) {
        const char *a = s, *b = sub;
        while (*a && *b) {
            unsigned char ca = (unsigned char)*a, cb = (unsigned char)*b;
            if (ca >= 'A' && ca <= 'Z') ca += 32;
            if (cb >= 'A' && cb <= 'Z') cb += 32;
            if (ca != cb) break;
            a++; b++;
        }
        if (!*b) return 1;
    }
    return 0;
}

#define FX_MAGIC      0xFEFF0901u
#define H_MAGIC       0x48584644u          /* 'DFXH' */
#ifndef D3DERR_INVALIDCALL
#define D3DERR_INVALIDCALL 0x8876086Cu
#endif
enum { HK_PARAM = 1, HK_TECH, HK_PASS, HK_ANN };
enum { ST_CONST = 0, ST_SHADER, ST_EXPR, ST_REF, ST_PARAM };
enum {
    CCM_GENERIC = 0,
    CCM_MAT4_COL,       /* float4x4 col-major, count == 4, non-array */
    CCM_MAT4_ARR_COL,   /* float4x4[] col-major, count == elements*4 */
    CCM_VEC4,           /* float4, count == 1, cols == 4 */
    CCM_SCALAR,         /* float1, count == 1 */
    CCM_UV_SCALE        /* cfScaleUVs stand-in */
};

typedef struct FxParamVal {
    uint32_t *val;
    uint32_t val_id;
    uint32_t ver;
    uint32_t last_vs_ep;
    uint32_t last_ps_ep;
} FxParamVal;

typedef struct FxTexSlot {
    uint32_t tex;
    void *tex_obj;
    uint8_t tex_pinned;
    uint8_t _pad[3];
    uint32_t last_vs_ep;
    uint32_t last_ps_ep;
} FxTexSlot;

typedef struct {
    char name[64];
    uint16_t regset, reg, count, cls, type, rows, cols, elements;
    int param;
    uint8_t is_uv_scale;
} FxConst;

typedef struct FxParam FxParam;

/* Pre-compiled flat numeric constant binding (no fx->params[] chase at draw time). */
typedef struct {
    FxParamVal *pv;
    const FxParam *param;
    uint64_t fast_tag;
    uint16_t reg;
    uint16_t count;
    uint8_t mode;       /* CCM_* */
    uint8_t cls;
    uint8_t is_uv_scale;
    uint8_t _pad;
} FxCompConst;

/* Pre-compiled flat sampler binding. */
typedef struct {
    FxTexSlot *tex_slot;
    const FxParam *samp_param;
    const FxParam *fx_params;
    uint16_t stage;
    uint8_t is_static;
    uint8_t gen_init;
    uint32_t samp_mask;
    uint32_t last_samp_gen;
    uint32_t samp_val[13];
} FxCompSamp;

/* Pre-compiled pass render-state/shader entry. */
typedef struct {
    uint32_t val;
    uint16_t rs;        /* D3DRS_* or 0xFFFF for VS/PS */
    uint8_t kind;       /* 0=RS_CONST, 1=RS_PARAM, 2=VS, 3=PS */
    uint8_t _pad;
    const FxParam *param; /* RS_PARAM only */
} FxCompRS;

typedef struct {
    FxParamVal *pv;
    uint32_t ver;
} FxPresDep;

typedef struct {
    int nin; FxConst *in;
    FxParamVal **in_pv;
    FxPresDep *in_deps;
    int nin_deps;
    int nlit; float *lit;
    int ncode; uint32_t *code;
    int nins;
    uint8_t cache_valid, _cpad;
    uint16_t cache_nr;
    uint32_t cache_ver;
    uint32_t *cache_in_ver;
    uint64_t pres_tag;
    uint16_t cache_reg[32], cache_cnt[32];
    float cache_out[256 * 4];
} FxPres;

typedef struct {
    uint32_t bytecode, size, obj;
    int is_ps, nconst, has_pres;
    FxConst *consts;
    FxCompConst *cc;
    FxCompSamp *cs;
    int ncc, ncs;
    uint16_t samp_used_mask;
    uint16_t _spad;
    FxPres *pres;
} FxShader;

typedef struct {
    uint32_t op, index, type, cls, val;
    int kind, ref;
    FxShader *sh;
} FxState;

struct FxParam {
    char *name, *sem;
    uint32_t name_va, sem_va, handle;
    uint32_t type, cls, rows, cols, elements, flags;
    uint32_t n;
    uint32_t *val;              /* mirrors pv->val */
    FxParamVal pv_storage;
    FxParamVal *pv;
    FxTexSlot ts_storage;
    FxTexSlot *ts;
    uint32_t nstates;
    FxState *states;
    uint32_t nann;
    struct FxParam *ann;
    uint32_t *elem_handles;
    uint8_t is_blur, is_shared, is_bone_name, _ppad;
};

typedef struct {
    char *name; uint32_t name_va, handle, nann, nstates;
    FxParam *ann; FxState *states;
    FxCompRS *crs;
    uint32_t ncrs;
    FxShader *vs, *ps;
} FxPass;

typedef struct {
    char *name; uint32_t name_va, handle, nann, npasses;
    FxParam *ann; FxPass *passes;
    uint32_t pass_hits, name_hash;
    uint8_t is_blur_tech;
} FxTech;

typedef struct {
    char name[48];
    uint32_t pool;
    uint8_t *d; uint32_t len, cur;
    uint32_t nparams, ntechs;
    FxParam *params; FxTech *techs;
    int cur_tech, cur_pass;
    uint32_t manager, scratch;
    unsigned nexpr, npres;
    int ok;
    uint8_t known_mgr, is_car_fx;
} Fx;

enum { FX_MAX = 64 };
static Fx g_fx[FX_MAX];
static int g_nfx;
static pthread_mutex_t g_fx_lock = PTHREAD_MUTEX_INITIALIZER;

/* Exact O(1) shader upload cache state. */
static uint32_t g_vs_ep_alloc = 1u, g_ps_ep_alloc = 1u;
static FxShader *g_last_up_vs = NULL, *g_last_up_ps = NULL;
static uint32_t g_last_up_vs_ep_id = 0u, g_last_up_ps_ep_id = 0u;
static uint32_t g_last_up_vs_dev_ep = 0u, g_last_up_ps_dev_ep = 0u;
static void *g_last_up_vs_dev = NULL, *g_last_up_ps_dev = NULL;

static inline int fx_is_colmajor_mat4(const FxParam *p) {
    return p->type == 3u && p->cls == 2u && p->rows == 4u && p->cols == 4u;
}

static void fx_reset_vs_epochs(void) {
    for (int f = 0; f < g_nfx; f++) {
        Fx *fx = &g_fx[f];
        for (uint32_t i = 0; i < fx->nparams; i++) {
            fx->params[i].pv_storage.last_vs_ep = 0u;
            fx->params[i].ts_storage.last_vs_ep = 0u;
        }
    }
    g_last_up_vs = NULL;
    g_last_up_vs_ep_id = 0u;
    g_vs_ep_alloc = 1u;
}
static void fx_reset_ps_epochs(void) {
    for (int f = 0; f < g_nfx; f++) {
        Fx *fx = &g_fx[f];
        for (uint32_t i = 0; i < fx->nparams; i++) {
            fx->params[i].pv_storage.last_ps_ep = 0u;
            fx->params[i].ts_storage.last_ps_ep = 0u;
        }
    }
    g_last_up_ps = NULL;
    g_last_up_ps_ep_id = 0u;
    g_ps_ep_alloc = 1u;
}

static inline void fx_bump_pv(FxParamVal *pv) {
    pv->ver++;
    if (__builtin_expect(g_last_up_vs && pv->last_vs_ep == g_last_up_vs_ep_id, 0))
        g_last_up_vs = NULL;
    if (__builtin_expect(g_last_up_ps && pv->last_ps_ep == g_last_up_ps_ep_id, 0))
        g_last_up_ps = NULL;
}
static inline void fx_bump_param(Fx *fx, FxParam *p) {
    (void)fx;
    if (p->pv) fx_bump_pv(p->pv);
}
static inline void fx_bump_ts(FxTexSlot *ts) {
    if (__builtin_expect(g_last_up_vs && ts->last_vs_ep == g_last_up_vs_ep_id, 0))
        g_last_up_vs = NULL;
    if (__builtin_expect(g_last_up_ps && ts->last_ps_ep == g_last_up_ps_ep_id, 0))
        g_last_up_ps = NULL;
}

/* ---- reading the binary ------------------------------------------------ */

static uint32_t dw(Fx *fx, uint32_t o) {
    if (o + 4 > fx->len || o + 4 < o) { fx->ok = 0; return 0; }
    uint32_t v; memcpy(&v, fx->d + o, 4); return v;
}
static uint32_t rd(Fx *fx) { uint32_t v = dw(fx, fx->cur); fx->cur += 4; return v; }

static int skip(Fx *fx, uint32_t n) {
    uint64_t end = (uint64_t)fx->cur + (((uint64_t)n + 3) & ~3ull);
    if (end > fx->len) { fx->ok = 0; return 0; }
    fx->cur = (uint32_t)end; return 1;
}

static char *fx_string(Fx *fx, uint32_t off) {
    if (!off) return strdup("");
    uint64_t o = 8ull + off;
    uint32_t n = o + 4 <= fx->len ? dw(fx, (uint32_t)o) : 0;
    if (o + 4 + n > fx->len || n > 4096) { fx->ok = 0; return strdup(""); }
    char *s = malloc(n + 1);
    if (!s) { fx->ok = 0; return strdup(""); }
    memcpy(s, fx->d + o + 4, n); s[n] = 0;
    return s;
}

static uint32_t gstr(const char *s) {
    if (!s || !*s) return 0;
    uint32_t n = (uint32_t)strlen(s) + 1, p = gh_alloc(n, 0, 1);
    if (p) memcpy(g_mem + p, s, n);
    return p;
}

static uint32_t new_handle(int kind, int fxi, uint32_t a, uint32_t b, uint32_t cidx) {
    uint32_t h = gh_alloc(24, 1, 4);
    if (!h) return 0;
    MR32(h) = H_MAGIC; MR32(h + 4) = (uint32_t)kind; MR32(h + 8) = (uint32_t)fxi;
    MR32(h + 12) = a; MR32(h + 16) = b; MR32(h + 20) = cidx;
    return h;
}

static void read_typedef(Fx *fx, uint32_t off, FxParam *p) {
    uint32_t o = 8 + off;
    p->type = dw(fx, o); p->cls = dw(fx, o + 4);
    p->name = fx_string(fx, dw(fx, o + 8)); p->sem = fx_string(fx, dw(fx, o + 12));
    p->is_blur = (p->name && !strcasecmp(p->name, "cvBlurParams")) ? 1u : 0u;
    p->is_bone_name = (p->name && (strstr(p->name, "Blend") || strstr(p->name, "blend") || strstr(p->name, "Bone"))) ? 1u : 0u;
    p->elements = dw(fx, o + 16);
    p->rows = p->cols = 0;
    if (p->cls <= 3) { p->cols = dw(fx, o + 20); p->rows = dw(fx, o + 24); }
}

static void read_state(Fx *fx, uint32_t o, FxState *s) {
    FxParam td; memset(&td, 0, sizeof td);
    s->op = dw(fx, o); s->index = dw(fx, o + 4);
    read_typedef(fx, dw(fx, o + 8), &td);
    s->type = td.type; s->cls = td.cls;
    s->val = dw(fx, 8 + dw(fx, o + 12));
    s->kind = ST_CONST; s->ref = -1; s->sh = NULL;
    free(td.name); free(td.sem);
}

static void read_value(Fx *fx, FxParam *p, uint32_t toff, uint32_t voff) {
    read_typedef(fx, toff, p);
    p->name_va = gstr(p->name); p->sem_va = gstr(p->sem);
    p->pv = &p->pv_storage;
    p->ts = &p->ts_storage;
    if (p->cls <= 3) {
        uint32_t per = p->rows * p->cols, ne = p->elements ? p->elements : 1;
        if (!per || per > 16 || ne > 4096) { fx->ok = 0; return; }
        p->n = per * ne;
        p->val = calloc(p->n, 4);
        if (!p->val) { fx->ok = 0; return; }
        static uint32_t s_next_val_id = 0;
        p->pv_storage.val = p->val;
        p->pv_storage.val_id = ++s_next_val_id;
        p->pv_storage.ver = 1u;
        for (uint32_t i = 0; i < p->n; i++) p->val[i] = dw(fx, 8 + voff + 4 * i);
        if (fx_is_colmajor_mat4(p)) {
            for (uint32_t e = 0; e < ne; e++) {
                uint32_t *m = p->val + e * 16u, t[16];
                for (uint32_t r = 0; r < 4u; r++)
                    for (uint32_t cc = 0; cc < 4u; cc++)
                        t[cc * 4u + r] = m[r * 4u + cc];
                memcpy(m, t, 64u);
            }
        }
    } else if (p->cls == 4 && p->type >= 10 && p->type <= 14) {
        uint32_t o = 8 + voff;
        p->nstates = dw(fx, o);
        if (p->nstates > 64) { fx->ok = 0; p->nstates = 0; return; }
        p->states = calloc(p->nstates ? p->nstates : 1, sizeof(FxState));
        for (uint32_t i = 0; i < p->nstates; i++) read_state(fx, o + 4 + 16 * i, &p->states[i]);
    }
}

static FxParam *read_annotations(Fx *fx, uint32_t n, int fxi) {
    if (n > 256) { fx->ok = 0; n = 0; }
    FxParam *a = calloc(n ? n : 1, sizeof(FxParam));
    for (uint32_t i = 0; i < n; i++) {
        uint32_t toff = rd(fx), voff = rd(fx);
        read_value(fx, &a[i], toff, voff);
        a[i].handle = new_handle(HK_ANN, fxi, 0, 0, 0);
    }
    return a;
}

static FxConst *parse_ctab(Fx *fx, const uint8_t *t, uint32_t tsz, int *nout) {
    uint32_t cnt, info;
    *nout = 0;
    if (tsz < 20) return NULL;
    memcpy(&cnt, t + 12, 4); memcpy(&info, t + 16, 4);
    if (cnt > 256 || info + 20 * (uint64_t)cnt > tsz) return NULL;
    FxConst *cs = calloc(cnt ? cnt : 1, sizeof(FxConst));
    if (!cs) return NULL;
    for (uint32_t k = 0; k < cnt; k++) {
        const uint8_t *ci = t + info + 20 * k;
        FxConst *c = &cs[*nout];
        uint32_t nameo, typeo;
        memcpy(&nameo, ci, 4); memcpy(&c->regset, ci + 4, 2); memcpy(&c->reg, ci + 6, 2);
        memcpy(&c->count, ci + 8, 2); memcpy(&typeo, ci + 12, 4);
        if (nameo >= tsz || (uint64_t)typeo + 12 > tsz) continue;
        snprintf(c->name, sizeof c->name, "%.*s", (int)(tsz - nameo), (const char *)t + nameo);
        memcpy(&c->cls, t + typeo, 2); memcpy(&c->type, t + typeo + 2, 2);
        memcpy(&c->rows, t + typeo + 4, 2); memcpy(&c->cols, t + typeo + 6, 2);
        memcpy(&c->elements, t + typeo + 8, 2);
        c->param = -1;
        c->is_uv_scale = !strcmp(c->name, "cfScaleUVs") ? 1u : 0u;
        for (uint32_t q = 0; q < fx->nparams; q++)
            if (!strcmp(fx->params[q].name, c->name)) { c->param = (int)q; break; }
        (*nout)++;
    }
    return cs;
}

static FxPres *parse_pres(Fx *fx, const uint8_t *p, uint32_t ndw) {
    FxPres *pr = calloc(1, sizeof *pr);
    for (uint32_t i = 1; i < ndw; ) {
        uint32_t tok; memcpy(&tok, p + 4 * i, 4);
        if (tok == 0x0000FFFFu || (tok & 0xFFFFu) != 0xFFFEu) break;
        uint32_t len = tok >> 16, id = 0;
        if (!len || i + 1 + len > ndw) break;
        memcpy(&id, p + 4 * (i + 1), 4);
        const uint8_t *body = p + 4 * (i + 2);
        uint32_t bdw = len - 1;
        if (id == 0x42415443u) {
            pr->in = parse_ctab(fx, body, bdw * 4, &pr->nin);
            if (pr->nin > 0) {
                pr->cache_in_ver = calloc((size_t)pr->nin, sizeof(uint32_t));
                pr->in_pv = calloc((size_t)pr->nin, sizeof(FxParamVal *));
            }
        } else if (id == 0x54494C43u && bdw >= 1) {
            uint32_t cnt; memcpy(&cnt, body, 4);
            if (cnt && 1 + 2 * (uint64_t)cnt <= bdw) {
                pr->lit = malloc(cnt * sizeof(float)); pr->nlit = pr->lit ? (int)cnt : 0;
                for (uint32_t k = 0; k < (uint32_t)pr->nlit; k++) { double d; memcpy(&d, body + 4 + 8 * k, 8); pr->lit[k] = (float)d; }
            }
        } else if (id == 0x434C5846u && bdw >= 1) {
            uint32_t cnt; memcpy(&cnt, body, 4);
            pr->nins = (int)cnt;
            pr->ncode = (int)(bdw - 1);
            pr->code = malloc((size_t)pr->ncode * 4 + 4);
            if (pr->code) memcpy(pr->code, body + 4, (size_t)pr->ncode * 4);
            else pr->ncode = pr->nins = 0;
        }
        i += 1 + len;
    }
    if (!pr->code) { free(pr->in_pv); free(pr->cache_in_ver); free(pr->in); free(pr->lit); free(pr); return NULL; }
    pr->pres_tag = ((uint64_t)(uintptr_t)pr & 0x7fffffffffffffffull) | (1ull << 63);
    return pr;
}

static void read_ctab(Fx *fx, FxShader *sh) {
    const uint8_t *b = g_mem + sh->bytecode;
    uint32_t n = sh->size / 4;
    for (uint32_t i = 1; i < n; ) {
        uint32_t tok; memcpy(&tok, b + 4 * i, 4);
        if ((tok & 0xFFFFu) != 0xFFFEu) break;
        uint32_t len = tok >> 16, id = 0;
        if (i + 1 + len > n) break;
        if (len) memcpy(&id, b + 4 * (i + 1), 4);
        if (id == 0x53455250u && len > 1) {
            sh->has_pres = 1; fx->npres++;
            sh->pres = parse_pres(fx, b + 4 * (i + 2), len - 1);
        }
        if (id == 0x42415443u && len >= 8) {
            const uint8_t *t = b + 4 * (i + 2);
            uint32_t tsz = (len - 1) * 4;
            sh->consts = parse_ctab(fx, t, tsz, &sh->nconst);
            if (!sh->consts) break;
        }
        i += 1 + len;
    }
}

static int expr_param(Fx *fx, uint32_t at, uint32_t n) {
    int param = -1, single_mov = 0, literals = 0;
    uint32_t nw = n / 4;
    for (uint32_t i = 1; i < nw; ) {
        uint32_t tok = dw(fx, at + 4 * i);
        if ((tok & 0xFFFFu) != 0xFFFEu) break;
        uint32_t len = tok >> 16, id = len ? dw(fx, at + 4 * (i + 1)) : 0;
        if (i + 1 + len > nw) return -1;
        uint32_t body = at + 4 * (i + 2);
        if (id == 0x42415443u && len >= 8) {
            uint32_t cnt = dw(fx, body + 12), info = dw(fx, body + 16);
            if (cnt != 1 || (uint64_t)info + 20 > (len - 1) * 4) return -1;
            uint32_t nameo = dw(fx, body + info);
            if (nameo >= (len - 1) * 4) return -1;
            const char *nm = (const char *)fx->d + body + nameo;
            for (uint32_t q = 0; q < fx->nparams; q++)
                if (!strncmp(fx->params[q].name, nm, (len - 1) * 4 - nameo)) { param = (int)q; break; }
        } else if (id == 0x434C5846u && len >= 7) {
            single_mov = dw(fx, body) == 1 && ((dw(fx, body + 4) >> 20) & 0x7ffu) == 0x100u &&
                         dw(fx, body + 8) == 1 && dw(fx, body + 12) == 0 && dw(fx, body + 16) == 2;
        } else if (id == 0x54494C43u && len >= 2) {
            literals = dw(fx, body) != 0;
        }
        i += 1 + len;
    }
    return single_mov && !literals ? param : -1;
}

static int fx_parse(Fx *fx, int fxi) {
    fx->ok = 1;
    if (fx->len < 16 || dw(fx, 0) != FX_MAGIC) return 0;
    fx->cur = 8 + dw(fx, 4);
    fx->nparams = rd(fx); fx->ntechs = rd(fx); rd(fx); rd(fx);
    if (!fx->ok || fx->nparams > 1024 || fx->ntechs > 256) return 0;
    fx->params = calloc(fx->nparams ? fx->nparams : 1, sizeof(FxParam));
    if (!fx->params) return 0;
    for (uint32_t i = 0; i < fx->nparams && fx->ok; i++) {
        FxParam *p = &fx->params[i];
        uint32_t toff = rd(fx), voff = rd(fx);
        p->flags = rd(fx); p->nann = rd(fx);
        read_value(fx, p, toff, voff);
        p->ann = read_annotations(fx, p->nann, fxi);
        p->handle = new_handle(HK_PARAM, fxi, i, 0xFFFFFFFFu, 0);
    }
    fx->techs = calloc(fx->ntechs ? fx->ntechs : 1, sizeof(FxTech));
    if (!fx->techs) return 0;
    for (uint32_t i = 0; i < fx->ntechs && fx->ok; i++) {
        FxTech *t = &fx->techs[i];
        uint32_t nameo = rd(fx); t->nann = rd(fx); t->npasses = rd(fx);
        if (t->npasses > 64) return 0;
        t->name = fx_string(fx, nameo); t->name_va = gstr(t->name);
        t->is_blur_tech = (t->name && (!strcasecmp(t->name, "motionblur") || !strcasecmp(t->name, "DownScale2x2ForMotionBlur"))) ? 1u : 0u;
        t->ann = read_annotations(fx, t->nann, fxi);
        t->handle = new_handle(HK_TECH, fxi, i, 0, 0);
        t->passes = calloc(t->npasses ? t->npasses : 1, sizeof(FxPass));
        if (!t->passes) return 0;
        for (uint32_t k = 0; k < t->npasses && fx->ok; k++) {
            FxPass *ps = &t->passes[k];
            uint32_t pn = rd(fx); ps->nann = rd(fx); ps->nstates = rd(fx);
            if (ps->nstates > 256) return 0;
            ps->name = fx_string(fx, pn); ps->name_va = gstr(ps->name);
            ps->ann = read_annotations(fx, ps->nann, fxi);
            ps->handle = new_handle(HK_PASS, fxi, i, k, 0);
            ps->states = calloc(ps->nstates ? ps->nstates : 1, sizeof(FxState));
            if (!ps->states || (uint64_t)fx->cur + 16ull * ps->nstates > fx->len) { fx->ok = 0; break; }
            for (uint32_t s = 0; s < ps->nstates; s++) read_state(fx, fx->cur + 16 * s, &ps->states[s]);
            fx->cur += 16 * ps->nstates;
        }
    }
    if (!fx->ok) return 0;
    uint32_t nsmall = rd(fx), nres = rd(fx);
    for (uint32_t i = 0; i < nsmall && fx->ok; i++) { rd(fx); uint32_t n = rd(fx); if (fx->ok) skip(fx, n); }
    for (uint32_t i = 0; i < nres && fx->ok; i++) {
        uint32_t ti = rd(fx), idx = rd(fx), el = rd(fx), si = rd(fx), usage = rd(fx), n = rd(fx);
        uint32_t at = fx->cur;
        (void)el;
        if (!fx->ok || !skip(fx, n)) return 0;
        FxState *st = NULL; FxPass *ps = NULL;
        if (ti == 0xFFFFFFFFu) {
            if (idx < fx->nparams && si < fx->params[idx].nstates) st = &fx->params[idx].states[si];
        } else if (ti < fx->ntechs && idx < fx->techs[ti].npasses && si < fx->techs[ti].passes[idx].nstates) {
            ps = &fx->techs[ti].passes[idx]; st = &ps->states[si];
        }
        if (!st) continue;
        uint32_t first = n >= 4 ? dw(fx, at) : 0;
        if (usage == 1) {
            st->kind = ST_REF;
            for (uint32_t q = 0; q < fx->nparams; q++)
                if (!strncmp(fx->params[q].name, (const char *)fx->d + at, n)) { st->ref = (int)q; break; }
        } else if (usage == 0 && ((first >> 16) == 0xFFFEu || (first >> 16) == 0xFFFFu) && ps) {
            FxShader *sh = calloc(1, sizeof *sh);
            if (!sh) return 0;
            sh->is_ps = (first >> 16) == 0xFFFFu;
            sh->size = n;
            sh->bytecode = gh_alloc(n, 0, 4);
            if (!sh->bytecode) return 0;
            memcpy(g_mem + sh->bytecode, fx->d + at, n);
#if defined(__ANDROID__)
            extern uint32_t dxvk_ps_create_shader(uint32_t bytecode, uint32_t size, int is_ps);
            sh->obj = dxvk_ps_create_shader(sh->bytecode, n, sh->is_ps);
            if (!sh->obj) sh->obj = com_new_shader(sh->bytecode, n);
#else
            sh->obj = com_new_shader(sh->bytecode, n);
#endif
            read_ctab(fx, sh);
            st->kind = ST_SHADER; st->sh = sh;
            if (sh->is_ps) ps->ps = sh; else ps->vs = sh;
        } else {
            st->ref = (usage == 0 && first == 0x46580200u) ? expr_param(fx, at, n) : -1;
            if (st->ref >= 0 && fx->params[st->ref].val) st->kind = ST_PARAM;
            else { st->kind = ST_EXPR; fx->nexpr++; }
        }
    }
    return fx->ok;
}

static const uint8_t *find_rcdata(uint32_t name_va, uint32_t *size, char *label, size_t nlabel) {
    const uint32_t base = 0x00400000u;
    if (!mem_is_committed(base + 0x3c)) return NULL;
    uint32_t nt = base + MR32(base + 0x3c);
    if (!mem_is_committed(nt + 0x90)) return NULL;
    uint32_t rva = MR32(nt + 0x78 + 8 * 2);
    if (!rva || !mem_is_committed(base + rva + 16)) return NULL;
    uint32_t root = base + rva, dir = root;
    char want[64] = "";
    uint32_t want_id = 0;
    if (name_va >= 0x10000u && guest_cstr(name_va, want, sizeof want)) {}
    else want_id = name_va;
    {
        const char *src = want[0] ? want : "(id)";
        size_t k = strnlen(src, nlabel - 1);
        memcpy(label, src, k); label[k] = 0;
    }
    for (int level = 0; level < 3; level++) {
        uint32_t n = MR16(dir + 12) + MR16(dir + 14), next = 0;
        for (uint32_t i = 0; i < n && !next; i++) {
            uint32_t e = dir + 16 + 8 * i;
            if (!mem_is_committed(e + 8)) return NULL;
            uint32_t id = MR32(e), off = MR32(e + 4);
            int hit;
            if (level == 0) hit = id == 10u;
            else if (level == 2) hit = 1;
            else if (want[0]) {
                hit = 0;
                if (id & 0x80000000u) {
                    uint32_t s = root + (id & 0x7FFFFFFFu), len = MR16(s);
                    hit = len == strlen(want);
                    for (uint32_t k = 0; hit && k < len; k++) {
                        int a = MR16(s + 2 + 2 * k), b2 = (unsigned char)want[k];
                        if (a >= 'a' && a <= 'z') a -= 32;
                        if (b2 >= 'a' && b2 <= 'z') b2 -= 32;
                        hit = a == b2;
                    }
                }
            } else hit = id == want_id;
            if (hit) next = off;
        }
        if (!next) return NULL;
        if (level < 2) { if (!(next & 0x80000000u)) return NULL; dir = root + (next & 0x7FFFFFFFu); }
        else {
            uint32_t de = root + next;
            if (!mem_is_committed(de + 8)) return NULL;
            uint32_t drva = MR32(de), dsz = MR32(de + 4);
            if (!dsz || !mem_is_committed(base + drva) || !mem_is_committed(base + drva + dsz - 1)) return NULL;
            *size = dsz;
            return g_mem + base + drva;
        }
    }
    return NULL;
}

/* Complete fx_2_0 render-state table extracted from d3dx9_36.dll (ops 0..102).
 * Fixes MS d3dx9_36 typos: op 89 -> D3DRS_CCW_STENCILFAIL (186), op 102 -> D3DRS_BLENDOPALPHA (209). */
static int rs_of(uint32_t op) {
    static const int16_t k_rs_map[103] = {
        /*   0..7  */   7,   8,   9,  14,  15,  16,  19,  20,
        /*   8..15 */  22,  23,  24,  25,  26,  27,  28,  29,
        /*  16..23 */  34,  35,  36,  37,  38,  48,  52,  53,
        /*  24..31 */  54,  55,  56,  57,  58,  59,  60, 128,
        /*  32..39 */ 129, 130, 131, 132, 133, 134, 135, 198,
        /*  40..47 */ 199, 200, 201, 202, 203, 204, 205, 136,
        /*  48..55 */ 137, 139, 140, 141, 142, 143, 145, 146,
        /*  56..63 */ 147, 148, 151, 152, 154, 155, 166, 156,
        /*  64..71 */ 157, 158, 159, 160, 161, 162, 163, 165,
        /*  72..79 */ 167, 168, 170, 171, 172, 173, 174, 175,
        /*  80..87 */ 176, 178, 179, 180, 181, 182, 183, 184,
        /*  88..95 */ 185, 186, 187, 188, 189, 190, 191, 192,
        /*  96..102*/ 193, 194, 195, 206, 207, 208, 209
    };
    return op < 103u ? (int)k_rs_map[op] : -1;
}

static void fx_compile_shader(Fx *fx, FxShader *sh) {
    if (!sh) return;
    if (sh->pres && sh->pres->in && sh->pres->in_pv) {
        int nd = 0;
        for (int i = 0; i < sh->pres->nin; i++) {
            FxConst *k = &sh->pres->in[i];
            if (k->param >= 0 && (uint32_t)k->param < fx->nparams) {
                sh->pres->in_pv[i] = fx->params[k->param].pv;
                if (k->regset == 2 && k->count && k->reg + k->count <= 256 && fx->params[k->param].pv && fx->params[k->param].pv->val)
                    nd++;
            }
        }
        sh->pres->nin_deps = 0;
        if (nd > 0) {
            sh->pres->in_deps = calloc((size_t)nd, sizeof(FxPresDep));
            if (sh->pres->in_deps) {
                for (int i = 0; i < sh->pres->nin; i++) {
                    FxConst *k = &sh->pres->in[i];
                    if (k->param >= 0 && (uint32_t)k->param < fx->nparams && k->regset == 2 && k->count && k->reg + k->count <= 256) {
                        FxParamVal *pv = fx->params[k->param].pv;
                        if (pv && pv->val) sh->pres->in_deps[sh->pres->nin_deps++].pv = pv;
                    }
                }
            }
        }
    }
    if (!sh->consts || sh->nconst <= 0) return;
    int ncc = 0, ncs = 0;
    for (int i = 0; i < sh->nconst; i++) {
        FxConst *k = &sh->consts[i];
        if (k->param < 0) continue;
        FxParam *p = &fx->params[k->param];
        if (k->regset == 2 && p->val && k->count && k->count <= 256u && k->reg + k->count <= 256u) ncc++;
        else if (k->regset == 3 && p->states) ncs++;
    }
    sh->cc = ncc ? calloc((size_t)ncc, sizeof(FxCompConst)) : NULL;
    sh->cs = ncs ? calloc((size_t)ncs, sizeof(FxCompSamp)) : NULL;
    sh->ncc = 0; sh->ncs = 0; sh->samp_used_mask = 0u;
    for (int i = 0; i < sh->nconst; i++) {
        FxConst *k = &sh->consts[i];
        if (k->param < 0) continue;
        FxParam *p = &fx->params[k->param];
        if (k->regset == 2 && p->val && k->count && k->count <= 256u && k->reg + k->count <= 256u && sh->cc) {
            FxCompConst *cc = &sh->cc[sh->ncc++];
            cc->pv = p->pv;
            cc->param = p;
            cc->reg = k->reg;
            cc->count = k->count;
            cc->cls = (uint8_t)k->cls;
            cc->is_uv_scale = k->is_uv_scale;
            cc->fast_tag = p->pv->val_id ? (
                ((uint64_t)p->pv->val_id << 32) |
                ((uint64_t)(k->cls & 3u) << 24) |
                ((uint64_t)(k->is_uv_scale & 1u) << 23) |
                ((uint64_t)((k->count - 1u) & 0xFFu) << 15) |
                (uint64_t)(k->reg & 0xFFu)) : 0ull;
            if (k->is_uv_scale) cc->mode = CCM_UV_SCALE;
            else if (fx_is_colmajor_mat4(p) && k->cls == 3u && !p->elements && k->count == 4u) cc->mode = CCM_MAT4_COL;
            else if (fx_is_colmajor_mat4(p) && k->cls == 3u && p->elements && k->count == p->elements * 4u) cc->mode = CCM_MAT4_ARR_COL;
            else if (p->type == 3u && !p->elements && k->count == 1u && p->cls == 1u && p->rows == 1u && p->cols == 4u) cc->mode = CCM_VEC4;
            else if (p->type == 3u && !p->elements && k->count == 1u && p->cls == 0u && p->rows == 1u && p->cols == 1u) cc->mode = CCM_SCALAR;
            else cc->mode = CCM_GENERIC;
        } else if (k->regset == 3 && p->states && sh->cs) {
            FxCompSamp *cs = &sh->cs[sh->ncs++];
            cs->samp_param = p;
            cs->fx_params = fx->params;
            cs->stage = sh->is_ps ? k->reg : (uint16_t)(257u + k->reg);
            if (cs->stage < 16u) sh->samp_used_mask |= (uint16_t)(1u << cs->stage);
            int is_static = 1;
            uint32_t smask = 0u;
            cs->tex_slot = NULL;
            const char *tex_name = NULL;
            for (uint32_t s = 0; s < p->nstates; s++) {
                FxState *st = &p->states[s];
                if (st->op == 164) {
                    if (st->kind == ST_REF && st->ref >= 0 && (uint32_t)st->ref < fx->nparams) {
                        cs->tex_slot = fx->params[st->ref].ts;
                        tex_name = fx->params[st->ref].name;
                    }
                } else if (st->op >= 165 && st->op <= 177) {
                    uint32_t tp = st->op - 164u;
                    if (st->kind == ST_CONST && tp < 13u) {
                        smask |= (1u << tp);
                        cs->samp_val[tp] = st->val;
                    } else {
                        is_static = 0;
                    }
                }
            }
            if (cs->stage < 16u && (fx_str_has_ci(p->name, "SHADOW") || fx_str_has_ci(tex_name, "SHADOW"))) {
                static int s_sh_log = 0;
                uint32_t omag = (smask & (1u << 5)) ? cs->samp_val[5] : 0u;
                uint32_t omin = (smask & (1u << 6)) ? cs->samp_val[6] : 0u;
                int upgraded = 0;
                if (is_static && ps_sh_lin_enabled()) {
                    if (!(smask & (1u << 5)) || cs->samp_val[5] == 1u) { smask |= (1u << 5); cs->samp_val[5] = 2u; upgraded = 1; }
                    if (!(smask & (1u << 6)) || cs->samp_val[6] == 1u) { smask |= (1u << 6); cs->samp_val[6] = 2u; upgraded = 1; }
                }
                if (s_sh_log < 16) {
                    s_sh_log++;
                    char sbuf[256];
                    snprintf(sbuf, sizeof sbuf,
                             "SHADOW_SAMP fx=%s s=%s tex=%s st=%u static=%d mask=%04x mag=%u->%u min=%u->%u mip=%u u=%u v=%u bdr=%08x upg=%d",
                             fx->name, p->name ? p->name : "?", tex_name ? tex_name : "?",
                             cs->stage, is_static, smask,
                             omag, (smask & (1u << 5)) ? cs->samp_val[5] : 0u,
                             omin, (smask & (1u << 6)) ? cs->samp_val[6] : 0u,
                             (smask & (1u << 7)) ? cs->samp_val[7] : 0u,
                             (smask & (1u << 1)) ? cs->samp_val[1] : 0u,
                             (smask & (1u << 2)) ? cs->samp_val[2] : 0u,
                             (smask & (1u << 4)) ? cs->samp_val[4] : 0u,
                             upgraded);
                    plat_fatal_log(sbuf);
                }
            }
            cs->is_static = (uint8_t)is_static;
            cs->samp_mask = smask;
            cs->gen_init = 0u;
        }
    }
}

static void fx_compile_pass(Fx *fx, FxPass *ps) {
    if (!ps || !ps->states || !ps->nstates) return;
    uint32_t n = 0;
    for (uint32_t i = 0; i < ps->nstates; i++) {
        FxState *st = &ps->states[i];
        if (st->kind == ST_SHADER) n++;
        else if (st->kind == ST_CONST && (st->op == 146 || st->op == 147)) n++;
        else if (rs_of(st->op) >= 0 && (st->kind == ST_CONST || st->kind == ST_PARAM)) n++;
    }
    if (!n) return;
    ps->crs = calloc(n, sizeof(FxCompRS));
    if (!ps->crs) return;
    for (uint32_t i = 0; i < ps->nstates; i++) {
        FxState *st = &ps->states[i];
        if (st->kind == ST_SHADER) {
            FxCompRS *r = &ps->crs[ps->ncrs++];
            r->rs = 0xFFFFu;
            r->kind = st->sh->is_ps ? 3 : 2;
            r->val = st->sh->obj;
        } else if (st->kind == ST_CONST && (st->op == 146 || st->op == 147)) {
            FxCompRS *r = &ps->crs[ps->ncrs++];
            r->rs = 0xFFFFu;
            r->kind = st->op == 147 ? 3 : 2;
            r->val = 0u;
        } else {
            int rs = rs_of(st->op);
            if (rs >= 0 && (st->kind == ST_CONST || st->kind == ST_PARAM)) {
                FxCompRS *r = &ps->crs[ps->ncrs++];
                r->rs = (uint16_t)rs;
                if (st->kind == ST_CONST) { r->kind = 0; r->val = st->val; }
                else { r->kind = 1; r->param = &fx->params[st->ref]; }
            }
        }
    }
}

int fx_create(uint32_t obj, uint32_t name_va, uint32_t pool) {
    if (ps_vk_router_is_active()) return ps_vk_router_fx_create(obj, name_va, pool);
    if (!obj || !mem_is_committed(obj + 7)) return 0;
    char label[sizeof g_fx[0].name]; uint32_t size = 0;
    const uint8_t *res = find_rcdata(name_va, &size, label, sizeof label);
    if (!res) { fprintf(stderr, "d3dx: effect %s: resource not found\n", label); return 0; }
    pthread_mutex_lock(&g_fx_lock);
    int fxi = g_nfx < FX_MAX ? g_nfx++ : -1;
    pthread_mutex_unlock(&g_fx_lock);
    if (fxi < 0) { fprintf(stderr, "d3dx: effect %s: too many effects\n", label); return 0; }
    Fx *fx = &g_fx[fxi];
    snprintf(fx->name, sizeof fx->name, "%s", label);
    fx->d = malloc(size ? size : 1);
    if (!fx->d) { fprintf(stderr, "d3dx: effect %s: out of memory\n", label); return 0; }
    memcpy(fx->d, res, size); fx->len = size;
    fx->cur_tech = 0; fx->cur_pass = -1;
    fx->scratch = gh_alloc(256 * 16, 1, 16);
    if (!fx->scratch || !fx_parse(fx, fxi)) {
        fprintf(stderr, "d3dx: effect %s: %s (%u bytes)\n", label,
                fx->scratch ? "not a readable fx_2_0 effect" : "no guest memory for its constants", size);
        if (fx->scratch) gh_free(fx->scratch);
        free(fx->d); free(fx->params); free(fx->techs);
        memset(fx, 0, sizeof *fx);
        return 0;
    }
    MR32(obj + 4) = (uint32_t)fxi + 1u;
    fx->pool = pool;
    fx->is_car_fx = !strcmp(label, "IDI_CAR_FX") ? 1u :
                    !strcmp(label, "IDI_CARVINYL_FX") ? 2u :
                    !strcmp(label, "IDI_CARNORMALMAP_FX") ? 3u : 0u;
    unsigned nshared = 0;
    pthread_mutex_lock(&g_fx_lock);
    for (uint32_t i = 0; i < fx->nparams; i++) {
        FxParam *q = &fx->params[i];
        q->pv = &q->pv_storage;
        q->ts = &q->ts_storage;
    }
    for (uint32_t i = 0; pool && i < fx->nparams; i++) {
        FxParam *q = &fx->params[i];
        if (!(q->flags & 1u) || !q->name) continue;
        if (q->val) {
            for (int o = 0; o < fxi; o++) {
                Fx *of = &g_fx[o];
                if (of->pool != pool) continue;
                FxParam *m = NULL;
                for (uint32_t j = 0; j < of->nparams; j++)
                    if ((of->params[j].flags & 1u) && of->params[j].val && of->params[j].name &&
                        of->params[j].n == q->n && of->params[j].cls == q->cls &&
                        of->params[j].type == q->type && of->params[j].rows == q->rows &&
                        of->params[j].cols == q->cols && !strcmp(of->params[j].name, q->name)) { m = &of->params[j]; break; }
                if (m) {
                    free(q->val);
                    q->pv = m->pv;
                    q->val = m->pv->val;
                    q->is_shared = 1u;
                    m->is_shared = 1u;
                    nshared++;
                    break;
                }
            }
        } else if (q->cls == 4) {
            for (int o = 0; o < fxi; o++) {
                Fx *of = &g_fx[o];
                if (of->pool != pool) continue;
                FxParam *m = NULL;
                for (uint32_t j = 0; j < of->nparams; j++)
                    if ((of->params[j].flags & 1u) && of->params[j].cls == 4 && of->params[j].name &&
                        !strcmp(of->params[j].name, q->name)) { m = &of->params[j]; break; }
                if (m) {
                    q->ts = m->ts;
                    q->is_shared = 1u;
                    m->is_shared = 1u;
                    nshared++;
                    break;
                }
            }
        }
    }
    pthread_mutex_unlock(&g_fx_lock);
    fx->known_mgr = 1u;
    if (nshared) fprintf(stderr, "d3dx: effect %s: %u parameters shared through pool %08x\n", label, nshared, pool);
    for (uint32_t ti = 0; ti < fx->ntechs; ti++) {
        uint32_t h = 2166136261u;
        const char *tn = fx->techs[ti].name ? fx->techs[ti].name : "";
        for (const unsigned char *s = (const unsigned char *)tn; *s; s++) h = (h ^ *s) * 16777619u;
        fx->techs[ti].name_hash = h;
        for (uint32_t pi = 0; pi < fx->techs[ti].npasses; pi++) {
            FxPass *ps = &fx->techs[ti].passes[pi];
            fx_compile_shader(fx, ps->vs);
            fx_compile_shader(fx, ps->ps);
            fx_compile_pass(fx, ps);
        }
    }
    fprintf(stderr, "d3dx: effect %s: %u parameters, %u techniques; %u expression states not evaluated, %u preshaders\n",
            label, fx->nparams, fx->ntechs, fx->nexpr, fx->npres);
    return 1;
}

/* ---- handles ------------------------------------------------------------ */

typedef struct { int kind; FxParam *p; int elem; FxTech *t; FxPass *ps; } Ref;

static FxParam *param_by_name(Fx *fx, const char *s, int *elem) {
    size_t n = strcspn(s, "[");
    for (uint32_t i = 0; i < fx->nparams; i++)
        if (strlen(fx->params[i].name) == n && !strncmp(fx->params[i].name, s, n)) {
            if (elem) *elem = s[n] == '[' ? atoi(s + n + 1) : -1;
            return &fx->params[i];
        }
    return NULL;
}

static __attribute__((noinline, cold)) int resolve_slow(Fx *fx, uint32_t h, Ref *r) {
    memset(r, 0, sizeof *r); r->elem = -1;
    if (!h || !mem_is_committed(h)) return 0;
    char sb[256]; const char *s = guest_cstr(h, sb, sizeof sb);
    if (!s) return 0;
    if ((r->p = param_by_name(fx, s, &r->elem))) { r->kind = HK_PARAM; return 1; }
    for (uint32_t i = 0; i < fx->ntechs; i++)
        if (!strcmp(fx->techs[i].name, s)) { r->kind = HK_TECH; r->t = &fx->techs[i]; return 1; }
    return 0;
}

static inline int resolve(Fx *fx, uint32_t h, Ref *r) {
    if (__builtin_expect(h && (((h & 0x3fffu) <= (0x4000u - 24u) && mem_is_committed(h)) || (mem_is_committed(h) && mem_is_committed(h + 20))), 1)) {
        const uint32_t *hp = (const uint32_t *)(g_mem + h);
        if (__builtin_expect(hp[0] == H_MAGIC, 1)) {
            if (hp[2] != (uint32_t)(fx - g_fx)) return 0;
            uint32_t kind = hp[1], a = hp[3], b = hp[4];
            r->kind = (int)kind;
            if (__builtin_expect(kind == HK_PARAM && a < fx->nparams, 1)) {
                r->p = &fx->params[a]; r->t = NULL; r->ps = NULL;
                r->elem = (b == 0xFFFFFFFFu) ? -1 : (int)b;
                return 1;
            }
            if (kind == HK_TECH && a < fx->ntechs) {
                r->p = NULL; r->t = &fx->techs[a]; r->ps = NULL; r->elem = -1;
                return 1;
            }
            if (kind == HK_PASS && a < fx->ntechs && b < fx->techs[a].npasses) {
                r->p = NULL; r->t = &fx->techs[a]; r->ps = &r->t->passes[b]; r->elem = -1;
                return 1;
            }
            if (kind == HK_ANN) {
                r->p = NULL; r->t = NULL; r->ps = NULL; r->elem = -1;
                #define SCAN(arr, cnt) for (uint32_t q = 0; q < (cnt); q++) if ((arr)[q].handle == h) { r->p = &(arr)[q]; return 1; }
                for (uint32_t i = 0; i < fx->nparams; i++) SCAN(fx->params[i].ann, fx->params[i].nann)
                for (uint32_t i = 0; i < fx->ntechs; i++) {
                    SCAN(fx->techs[i].ann, fx->techs[i].nann)
                    for (uint32_t k = 0; k < fx->techs[i].npasses; k++) SCAN(fx->techs[i].passes[k].ann, fx->techs[i].passes[k].nann)
                }
                #undef SCAN
            }
            return 0;
        }
    }
    return resolve_slow(fx, h, r);
}

static FxParam *num_param(Fx *fx, uint32_t h, uint32_t **dst, uint32_t *n) {
    Ref r;
    if (!resolve(fx, h, &r) || !r.p || !r.p->pv || !r.p->pv->val) return NULL;
    uint32_t per = r.p->rows * r.p->cols;
    if (r.elem >= 0) {
        if ((uint32_t)r.elem >= (r.p->elements ? r.p->elements : 1)) return NULL;
        *dst = r.p->pv->val + (uint32_t)r.elem * per; *n = per;
    } else { *dst = r.p->pv->val; *n = r.p->n; }
    return r.p;
}

/* ---- calling the device or the game's state manager ---------------------- */

static uint32_t gcall(CPU *c, uint32_t obj, unsigned idx, int n, const uint32_t *a) {
    for (int i = n - 1; i >= 0; i--) PUSH32(a[i]);
    PUSH32(obj);
    guest_call(c, MR32(MR32(obj) + 4u * idx));
    return c->eax;
}

enum { SM_RS, SM_TEX, SM_SAMP, SM_VS, SM_VSF, SM_PS, SM_PSF, SM_N };
#include "../../../android_cpp/fx_fast_view.h"
extern int ps_fx_try_fast_sm(uint32_t method, uint32_t a0, uint32_t a1, uint32_t a2, const float *const_src);
extern int ps_d3d9_tex_addref_obj(uint32_t addr, void **out_obj);
extern void ps_d3d9_tex_release_obj(uint32_t addr, void *obj_p);
extern int ps_d3d9_set_tex_obj(uint32_t st, uint32_t tex, void *obj_p);

static inline void fx_set_param_tex(Fx *fx, FxParam *p, uint32_t new_tex) {
    (void)fx;
    FxTexSlot *ts = p->ts ? p->ts : &p->ts_storage;
    if (ts->tex == new_tex) return;
    if (ts->tex_pinned) { ps_d3d9_tex_release_obj(ts->tex, ts->tex_obj); ts->tex_pinned = 0; }
    ts->tex = new_tex;
    ts->tex_obj = NULL;
    if (new_tex && ps_d3d9_tex_addref_obj(new_tex, &ts->tex_obj)) ts->tex_pinned = 1;
    fx_bump_ts(ts);
}

static const FxFastStateView *g_fxv = NULL;
static inline const FxFastStateView *fx_view(void) {
    if (__builtin_expect(!g_fxv, 0)) g_fxv = ps_fx_get_fast_state_view();
    return g_fxv;
}

/* ---- Dirty-bitmask Begin/End save/restore stack -------------------------- */
enum { FX_SR_MAX = 16 };
typedef struct {
    Fx *fx;
    uint64_t rs_mask[4];
    uint32_t rs_val[256];
    uint8_t  rs_valid[256];
    uint64_t vs_c_mask[4];
    uint8_t  vs_c_valid[256];
    FxConstStamp vs_c_stamp[256];
    float    vs_c_val[256 * 4];
    uint64_t ps_c_mask[4];
    uint8_t  ps_c_valid[256];
    FxConstStamp ps_c_stamp[256];
    float    ps_c_val[256 * 4];
    uint16_t tex_mask;
    uint32_t tex_val[16];
    uint8_t  tex_valid[16];
    uint16_t samp_stage_mask;
    uint32_t samp_mask[16];
    uint32_t samp_val[16][32];
    uint8_t  samp_valid[16][32];
    uint8_t  vs_saved, vs_valid;
    uint32_t vs_val;
    uint8_t  ps_saved, ps_valid;
    uint32_t ps_val;
} FxSaveFrame;

static FxSaveFrame g_fx_sr_stack[FX_SR_MAX];
static int g_fx_sr_top = 0;
static int g_fx_sr_restoring = 0;

int ps_fx_sr_active(void) {
    return (g_fx_sr_top > 0 && !g_fx_sr_restoring) ? 1 : 0;
}

void ps_fx_sr_note_rs(uint32_t rs, uint32_t prev_val, uint8_t was_valid) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring || rs >= 256u, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    uint64_t bit = 1ull << (rs & 63u);
    if (f->rs_mask[rs >> 6] & bit) return;
    f->rs_mask[rs >> 6] |= bit;
    if (was_valid) { f->rs_val[rs] = prev_val; f->rs_valid[rs] = 1u; }
    else ps_d3d9_get_rs_raw(rs, &f->rs_val[rs], &f->rs_valid[rs]);
}

void ps_fx_sr_note_samp(uint32_t st, uint32_t tp, uint32_t prev_val, uint8_t was_valid) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring || st >= 16u || tp >= 32u, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    uint32_t bit = 1u << tp;
    if (!(f->samp_stage_mask & (uint16_t)(1u << st))) {
        f->samp_stage_mask |= (uint16_t)(1u << st);
        f->samp_mask[st] = 0u;
    }
    if (f->samp_mask[st] & bit) return;
    f->samp_mask[st] |= bit;
    if (was_valid) { f->samp_val[st][tp] = prev_val; f->samp_valid[st][tp] = 1u; }
    else ps_d3d9_get_samp_raw(st, tp, &f->samp_val[st][tp], &f->samp_valid[st][tp]);
}

void ps_fx_sr_note_tex(uint32_t st, uint32_t prev_tex, uint8_t was_valid) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring || st >= 16u, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    uint16_t bit = (uint16_t)(1u << st);
    if (f->tex_mask & bit) return;
    f->tex_mask |= bit;
    f->tex_val[st] = prev_tex;
    f->tex_valid[st] = was_valid;
}

void ps_fx_sr_note_vs(uint32_t prev_vs, uint8_t was_valid) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    if (f->vs_saved) return;
    f->vs_saved = 1u;
    f->vs_val = prev_vs;
    f->vs_valid = was_valid;
}

void ps_fx_sr_note_ps(uint32_t prev_ps, uint8_t was_valid) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    if (f->ps_saved) return;
    f->ps_saved = 1u;
    f->ps_val = prev_ps;
    f->ps_valid = was_valid;
}

void ps_fx_sr_note_vsc_one(uint32_t reg, const float *prev_val, uint8_t was_valid, uint64_t prev_tag, uint32_t prev_ver) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring || reg >= 256u, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    uint64_t bit = 1ull << (reg & 63u);
    if (f->vs_c_mask[reg >> 6] & bit) return;
    f->vs_c_mask[reg >> 6] |= bit;
    f->vs_c_stamp[reg].tag = prev_tag;
    f->vs_c_stamp[reg].ver = prev_ver;
    if (was_valid) { memcpy(f->vs_c_val + reg * 4u, prev_val, 16u); f->vs_c_valid[reg] = 1u; }
    else ps_d3d9_get_vsc_raw(reg, f->vs_c_val + reg * 4u, &f->vs_c_valid[reg]);
}

void ps_fx_sr_note_psc_one(uint32_t reg, const float *prev_val, uint8_t was_valid, uint64_t prev_tag, uint32_t prev_ver) {
    if (__builtin_expect(g_fx_sr_top <= 0 || g_fx_sr_restoring || reg >= 256u, 1)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top - 1];
    uint64_t bit = 1ull << (reg & 63u);
    if (f->ps_c_mask[reg >> 6] & bit) return;
    f->ps_c_mask[reg >> 6] |= bit;
    f->ps_c_stamp[reg].tag = prev_tag;
    f->ps_c_stamp[reg].ver = prev_ver;
    if (was_valid) { memcpy(f->ps_c_val + reg * 4u, prev_val, 16u); f->ps_c_valid[reg] = 1u; }
    else ps_d3d9_get_psc_raw(reg, f->ps_c_val + reg * 4u, &f->ps_c_valid[reg]);
}

static inline void fx_sr_begin(Fx *fx) {
    if (__builtin_expect(!ps_fx_saverestore_enabled() || g_fx_sr_top >= FX_SR_MAX, 0)) return;
    FxSaveFrame *f = &g_fx_sr_stack[g_fx_sr_top++];
    f->fx = fx;
    f->rs_mask[0] = f->rs_mask[1] = f->rs_mask[2] = f->rs_mask[3] = 0ull;
    f->vs_c_mask[0] = f->vs_c_mask[1] = f->vs_c_mask[2] = f->vs_c_mask[3] = 0ull;
    f->ps_c_mask[0] = f->ps_c_mask[1] = f->ps_c_mask[2] = f->ps_c_mask[3] = 0ull;
    f->tex_mask = 0u;
    f->samp_stage_mask = 0u;
    f->vs_saved = 0u;
    f->ps_saved = 0u;
}

static void fx_sr_restore_frame(const FxSaveFrame *f) {
    const FxFastStateView *fv = fx_view();
    if (!fv || !*fv->hotDeviceNative) return;
    int is_a63 = (f->fx && f->fx->manager == 0x00a63d30u);
    g_fx_sr_restoring = 1;
    for (int w = 0; w < 4; w++) {
        uint64_t m = f->rs_mask[w];
        while (m) {
            int b = __builtin_ctzll(m);
            m &= m - 1ull;
            uint32_t rs = (uint32_t)(w * 64 + b);
            if (f->rs_valid[rs]) {
                uint32_t val = f->rs_val[rs];
                if (is_a63) MR32(rs * 4u + 0xabfee8u) = val;
                if (!fv->rsValid[rs] || fv->renderState[rs] != val || ps_no_fx_cache()) {
                    fv->renderState[rs] = val;
                    fv->rsValid[rs] = 1u;
                    fv->rsDirtyMask[w] |= (1ull << b);
                }
            } else {
                fv->rsValid[rs] = 0u;
                fv->rsDirtyMask[w] &= ~(1ull << b);
            }
        }
    }
    int vs_ch = 0, ps_ch = 0;
    for (int w = 0; w < 4; w++) {
        uint64_t m = f->vs_c_mask[w];
        while (m) {
            int b = __builtin_ctzll(m);
            m &= m - 1ull;
            uint32_t r = (uint32_t)(w * 64 + b);
            if (f->vs_c_valid[r]) {
                memcpy(fv->vsConstF + r * 4u, f->vs_c_val + r * 4u, 16u);
                fv->vsConstValid[r] = 1u;
                fv->vsConstStamp[r] = f->vs_c_stamp[r];
                fv->vsDirtyMask[w] |= (1ull << b);
            } else {
                fv->vsConstValid[r] = 0u;
                fv->vsConstStamp[r].tag = 0ull;
                fv->vsDirtyMask[w] &= ~(1ull << b);
            }
            vs_ch = 1;
        }
    }
    for (int w = 0; w < 4; w++) {
        uint64_t m = f->ps_c_mask[w];
        while (m) {
            int b = __builtin_ctzll(m);
            m &= m - 1ull;
            uint32_t r = (uint32_t)(w * 64 + b);
            if (f->ps_c_valid[r]) {
                memcpy(fv->psConstF + r * 4u, f->ps_c_val + r * 4u, 16u);
                fv->psConstValid[r] = 1u;
                fv->psConstStamp[r] = f->ps_c_stamp[r];
                fv->psDirtyMask[w] |= (1ull << b);
            } else {
                fv->psConstValid[r] = 0u;
                fv->psConstStamp[r].tag = 0ull;
                fv->psDirtyMask[w] &= ~(1ull << b);
            }
            ps_ch = 1;
        }
    }
    uint16_t sm = f->samp_stage_mask;
    while (sm) {
        int st = __builtin_ctz((uint32_t)sm);
        sm &= (uint16_t)(sm - 1u);
        uint32_t bm = f->samp_mask[st];
        uint32_t d = 0u;
        while (bm) {
            int tp = __builtin_ctz(bm);
            bm &= bm - 1u;
            if (f->samp_valid[st][tp]) {
                uint32_t sv = f->samp_val[st][tp];
                if (is_a63 && tp < 13) MR32(((uint32_t)st * 13u + (uint32_t)tp) * 4u + 0xac0dc8u) = sv;
                if (!fv->sampValid[st][tp] || fv->sampState[st][tp] != sv || ps_no_fx_cache()) {
                    fv->sampState[st][tp] = sv;
                    fv->sampValid[st][tp] = 1u;
                    d |= (1u << tp);
                }
            } else {
                fv->sampValid[st][tp] = 0u;
                fv->sampDirty[st] &= ~(1u << tp);
            }
        }
        if (d) {
            fv->sampDirty[st] |= d;
            *fv->sampDirtyMask |= (uint16_t)(1u << st);
        }
        fv->sampGen[st]++;
        *fv->extSampDirtyMask |= (uint16_t)(1u << st);
    }
    uint16_t tm = f->tex_mask;
    while (tm) {
        int st = __builtin_ctz((uint32_t)tm);
        tm &= (uint16_t)(tm - 1u);
        ps_d3d9_restore_tex((uint32_t)st, f->tex_val[st], f->tex_valid[st]);
    }
    if (f->vs_saved) { ps_d3d9_restore_vs(f->vs_val, f->vs_valid); vs_ch = 1; }
    if (f->ps_saved) { ps_d3d9_restore_ps(f->ps_val, f->ps_valid); ps_ch = 1; }
    if (vs_ch) { ++(*fv->vsStateEpoch); g_last_up_vs = NULL; }
    if (ps_ch) { ++(*fv->psStateEpoch); g_last_up_ps = NULL; }
    g_fx_sr_restoring = 0;
}

static inline void fx_sr_end(Fx *fx) {
    if (__builtin_expect(g_fx_sr_top <= 0, 0)) return;
    int idx = -1;
    for (int i = g_fx_sr_top - 1; i >= 0; i--) {
        if (g_fx_sr_stack[i].fx == fx) { idx = i; break; }
    }
    if (idx < 0) return;
    while (g_fx_sr_top > idx) {
        fx_sr_restore_frame(&g_fx_sr_stack[--g_fx_sr_top]);
    }
}

static inline int fx_inline_const_hit(const FxFastStateView *v, int is_ps, uint32_t sr, uint32_t cnt, uint64_t tag, uint32_t ver) {
    if (__builtin_expect(!v || !*v->hotDeviceNative || !tag || ps_no_fx_cache(), 0)) return 0;
    const FxConstStamp *st = is_ps ? v->psConstStamp : v->vsConstStamp;
    if (__builtin_expect(cnt == 1u, 1)) {
        if (st[sr].tag != tag || st[sr].ver != ver) return 0;
    } else if (__builtin_expect(cnt == 4u, 1)) {
        if (st[sr].tag != tag || st[sr].ver != ver ||
            st[sr+1].tag != tag || st[sr+1].ver != ver ||
            st[sr+2].tag != tag || st[sr+2].ver != ver ||
            st[sr+3].tag != tag || st[sr+3].ver != ver) return 0;
    } else {
        for (uint32_t k = 0; k < cnt; k++) {
            if (st[sr + k].tag != tag || st[sr + k].ver != ver) return 0;
        }
    }
    if (is_ps) (*v->ch_m109)++; else (*v->ch_m94)++;
    return 1;
}

static inline int fx_inline_sm(const FxFastStateView *v, int what, uint32_t a0, uint32_t a1, uint32_t a2) {
    if (__builtin_expect(!v || !*v->hotDeviceNative, 0)) return 0;
    int nc = ps_no_fx_cache();
    switch (what) {
    case SM_TEX:
        if (!nc && a0 < 16u && v->boundTexValid[a0] && v->boundTex[a0] == a1) { (*v->ch_m65)++; return 1; }
        return 0;
    case SM_SAMP:
        if (a0 < 16u && a1 < 32u) {
            if (!nc && v->sampValid[a0][a1] && v->sampState[a0][a1] == a2) { (*v->ch_m69)++; return 1; }
            ps_fx_sr_note_samp(a0, a1, v->sampState[a0][a1], v->sampValid[a0][a1]);
            v->sampState[a0][a1] = a2; v->sampValid[a0][a1] = 1;
            v->sampDirty[a0] |= (1u << a1); *v->sampDirtyMask |= (uint16_t)(1u << a0);
            v->sampGen[a0]++;
            *v->extSampDirtyMask |= (uint16_t)(1u << a0);
            return 1;
        }
        return 0;
    case SM_RS:
        if (a0 < 256u) {
            if (!nc && v->rsValid[a0] && v->renderState[a0] == a1) return 1;
            ps_fx_sr_note_rs(a0, v->renderState[a0], v->rsValid[a0]);
            v->renderState[a0] = a1; v->rsValid[a0] = 1;
            v->rsDirtyMask[a0 >> 6] |= (1ull << (a0 & 63u));
            return 1;
        }
        return 0;
    case SM_VS:
        if (!nc && *v->boundVSValid && *v->boundVS == a0) return 1;
        ps_fx_sr_note_vs(*v->boundVS, *v->boundVSValid);
        *v->boundVS = a0; *v->boundVSNat = NULL; *v->boundVSValid = 1; *v->vsDirty = 1; ++(*v->vsStateEpoch); return 1;
    case SM_PS:
        if (!nc && *v->boundPSValid && *v->boundPS == a0) return 1;
        ps_fx_sr_note_ps(*v->boundPS, *v->boundPSValid);
        *v->boundPS = a0; *v->boundPSNat = NULL; *v->boundPSValid = 1; *v->psDirty = 1; ++(*v->psStateEpoch); return 1;
    default: return 0;
    }
}

static int sm_is_known_mgr(uint32_t mgr) {
    return mgr == 0u || (mgr == 0x00a63d30u && mem_is_committed(mgr) && MR32(mgr) == 0x009915acu);
}

static void sm(CPU *c, Fx *fx, int what, int n, const uint32_t *a) {
    static const unsigned mgr_idx[SM_N] = { 7, 8, 10, 13, 14, 17, 18 };
    static const unsigned dev_idx[SM_N] = { 57, 65, 69, 92, 94, 107, 109 };
    static int s_logged = 0;
    if (__builtin_expect(!s_logged, 0)) { s_logged = 1; fprintf(stderr, "fx_mgr: first manager=%08x\n", fx->manager); }
    if (__builtin_expect(sm_is_known_mgr(fx->manager), 1)) {
        uint32_t a0 = n > 0 ? a[0] : 0, a1 = n > 1 ? a[1] : 0, a2 = n > 2 ? a[2] : 0;
        if (fx->manager == 0x00a63d30u) {
            if (what == SM_RS && a0 < 256u) MR32(a0 * 4u + 0xabfee8u) = a1;
            else if (what == SM_SAMP && a0 < 16u && a1 < 13u) MR32((a0 * 13u + a1) * 4u + 0xac0dc8u) = a2;
        }
        const FxFastStateView *fv = fx_view();
        if (fx_inline_sm(fv, what, a0, a1, a2)) return;
        const float *cs = (what == SM_VSF || what == SM_PSF) ? (const float *)(g_mem + a1) : NULL;
        if (ps_fx_try_fast_sm(dev_idx[what], a0, a1, a2, cs)) return;
        gcall(c, com_get_device(), dev_idx[what], n, a);
    } else if (fx->manager && mem_is_committed(fx->manager) && mem_is_committed(MR32(fx->manager))) {
        gcall(c, fx->manager, mgr_idx[what], n, a);
    } else {
        gcall(c, com_get_device(), dev_idx[what], n, a);
    }
}

static float as_float(const FxParam *p, uint32_t v) {
    float f;
    if (p->type == 3) { memcpy(&f, &v, 4); return f; }
    return p->type == 1 ? (v ? 1.0f : 0.0f) : (float)(int32_t)v;
}

static int state_value(Fx *fx, const FxState *st, uint32_t *v) {
    if (st->kind == ST_CONST) { *v = st->val; return 1; }
    if (st->kind == ST_PARAM) {
        const FxParam *p = &fx->params[st->ref];
        float f; memcpy(&f, &p->pv->val[0], 4);
        *v = p->type == 3 ? (uint32_t)(int32_t)f : p->pv->val[0];
        return 1;
    }
    return 0;
}

static void param_regs_cc(const FxCompConst *cc, float *out) {
    const FxParam *p = cc->param;
    const uint32_t *v = cc->pv->val;
    uint32_t *o = (uint32_t *)out;
    if (__builtin_expect(p->type == 3, 1)) {
        if (!p->elements) {
            if (p->cls == 2 && p->rows == 4 && p->cols == 4 && cc->count == 4) {
                if (cc->cls == 3) { memcpy(o, v, 64); }
                else {
#if defined(__aarch64__) && defined(__ARM_NEON)
                    uint32x4x4_t m = vld4q_u32(v);
                    vst1q_u32(o, m.val[0]); vst1q_u32(o + 4, m.val[1]);
                    vst1q_u32(o + 8, m.val[2]); vst1q_u32(o + 12, m.val[3]);
#else
                    o[0]=v[0]; o[1]=v[4]; o[2]=v[8];  o[3]=v[12];
                    o[4]=v[1]; o[5]=v[5]; o[6]=v[9];  o[7]=v[13];
                    o[8]=v[2]; o[9]=v[6]; o[10]=v[10]; o[11]=v[14];
                    o[12]=v[3]; o[13]=v[7]; o[14]=v[11]; o[15]=v[15];
#endif
                }
                return;
            }
            if (p->cls == 1 && cc->count == 1 && p->rows == 1) {
                uint32_t cols = p->cols;
                o[0] = cols > 0 ? v[0] : 0; o[1] = cols > 1 ? v[1] : 0;
                o[2] = cols > 2 ? v[2] : 0; o[3] = cols > 3 ? v[3] : 0;
                return;
            }
            if (p->cls == 0 && cc->count == 1 && p->rows == 1 && p->cols == 1) {
                o[0] = v[0]; o[1] = 0; o[2] = 0; o[3] = 0;
                return;
            }
        } else if (p->cls == 2 && p->rows == 4 && p->cols == 4 && cc->count == p->elements * 4u) {
            if (cc->cls == 3) { memcpy(o, v, (size_t)p->elements * 64u); }
            else {
                for (uint32_t e = 0; e < p->elements; e++, v += 16, o += 16) {
#if defined(__aarch64__) && defined(__ARM_NEON)
                    uint32x4x4_t m = vld4q_u32(v);
                    vst1q_u32(o, m.val[0]); vst1q_u32(o + 4, m.val[1]);
                    vst1q_u32(o + 8, m.val[2]); vst1q_u32(o + 12, m.val[3]);
#else
                    o[0]=v[0]; o[1]=v[4]; o[2]=v[8];  o[3]=v[12];
                    o[4]=v[1]; o[5]=v[5]; o[6]=v[9];  o[7]=v[13];
                    o[8]=v[2]; o[9]=v[6]; o[10]=v[10]; o[11]=v[14];
                    o[12]=v[3]; o[13]=v[7]; o[14]=v[11]; o[15]=v[15];
#endif
                }
            }
            return;
        }
    }
    memset(out, 0, (size_t)cc->count * 16);
    uint32_t per = p->rows * p->cols, ne = p->elements ? p->elements : 1, reg = 0;
    int col_stored = fx_is_colmajor_mat4(p);
    for (uint32_t e = 0; e < ne && reg < cc->count; e++) {
        const uint32_t *ve = cc->pv->val + e * per;
        if (p->cls == 2 && cc->cls == 3) {
            for (uint32_t col = 0; col < p->cols && col < 4u && reg < cc->count; col++, reg++)
                for (uint32_t row = 0; row < p->rows && row < 4u; row++)
                    out[reg * 4 + row] = as_float(p, ve[col_stored ? col * 4u + row : row * p->cols + col]);
        } else if (p->cls == 2) {
            for (uint32_t row = 0; row < p->rows && row < 4u && reg < cc->count; row++, reg++)
                for (uint32_t col = 0; col < p->cols && col < 4u; col++)
                    out[reg * 4 + col] = as_float(p, ve[col_stored ? col * 4u + row : row * p->cols + col]);
        } else {
            for (uint32_t q = 0; q < per && q < 4; q++) out[reg * 4 + q] = as_float(p, ve[q]);
            reg++;
        }
    }
}

static void param_regs_pres(const FxConst *k, const FxParam *p, float *out) {
    FxCompConst tmp;
    tmp.pv = p->pv; tmp.param = p; tmp.count = k->count; tmp.cls = (uint8_t)k->cls;
    param_regs_cc(&tmp, out);
}

/* ---- preshader VM ---------------------------------------------------------- */
enum { PR_REGS = 256 * 4 };
typedef struct { float in[PR_REGS], tmp[PR_REGS], out[PR_REGS]; uint64_t written_mask[4]; } PresRegs;

static inline float *pres_slot(FxPres *pr, PresRegs *r, uint32_t table, uint32_t off) {
    static float zero;
    switch (table) {
    case 1: if (off < (uint32_t)pr->nlit) return &pr->lit[off]; break;
    case 2: if (off < PR_REGS) return &r->in[off]; break;
    case 4: if (off < PR_REGS) { uint32_t reg = off >> 2; r->written_mask[reg >> 6] |= (1ull << (reg & 63u)); return &r->out[off]; } break;
    case 7: if (off < PR_REGS) return &r->tmp[off]; break;
    }
    zero = 0; return &zero;
}

static int pres_arg(FxPres *pr, PresRegs *r, int *pc, uint32_t *table, uint32_t *off) {
    uint32_t *c = pr->code; int n = pr->ncode, i = *pc;
    if (i + 3 > n) return 0;
    int32_t idx = 0;
    if (c[i] == 1) {
        if (i + 5 > n) return 0;
        idx = (int32_t)lrintf(*pres_slot(pr, r, c[i + 1], c[i + 2])) * 4;
        i += 2;
    }
    *table = c[i + 1]; *off = c[i + 2] + (uint32_t)idx;
    *pc = i + 3;
    return 1;
}

static float pres_op(uint32_t op, const float *a) {
    switch (op) {
    case 0x100: return a[0];
    case 0x101: return -a[0];
    case 0x103: return a[0] == 0 ? INFINITY : 1.0f / a[0];
    case 0x104: return a[0] - floorf(a[0]);
    case 0x105: return exp2f(a[0]);
    case 0x106: return log2f(fabsf(a[0]));
    case 0x107: return a[0] == 0 ? INFINITY : 1.0f / sqrtf(fabsf(a[0]));
    case 0x108: return sinf(a[0]);
    case 0x109: return cosf(a[0]);
    case 0x10a: return asinf(a[0]);
    case 0x10b: return acosf(a[0]);
    case 0x10c: return atanf(a[0]);
    case 0x200: case 0xa00: return a[0] < a[1] ? a[0] : a[1];
    case 0x201: case 0xa01: return a[0] > a[1] ? a[0] : a[1];
    case 0x202: case 0xa02: return a[0] < a[1] ? 1.0f : 0.0f;
    case 0x203: case 0xa03: return a[0] >= a[1] ? 1.0f : 0.0f;
    case 0x204: case 0xa04: return a[0] + a[1];
    case 0x205: case 0xa05: return a[0] * a[1];
    case 0x206: case 0xa06: return atan2f(a[0], a[1]);
    case 0x208: case 0xa08: return a[1] == 0 ? INFINITY : a[0] / a[1];
    case 0x300: return a[0] >= 0 ? a[1] : a[2];
    case 0x301: return a[0] != 0 ? a[1] : a[2];
    }
    return 0;
}

static int pres_inputs(uint32_t op) {
    switch (op >> 8) {
    case 0x1: return 1;
    case 0x2: case 0xa: return 2;
    case 0x3: return 3;
    case 0x5: return op == 0x502 ? 1 : 2;
    case 0xd: return op == 0xd00 ? 6 : 8;
    }
    return -1;
}

static int pres_run(FxPres *pr, PresRegs *r) {
    static int warned;
    int pc = 0;
    for (int ins = 0; ins < pr->nins && pc + 2 <= pr->ncode; ins++) {
        uint32_t code = pr->code[pc], nargs = pr->code[pc + 1];
        uint32_t op = (code & 0x7ff00000u) >> 20, ncomp = code & 0xFFFFu;
        int scalar = (code & 0x80000000u) != 0, nin = pres_inputs(op);
        pc += 2;
        if (nin < 0 || nargs != (uint32_t)nin || nin > 8 || ncomp > 4) {
            if (!warned++) fprintf(stderr, "d3dx: preshader opcode %#x (%u args, %u comps) not handled\n", op, nargs, ncomp);
            return 0;
        }
        uint32_t tb[9], of[9];
        for (int a = 0; a <= nin; a++)
            if (!pres_arg(pr, r, &pc, &tb[a], &of[a])) return 0;
        if (op == 0x500) {
            float sum = 0;
            for (uint32_t k = 0; k < ncomp; k++)
                sum += *pres_slot(pr, r, tb[0], of[0] + (scalar ? 0 : k)) * *pres_slot(pr, r, tb[1], of[1] + k);
            *pres_slot(pr, r, tb[nin], of[nin]) = sum;
        } else if (op == 0xd00 || op == 0xd01) {
            int pairs = nin / 2; float sum = 0;
            for (int q = 0; q < pairs; q++) sum += *pres_slot(pr, r, tb[q], of[q]) * *pres_slot(pr, r, tb[q + pairs], of[q + pairs]);
            *pres_slot(pr, r, tb[nin], of[nin]) = sum;
        } else if (op == 0x502) {
            for (uint32_t k = 0; k < ncomp; k++) *pres_slot(pr, r, tb[1], of[1] + k) = 0;
        } else {
            float res[4];
            for (uint32_t k = 0; k < ncomp; k++) {
                float a[3];
                for (int q = 0; q < nin; q++) a[q] = *pres_slot(pr, r, tb[q], of[q] + ((scalar && q == 0) ? 0 : k));
                res[k] = pres_op(op, a);
            }
            for (uint32_t k = 0; k < ncomp; k++) *pres_slot(pr, r, tb[nin], of[nin] + k) = res[k];
        }
    }
    return 1;
}

static inline void fx_inline_const_write(const FxFastStateView *v, int is_ps, uint32_t sr, uint32_t cnt, const float *src, uint64_t tag, uint32_t ver) {
    float *base_f = is_ps ? v->psConstF : v->vsConstF;
    uint8_t *valid = is_ps ? v->psConstValid : v->vsConstValid;
    uint64_t *dmask = is_ps ? v->psDirtyMask : v->vsDirtyMask;
    FxConstStamp *st = is_ps ? v->psConstStamp : v->vsConstStamp;
    int nc = ps_no_fx_cache();
    int sr_on = (g_fx_sr_top > 0 && !g_fx_sr_restoring);
    int any = 0;
    if (__builtin_expect(cnt == 1u, 1)) {
        float *dst = base_f + sr * 4u;
        uint64_t d0, d1, s0, s1;
        memcpy(&d0, dst, 8u); memcpy(&d1, dst + 2, 8u);
        memcpy(&s0, src, 8u); memcpy(&s1, src + 2, 8u);
        if (nc || !valid[sr] || ((d0 ^ s0) | (d1 ^ s1)) != 0ull) {
            if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(sr, dst, valid[sr], st[sr].tag, st[sr].ver); else ps_fx_sr_note_vsc_one(sr, dst, valid[sr], st[sr].tag, st[sr].ver); }
            memcpy(dst, &s0, 8u); memcpy(dst + 2, &s1, 8u);
            valid[sr] = 1u;
            dmask[sr >> 6] |= (1ull << (sr & 63u));
            any = 1;
        }
        st[sr].tag = tag; st[sr].ver = ver;
    } else if (__builtin_expect(cnt == 4u, 1)) {
        float *d0 = base_f + sr * 4u;
#if defined(__aarch64__) && defined(__ARM_NEON)
        uint32x4_t sv0 = vld1q_u32((const uint32_t *)(src + 0u));
        uint32x4_t sv1 = vld1q_u32((const uint32_t *)(src + 4u));
        uint32x4_t sv2 = vld1q_u32((const uint32_t *)(src + 8u));
        uint32x4_t sv3 = vld1q_u32((const uint32_t *)(src + 12u));
        uint32x4_t x0 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 0u)),  sv0);
        uint32x4_t x1 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 4u)),  sv1);
        uint32x4_t x2 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 8u)),  sv2);
        uint32x4_t x3 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 12u)), sv3);
        uint32x4_t xall = vorrq_u32(vorrq_u32(x0, x1), vorrq_u32(x2, x3));
        uint64x2_t x64 = vreinterpretq_u64_u32(xall);
        int all_valid = valid[sr] & valid[sr+1u] & valid[sr+2u] & valid[sr+3u];
        if (nc || !all_valid || (vgetq_lane_u64(x64, 0) | vgetq_lane_u64(x64, 1)) != 0ull) {
            uint64_t dirty_bits = 0ull;
            uint64x2_t d0_64 = vreinterpretq_u64_u32(x0);
            uint64x2_t d1_64 = vreinterpretq_u64_u32(x1);
            uint64x2_t d2_64 = vreinterpretq_u64_u32(x2);
            uint64x2_t d3_64 = vreinterpretq_u64_u32(x3);
            if (nc || !valid[sr]    || (vgetq_lane_u64(d0_64,0)|vgetq_lane_u64(d0_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(sr,    d0+0u,  valid[sr],    st[sr].tag,    st[sr].ver);    else ps_fx_sr_note_vsc_one(sr,    d0+0u,  valid[sr],    st[sr].tag,    st[sr].ver);    } vst1q_u32((uint32_t*)(d0+0u),  sv0); valid[sr]=1u;    dirty_bits |= 1ull << (sr & 63u); }
            if (nc || !valid[sr+1u] || (vgetq_lane_u64(d1_64,0)|vgetq_lane_u64(d1_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(sr+1u, d0+4u,  valid[sr+1u], st[sr+1u].tag, st[sr+1u].ver); else ps_fx_sr_note_vsc_one(sr+1u, d0+4u,  valid[sr+1u], st[sr+1u].tag, st[sr+1u].ver); } vst1q_u32((uint32_t*)(d0+4u),  sv1); valid[sr+1u]=1u; dirty_bits |= 1ull << ((sr+1u) & 63u); }
            if (nc || !valid[sr+2u] || (vgetq_lane_u64(d2_64,0)|vgetq_lane_u64(d2_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(sr+2u, d0+8u,  valid[sr+2u], st[sr+2u].tag, st[sr+2u].ver); else ps_fx_sr_note_vsc_one(sr+2u, d0+8u,  valid[sr+2u], st[sr+2u].tag, st[sr+2u].ver); } vst1q_u32((uint32_t*)(d0+8u),  sv2); valid[sr+2u]=1u; dirty_bits |= 1ull << ((sr+2u) & 63u); }
            if (nc || !valid[sr+3u] || (vgetq_lane_u64(d3_64,0)|vgetq_lane_u64(d3_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(sr+3u, d0+12u, valid[sr+3u], st[sr+3u].tag, st[sr+3u].ver); else ps_fx_sr_note_vsc_one(sr+3u, d0+12u, valid[sr+3u], st[sr+3u].tag, st[sr+3u].ver); } vst1q_u32((uint32_t*)(d0+12u), sv3); valid[sr+3u]=1u; dirty_bits |= 1ull << ((sr+3u) & 63u); }
            if (dirty_bits) {
                if (__builtin_expect((sr & 63u) <= 60u, 1)) dmask[sr >> 6] |= dirty_bits;
                else {
                    for (uint32_t k = 0; k < 4u; k++) {
                        uint32_t rk = sr + k;
                        if (dirty_bits & (1ull << (rk & 63u))) dmask[rk >> 6] |= (1ull << (rk & 63u));
                    }
                }
                any = 1;
            }
        }
#else
        for (uint32_t k = 0; k < 4u; k++) {
            uint32_t r = sr + k;
            float *dst = base_f + r * 4u;
            const float *s = src + k * 4u;
            if (nc || !valid[r] || memcmp(dst, s, 16u) != 0) {
                if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r, dst, valid[r], st[r].tag, st[r].ver); else ps_fx_sr_note_vsc_one(r, dst, valid[r], st[r].tag, st[r].ver); }
                memcpy(dst, s, 16u); valid[r] = 1u;
                dmask[r >> 6] |= (1ull << (r & 63u));
                any = 1;
            }
        }
#endif
        st[sr].tag = tag; st[sr].ver = ver;
        st[sr+1u].tag = tag; st[sr+1u].ver = ver;
        st[sr+2u].tag = tag; st[sr+2u].ver = ver;
        st[sr+3u].tag = tag; st[sr+3u].ver = ver;
    } else {
#if defined(__aarch64__) && defined(__ARM_NEON)
        uint32_t q = 0u;
        for (; q + 4u <= cnt; q += 4u) {
            uint32_t r = sr + q;
            float *d0 = base_f + r * 4u;
            const float *s0 = src + q * 4u;
            uint32x4_t sv0 = vld1q_u32((const uint32_t *)(s0 + 0u));
            uint32x4_t sv1 = vld1q_u32((const uint32_t *)(s0 + 4u));
            uint32x4_t sv2 = vld1q_u32((const uint32_t *)(s0 + 8u));
            uint32x4_t sv3 = vld1q_u32((const uint32_t *)(s0 + 12u));
            uint32x4_t x0 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 0u)),  sv0);
            uint32x4_t x1 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 4u)),  sv1);
            uint32x4_t x2 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 8u)),  sv2);
            uint32x4_t x3 = veorq_u32(vld1q_u32((const uint32_t *)(d0 + 12u)), sv3);
            uint32x4_t xall = vorrq_u32(vorrq_u32(x0, x1), vorrq_u32(x2, x3));
            uint64x2_t x64 = vreinterpretq_u64_u32(xall);
            int all_valid = valid[r] & valid[r+1u] & valid[r+2u] & valid[r+3u];
            if (nc || !all_valid || (vgetq_lane_u64(x64, 0) | vgetq_lane_u64(x64, 1)) != 0ull) {
                uint64_t dirty_bits = 0ull;
                uint64x2_t d0_64 = vreinterpretq_u64_u32(x0);
                uint64x2_t d1_64 = vreinterpretq_u64_u32(x1);
                uint64x2_t d2_64 = vreinterpretq_u64_u32(x2);
                uint64x2_t d3_64 = vreinterpretq_u64_u32(x3);
                if (nc || !valid[r]    || (vgetq_lane_u64(d0_64,0)|vgetq_lane_u64(d0_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r,    d0+0u,  valid[r],    st[r].tag,    st[r].ver);    else ps_fx_sr_note_vsc_one(r,    d0+0u,  valid[r],    st[r].tag,    st[r].ver);    } vst1q_u32((uint32_t*)(d0+0u),  sv0); valid[r]=1u;    dirty_bits |= 1ull << (r & 63u); }
                if (nc || !valid[r+1u] || (vgetq_lane_u64(d1_64,0)|vgetq_lane_u64(d1_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r+1u, d0+4u,  valid[r+1u], st[r+1u].tag, st[r+1u].ver); else ps_fx_sr_note_vsc_one(r+1u, d0+4u,  valid[r+1u], st[r+1u].tag, st[r+1u].ver); } vst1q_u32((uint32_t*)(d0+4u),  sv1); valid[r+1u]=1u; dirty_bits |= 1ull << ((r+1u) & 63u); }
                if (nc || !valid[r+2u] || (vgetq_lane_u64(d2_64,0)|vgetq_lane_u64(d2_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r+2u, d0+8u,  valid[r+2u], st[r+2u].tag, st[r+2u].ver); else ps_fx_sr_note_vsc_one(r+2u, d0+8u,  valid[r+2u], st[r+2u].tag, st[r+2u].ver); } vst1q_u32((uint32_t*)(d0+8u),  sv2); valid[r+2u]=1u; dirty_bits |= 1ull << ((r+2u) & 63u); }
                if (nc || !valid[r+3u] || (vgetq_lane_u64(d3_64,0)|vgetq_lane_u64(d3_64,1))) { if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r+3u, d0+12u, valid[r+3u], st[r+3u].tag, st[r+3u].ver); else ps_fx_sr_note_vsc_one(r+3u, d0+12u, valid[r+3u], st[r+3u].tag, st[r+3u].ver); } vst1q_u32((uint32_t*)(d0+12u), sv3); valid[r+3u]=1u; dirty_bits |= 1ull << ((r+3u) & 63u); }
                if (dirty_bits) {
                    uint32_t w = r >> 6;
                    if (((r + 3u) >> 6) == w) dmask[w] |= dirty_bits;
                    else {
                        for (uint32_t k = 0; k < 4u; k++) {
                            uint32_t rk = r + k;
                            if (dirty_bits & (1ull << (rk & 63u))) dmask[rk >> 6] |= (1ull << (rk & 63u));
                        }
                    }
                    any = 1;
                }
            }
            if (st[r].tag != tag || st[r].ver != ver) { st[r].tag = tag; st[r].ver = ver; }
            if (st[r+1u].tag != tag || st[r+1u].ver != ver) { st[r+1u].tag = tag; st[r+1u].ver = ver; }
            if (st[r+2u].tag != tag || st[r+2u].ver != ver) { st[r+2u].tag = tag; st[r+2u].ver = ver; }
            if (st[r+3u].tag != tag || st[r+3u].ver != ver) { st[r+3u].tag = tag; st[r+3u].ver = ver; }
        }
        for (; q < cnt; q++) {
            uint32_t r = sr + q;
            float *dst = base_f + r * 4u;
            uint32x4_t sv = vld1q_u32((const uint32_t *)(src + q * 4u));
            uint32x4_t dv = vld1q_u32((const uint32_t *)dst);
            uint64x2_t d64 = vreinterpretq_u64_u32(veorq_u32(dv, sv));
            if (nc || !valid[r] || (vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) != 0ull) {
                if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r, dst, valid[r], st[r].tag, st[r].ver); else ps_fx_sr_note_vsc_one(r, dst, valid[r], st[r].tag, st[r].ver); }
                vst1q_u32((uint32_t *)dst, sv);
                valid[r] = 1u;
                dmask[r >> 6] |= (1ull << (r & 63u));
                any = 1;
            }
            st[r].tag = tag; st[r].ver = ver;
        }
#else
        for (uint32_t q = 0; q < cnt; q++) {
            uint32_t r = sr + q;
            float *dst = base_f + r * 4u;
            const float *s = src + q * 4u;
            uint64_t d0, d1, s0, s1;
            memcpy(&d0, dst, 8u); memcpy(&d1, dst + 2, 8u);
            memcpy(&s0, s, 8u);   memcpy(&s1, s + 2, 8u);
            if (nc || !valid[r] || ((d0 ^ s0) | (d1 ^ s1)) != 0ull) {
                if (sr_on) { if (is_ps) ps_fx_sr_note_psc_one(r, dst, valid[r], st[r].tag, st[r].ver); else ps_fx_sr_note_vsc_one(r, dst, valid[r], st[r].tag, st[r].ver); }
                memcpy(dst, &s0, 8u); memcpy(dst + 2, &s1, 8u);
                valid[r] = 1u;
                dmask[r >> 6] |= (1ull << (r & 63u));
                any = 1;
            }
            st[r].tag = tag; st[r].ver = ver;
        }
#endif
    }
    if (!any) { if (is_ps) (*v->ch_m109)++; else (*v->ch_m94)++; }
}

static void upload_pres(CPU *c, Fx *fx, FxShader *sh, uint32_t bind_ep) {
    FxPres *pr = sh->pres;
    if (!pr) return;
    int can_cache = (pr->nin == 0 || pr->cache_in_ver != NULL);
    uint64_t pres_tag = pr->pres_tag;
    FxPresDep *deps = pr->in_deps;
    int nd = pr->nin_deps;
    if (bind_ep && deps) {
        if (sh->is_ps) for (int i = 0; i < nd; i++) deps[i].pv->last_ps_ep = bind_ep;
        else           for (int i = 0; i < nd; i++) deps[i].pv->last_vs_ep = bind_ep;
    } else if (bind_ep && pr->in_pv) {
        if (sh->is_ps) for (int i = 0; i < pr->nin; i++) { if (pr->in_pv[i]) pr->in_pv[i]->last_ps_ep = bind_ep; }
        else           for (int i = 0; i < pr->nin; i++) { if (pr->in_pv[i]) pr->in_pv[i]->last_vs_ep = bind_ep; }
    }
    if (__builtin_expect(!ps_no_fx_cache() && can_cache && pr->cache_valid && pr->cache_ver, 1)) {
        int hit = 1;
        if (__builtin_expect(deps != NULL, 1)) {
            for (int i = 0; i < nd; i++) {
                if (deps[i].pv->ver != deps[i].ver) { hit = 0; break; }
            }
        } else {
            for (int i = 0; i < pr->nin; i++) {
                FxConst *k = &pr->in[i];
                if (k->param < 0 || k->regset != 2 || !k->count || k->reg + k->count > 256) continue;
                FxParamVal *pv = pr->in_pv ? pr->in_pv[i] : fx->params[k->param].pv;
                if (!pv || !pv->val) continue;
                if (pv->ver != pr->cache_in_ver[i]) { hit = 0; break; }
            }
        }
        if (hit) {
            int fast_mgr = __builtin_expect(fx->known_mgr, 1) ? 1 : sm_is_known_mgr(fx->manager);
            const FxFastStateView *fv = fast_mgr ? fx_view() : NULL;
            if (__builtin_expect(fv && *fv->hotDeviceNative, 1)) {
                uint32_t cver = pr->cache_ver;
                int is_ps = sh->is_ps;
                const FxConstStamp *st = is_ps ? fv->psConstStamp : fv->vsConstStamp;
                for (uint16_t ri = 0; ri < pr->cache_nr; ri++) {
                    uint32_t reg = pr->cache_reg[ri], cnt = pr->cache_cnt[ri];
                    if (cnt == 1u && st[reg].tag == pres_tag && st[reg].ver == cver) {
                        if (is_ps) (*fv->ch_m109)++; else (*fv->ch_m94)++;
                        continue;
                    }
                    if (fx_inline_const_hit(fv, is_ps, reg, cnt, pres_tag, cver)) continue;
                    fx_inline_const_write(fv, is_ps, reg, cnt, pr->cache_out + reg * 4u, pres_tag, cver);
                }
                return;
            }
        }
    }
    static PresRegs s_pres;
    PresRegs *r = &s_pres;
    r->written_mask[0] = r->written_mask[1] = r->written_mask[2] = r->written_mask[3] = 0;
    if (deps) {
        int di = 0;
        for (int i = 0; i < pr->nin; i++) {
            FxConst *k = &pr->in[i];
            if (k->param < 0 || k->regset != 2 || !k->count || k->reg + k->count > 256) continue;
            FxParam *p = &fx->params[k->param];
            if (p->pv && p->pv->val) {
                if (can_cache) pr->cache_in_ver[i] = p->pv->ver;
                if (di < nd) deps[di++].ver = p->pv->ver;
                param_regs_pres(k, p, r->in + k->reg * 4);
            }
        }
    } else {
        for (int i = 0; i < pr->nin; i++) {
            FxConst *k = &pr->in[i];
            if (k->param < 0 || k->regset != 2 || !k->count || k->reg + k->count > 256) continue;
            FxParam *p = &fx->params[k->param];
            if (p->pv && p->pv->val) {
                if (can_cache) pr->cache_in_ver[i] = p->pv->ver;
                param_regs_pres(k, p, r->in + k->reg * 4);
            }
        }
    }
    if (pres_run(pr, r)) {
        uint16_t nr = 0;
        uint32_t next_ver = pr->cache_ver + 1u;
        if (!next_ver) next_ver = 1u;
        int fast_mgr = __builtin_expect(fx->known_mgr, 1) ? 1 : sm_is_known_mgr(fx->manager);
        const FxFastStateView *fv = fast_mgr ? fx_view() : NULL;
        int dev_ok = __builtin_expect(fv && *fv->hotDeviceNative, 1);
        for (int w = 0; w < 4; w++) {
            uint64_t m = r->written_mask[w];
            while (m) {
                int s = __builtin_ctzll(m), b = s;
                while (b < 64 && ((m >> b) & 1ull)) b++;
                uint64_t clr = (b - s == 64) ? ~0ull : (((1ull << (b - s)) - 1ull) << s);
                m &= ~clr;
                uint32_t reg = (uint32_t)(w * 64 + s), cnt = (uint32_t)(b - s);
                if (can_cache && nr < 32u) {
                    memcpy(pr->cache_out + reg * 4u, r->out + reg * 4u, cnt * 16u);
                    pr->cache_reg[nr] = (uint16_t)reg;
                    pr->cache_cnt[nr] = (uint16_t)cnt;
                    nr++;
                }
                if (dev_ok) {
                    fx_inline_const_write(fv, sh->is_ps, reg, cnt, r->out + reg * 4u, can_cache ? pres_tag : 0ull, can_cache ? next_ver : 0u);
                } else {
                    memcpy(g_mem + fx->scratch, r->out + reg * 4u, cnt * 16u);
                    uint32_t a[3] = { reg, fx->scratch, cnt };
                    sm(c, fx, sh->is_ps ? SM_PSF : SM_VSF, 3, a);
                }
            }
        }
        if (can_cache && nr > 0 && nr <= 32u) {
            pr->cache_nr = nr;
            pr->cache_ver = next_ver;
            pr->cache_valid = 1u;
        }
    }
}

static void uv_scale_standin(float *regs) {
    static int on = -1;
    if (on < 0) { const char *e = getenv("PROSTREET_UVSCALE_FIX"); on = !(e && *e == '0'); }
    if (on && regs[0] == 0.0f) regs[0] = 1.0f;
}

static void upload_samplers(CPU *c, Fx *fx, FxShader *sh, const FxFastStateView *fv, int fast_mgr, int dev_ok, uint32_t bind_ep) {
    int is_known_a63 = (fx->manager == 0x00a63d30u);
    for (int i = 0; i < sh->ncs; i++) {
        FxCompSamp *cs = &sh->cs[i];
        uint32_t stage = cs->stage;
        if (bind_ep && cs->tex_slot) {
            if (sh->is_ps) cs->tex_slot->last_ps_ep = bind_ep;
            else           cs->tex_slot->last_vs_ep = bind_ep;
        }
        if (__builtin_expect(dev_ok && stage < 16u, 1)) {
            if (cs->tex_slot) {
                uint32_t tex = cs->tex_slot->tex;
                if (!ps_no_fx_cache() && fv->boundTexValid[stage] && fv->boundTex[stage] == tex) { (*fv->ch_m65)++; }
                else {
                    void *tobj = cs->tex_slot->tex_pinned ? cs->tex_slot->tex_obj : NULL;
                    if (!ps_d3d9_set_tex_obj(stage, tex, tobj)) { uint32_t a[2] = { stage, tex }; sm(c, fx, SM_TEX, 2, a); }
                }
            }
            if (cs->is_static) {
                int nc = ps_no_fx_cache();
                if (!nc && cs->gen_init && cs->last_samp_gen == fv->sampGen[stage]) continue;
                uint32_t bm = cs->samp_mask;
                uint32_t dirty = 0u;
                while (bm) {
                    uint32_t tp = (uint32_t)__builtin_ctz(bm);
                    bm &= bm - 1u;
                    uint32_t sv = cs->samp_val[tp];
                    if (!nc && fv->sampValid[stage][tp] && fv->sampState[stage][tp] == sv) {
                        (*fv->ch_m69)++;
                    } else {
                        ps_fx_sr_note_samp(stage, tp, fv->sampState[stage][tp], fv->sampValid[stage][tp]);
                        if (is_known_a63) MR32((stage * 13u + tp) * 4u + 0xac0dc8u) = sv;
                        fv->sampState[stage][tp] = sv; fv->sampValid[stage][tp] = 1u;
                        dirty |= (1u << tp);
                    }
                }
                if (dirty) {
                    fv->sampDirty[stage] |= dirty;
                    *fv->sampDirtyMask |= (uint16_t)(1u << stage);
                    fv->sampGen[stage]++;
                }
                cs->last_samp_gen = fv->sampGen[stage];
                cs->gen_init = 1u;
                continue;
            }
            const FxParam *sp = cs->samp_param;
            int nc = ps_no_fx_cache();
            for (uint32_t s = 0; s < sp->nstates; s++) {
                FxState *st = &sp->states[s];
                if (st->op >= 165 && st->op <= 177) {
                    uint32_t sv = 0;
                    if (st->kind == ST_PARAM && bind_ep) {
                        FxParamVal *pv = cs->fx_params[st->ref].pv;
                        if (sh->is_ps) pv->last_ps_ep = bind_ep; else pv->last_vs_ep = bind_ep;
                    }
                    if (state_value(fx, st, &sv)) {
                        uint32_t tp = st->op - 164u;
                        if (!nc && fv->sampValid[stage][tp] && fv->sampState[stage][tp] == sv) {
                            (*fv->ch_m69)++;
                        } else {
                            ps_fx_sr_note_samp(stage, tp, fv->sampState[stage][tp], fv->sampValid[stage][tp]);
                            if (is_known_a63 && tp < 13u) MR32((stage * 13u + tp) * 4u + 0xac0dc8u) = sv;
                            fv->sampState[stage][tp] = sv; fv->sampValid[stage][tp] = 1u;
                            fv->sampDirty[stage] |= (1u << tp); *fv->sampDirtyMask |= (uint16_t)(1u << stage);
                            fv->sampGen[stage]++;
                        }
                    }
                }
            }
            continue;
        }
        const FxParam *sp = cs->samp_param;
        for (uint32_t s = 0; s < sp->nstates; s++) {
            FxState *st = &sp->states[s];
            if (st->op == 164) {
                if (cs->tex_slot) {
                    uint32_t tex = cs->tex_slot->tex;
                    if (fast_mgr && fx_inline_sm(fv, SM_TEX, stage, tex, 0)) continue;
                    uint32_t a[2] = { stage, tex };
                    sm(c, fx, SM_TEX, 2, a);
                }
            } else if (st->op >= 165 && st->op <= 177) {
                uint32_t sv = 0;
                if (state_value(fx, st, &sv)) {
                    uint32_t tp = st->op - 164u;
                    if (is_known_a63 && stage < 16u && tp < 13u) MR32((stage * 13u + tp) * 4u + 0xac0dc8u) = sv;
                    if (fast_mgr && fx_inline_sm(fv, SM_SAMP, stage, tp, sv)) continue;
                    uint32_t a[3] = { stage, tp, sv };
                    sm(c, fx, SM_SAMP, 3, a);
                }
            }
        }
    }
    if (sh->is_ps && dev_ok && sh->samp_used_mask)
        *fv->extSampDirtyMask &= (uint16_t)~sh->samp_used_mask;
}

static void upload(CPU *c, Fx *fx, FxShader *sh) {
    if (!sh) return;
    int fast_mgr = __builtin_expect(fx->known_mgr, 1) ? 1 : sm_is_known_mgr(fx->manager);
    const FxFastStateView *fv = fast_mgr ? fx_view() : NULL;
    int dev_ok = __builtin_expect(fv && *fv->hotDeviceNative, 1);
    uint32_t bind_ep = 0u;
    if (__builtin_expect(dev_ok, 1)) {
        void *dev = *fv->hotDeviceNative;
        int nc = ps_no_fx_cache();
        if (sh->is_ps) {
            uint32_t ep = *fv->psStateEpoch;
            if (!nc && g_last_up_ps == sh && g_last_up_ps_dev_ep == ep && g_last_up_ps_dev == dev) {
                if (__builtin_expect(((*fv->extSampDirtyMask) & sh->samp_used_mask) == 0u, 1))
                    return;
                upload_samplers(c, fx, sh, fv, fast_mgr, dev_ok, 0u);
                return;
            }
            if (++g_ps_ep_alloc == 0u) fx_reset_ps_epochs();
            bind_ep = g_ps_ep_alloc;
            g_last_up_ps_ep_id = bind_ep;
        } else {
            uint32_t ep = *fv->vsStateEpoch;
            if (!nc && g_last_up_vs == sh && g_last_up_vs_dev_ep == ep && g_last_up_vs_dev == dev)
                return;
            if (++g_vs_ep_alloc == 0u) fx_reset_vs_epochs();
            bind_ep = g_vs_ep_alloc;
            g_last_up_vs_ep_id = bind_ep;
        }
    } else {
        if (sh->is_ps) g_last_up_ps = NULL; else g_last_up_vs = NULL;
    }

    int is_ps = sh->is_ps;
    for (int i = 0; i < sh->ncc; i++) {
        FxCompConst *cc = &sh->cc[i];
        FxParamVal *pv = cc->pv;
        if (bind_ep) {
            if (is_ps) pv->last_ps_ep = bind_ep;
            else       pv->last_vs_ep = bind_ep;
        }
        uint64_t tag = cc->fast_tag;
        if (__builtin_expect(dev_ok && tag, 1)) {
            uint32_t ver = pv->ver;
            if (fx_inline_const_hit(fv, is_ps, cc->reg, cc->count, tag, ver)) continue;
            switch (cc->mode) {
            case CCM_MAT4_COL:
            case CCM_MAT4_ARR_COL:
                fx_inline_const_write(fv, is_ps, cc->reg, cc->count, (const float *)pv->val, tag, ver);
                continue;
            case CCM_VEC4:
                fx_inline_const_write(fv, is_ps, cc->reg, 1u, (const float *)pv->val, tag, ver);
                continue;
            case CCM_SCALAR: {
                float tmp[4] = { 0.f, 0.f, 0.f, 0.f };
                memcpy(&tmp[0], pv->val, 4u);
                fx_inline_const_write(fv, is_ps, cc->reg, 1u, tmp, tag, ver);
                continue;
            }
            case CCM_UV_SCALE: {
                float tmp[16];
                param_regs_cc(cc, tmp);
                uv_scale_standin(tmp);
                fx_inline_const_write(fv, is_ps, cc->reg, cc->count, tmp, tag, ver);
                continue;
            }
            default: {
                float tmp[16];
                float *dst_f = cc->count <= 4u ? tmp : (float *)(g_mem + fx->scratch);
                param_regs_cc(cc, dst_f);
                fx_inline_const_write(fv, is_ps, cc->reg, cc->count, dst_f, tag, ver);
                continue;
            }
            }
        }
        float *dst_f = (float *)(g_mem + fx->scratch);
        param_regs_cc(cc, dst_f);
        if (__builtin_expect(cc->is_uv_scale, 0)) uv_scale_standin(dst_f);
        uint32_t a[3] = { cc->reg, fx->scratch, cc->count };
        sm(c, fx, is_ps ? SM_PSF : SM_VSF, 3, a);
    }

    if (sh->ncs > 0) upload_samplers(c, fx, sh, fv, fast_mgr, dev_ok, bind_ep);
    if (__builtin_expect(sh->has_pres, 0)) upload_pres(c, fx, sh, bind_ep);

    if (__builtin_expect(dev_ok, 1)) {
        if (is_ps) { g_last_up_ps = sh; g_last_up_ps_dev_ep = *fv->psStateEpoch; g_last_up_ps_dev = *fv->hotDeviceNative; }
        else       { g_last_up_vs = sh; g_last_up_vs_dev_ep = *fv->vsStateEpoch; g_last_up_vs_dev = *fv->hotDeviceNative; }
    }
}

static void apply_pass(CPU *c, Fx *fx, FxPass *ps, int states) {
    if (__builtin_expect(states && ps->crs, 1)) {
        int fast_mgr = __builtin_expect(fx->known_mgr, 1) ? 1 : sm_is_known_mgr(fx->manager);
        const FxFastStateView *fv = fast_mgr ? fx_view() : NULL;
        int is_a63 = (fx->manager == 0x00a63d30u);
        for (uint32_t i = 0; i < ps->ncrs; i++) {
            const FxCompRS *r = &ps->crs[i];
            if (r->kind >= 2u) {
                int what = (r->kind == 3u) ? SM_PS : SM_VS;
                if (fast_mgr && fx_inline_sm(fv, what, r->val, 0u, 0u)) continue;
                uint32_t a[1] = { r->val };
                sm(c, fx, what, 1, a);
            } else {
                uint32_t val = r->val;
                if (__builtin_expect(r->kind == 1u, 0)) {
                    const FxParam *p = r->param;
                    float f; memcpy(&f, &p->pv->val[0], 4);
                    val = p->type == 3 ? (uint32_t)(int32_t)f : p->pv->val[0];
                }
                if (fast_mgr && fv && *fv->hotDeviceNative && r->rs < 256u) {
                    if (!ps_no_fx_cache() && fv->rsValid[r->rs] && fv->renderState[r->rs] == val) continue;
                    ps_fx_sr_note_rs(r->rs, fv->renderState[r->rs], fv->rsValid[r->rs]);
                    if (is_a63) MR32(r->rs * 4u + 0xabfee8u) = val;
                    fv->renderState[r->rs] = val; fv->rsValid[r->rs] = 1u;
                    fv->rsDirtyMask[r->rs >> 6] |= (1ull << (r->rs & 63u));
                    continue;
                }
                if (is_a63 && r->rs < 256u) MR32(r->rs * 4u + 0xabfee8u) = val;
                uint32_t a[2] = { r->rs, val };
                sm(c, fx, SM_RS, 2, a);
            }
        }
    }
    upload(c, fx, ps->vs);
    upload(c, fx, ps->ps);
}

static inline int mem_range_ok(uint32_t a, uint32_t bytes) {
    if (!bytes) return 1;
    if (__builtin_expect(bytes <= 0x4000u && (a & 0x3fffu) <= (0x4000u - bytes), 1))
        return mem_is_committed(a);
    return mem_range_committed(a, bytes);
}

/* ---- the interface ------------------------------------------------------- */

#define A(i) MR32(c->esp + 4u * (uint32_t)(i))
#define OUT32(p, v) do { uint32_t p_ = (p); if (p_ && mem_is_committed(p_)) MR32(p_) = (v); } while (0)

static int set_comp_cmp(FxParam *p, uint32_t *dst, int src_kind, uint32_t v) {
    uint32_t nv;
    float f; memcpy(&f, &v, 4);
    if (p->type == 3) { float o = src_kind == 3 ? f : src_kind == 1 ? (v ? 1.0f : 0.0f) : (float)(int32_t)v; memcpy(&nv, &o, 4); }
    else if (p->type == 1) nv = src_kind == 3 ? (f != 0.0f) : (v != 0);
    else nv = src_kind == 3 ? (uint32_t)(int32_t)f : v;
    if (*dst == nv) return 0;
    *dst = nv;
    return 1;
}
static uint32_t get_comp(const FxParam *p, uint32_t v, int dst_kind) {
    float f; memcpy(&f, &v, 4);
    if (dst_kind == 3) { float o = as_float(p, v); uint32_t u; memcpy(&u, &o, 4); return u; }
    if (dst_kind == 1) return p->type == 3 ? (f != 0.0f) : (v != 0);
    return p->type == 3 ? (uint32_t)(int32_t)f : v;
}

static void desc_param(const FxParam *p, uint32_t pd, int elem) {
    if (!pd || !mem_is_committed(pd + 40)) return;
    uint32_t per = p->rows * p->cols;
    MR32(pd + 0) = p->name_va; MR32(pd + 4) = p->sem_va;
    MR32(pd + 8) = p->cls; MR32(pd + 12) = p->type;
    MR32(pd + 16) = p->rows; MR32(pd + 20) = p->cols;
    MR32(pd + 24) = elem >= 0 ? 0 : p->elements; MR32(pd + 28) = p->nann;
    MR32(pd + 32) = 0; MR32(pd + 36) = p->flags;
    MR32(pd + 40) = p->cls <= 3 ? 4u * (elem >= 0 ? per : p->n) : 4u;
}

int fx_call(CPU *c, uint32_t self, unsigned m, uint32_t *ret) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) {
        uint32_t ab[8] = {0};
        if (__builtin_expect(c->esp && ((c->esp & 0x3fffu) <= (0x4000u - 32u)) && mem_is_committed(c->esp), 1)) {
            memcpy(ab, g_mem + c->esp, 32u);
        } else {
            for (int i = 0; i < 8; i++) {
                uint32_t va = c->esp + 4u * (uint32_t)i;
                if (mem_is_committed(va)) ab[i] = MR32(va);
            }
        }
        return ps_vk_router_fx_call(self, m, ab, ret);
    }
    uint32_t id = mem_is_committed(self + 4) ? MR32(self + 4) : 0;
    if (!id || id > (uint32_t)g_nfx) return 0;
    Fx *fx = &g_fx[id - 1];
    uint32_t eip = c->eip, r = 0;
    Ref ref; uint32_t *dst, n; FxParam *p;
    char nb[256]; const char *nm;
    switch (m) {
    case 3:
        if (mem_is_committed(A(1) + 12)) { MR32(A(1)) = 0; MR32(A(1) + 4) = fx->nparams; MR32(A(1) + 8) = fx->ntechs; MR32(A(1) + 12) = 0; }
        break;
    case 4:
        if (resolve(fx, A(1), &ref) && ref.p) desc_param(ref.p, A(2), ref.elem); else r = D3DERR_INVALIDCALL;
        break;
    case 5:
        if (resolve(fx, A(1), &ref) && ref.t && mem_is_committed(A(2) + 8)) {
            MR32(A(2)) = ref.t->name_va; MR32(A(2) + 4) = ref.t->npasses; MR32(A(2) + 8) = ref.t->nann;
        } else r = D3DERR_INVALIDCALL;
        break;
    case 6:
        if (resolve(fx, A(1), &ref) && ref.ps && mem_is_committed(A(2) + 12)) {
            MR32(A(2)) = ref.ps->name_va; MR32(A(2) + 4) = ref.ps->nann;
            MR32(A(2) + 8) = ref.ps->vs ? ref.ps->vs->bytecode : 0;
            MR32(A(2) + 12) = ref.ps->ps ? ref.ps->ps->bytecode : 0;
        } else r = D3DERR_INVALIDCALL;
        break;
    case 7: r = D3DERR_INVALIDCALL; break;
    case 8: r = (!A(1) && A(2) < fx->nparams) ? fx->params[A(2)].handle : 0; break;
    case 9:
        r = 0;
        if ((nm = guest_cstr(A(2), nb, sizeof nb)) && (p = param_by_name(fx, nm, NULL))) r = p->handle;
        break;
    case 10:
        r = 0;
        if ((nm = guest_cstr(A(2), nb, sizeof nb)))
            for (uint32_t i = 0; i < fx->nparams; i++)
                if (fx->params[i].sem[0] && !strcasecmp(fx->params[i].sem, nm)) { r = fx->params[i].handle; break; }
        break;
    case 11:
        r = 0;
        if (resolve(fx, A(1), &ref) && ref.kind == HK_PARAM && ref.p->elements && A(2) < ref.p->elements) {
            p = ref.p;
            pthread_mutex_lock(&g_fx_lock);
            if (!p->elem_handles) p->elem_handles = calloc(p->elements, 4);
            if (!p->elem_handles[A(2)])
                p->elem_handles[A(2)] = new_handle(HK_PARAM, (int)(fx - g_fx), (uint32_t)(p - fx->params), A(2), 0);
            r = p->elem_handles[A(2)];
            pthread_mutex_unlock(&g_fx_lock);
        }
        break;
    case 12: r = A(1) < fx->ntechs ? fx->techs[A(1)].handle : 0; break;
    case 13:
        r = 0;
        if ((nm = guest_cstr(A(1), nb, sizeof nb)))
            for (uint32_t i = 0; i < fx->ntechs; i++)
                if (!strcmp(fx->techs[i].name, nm)) { r = fx->techs[i].handle; break; }
        break;
    case 14: r = (resolve(fx, A(1), &ref) && ref.t && A(2) < ref.t->npasses) ? ref.t->passes[A(2)].handle : 0; break;
    case 15:
        r = 0;
        if (resolve(fx, A(1), &ref) && ref.t && (nm = guest_cstr(A(2), nb, sizeof nb)))
            for (uint32_t i = 0; i < ref.t->npasses; i++)
                if (!strcmp(ref.t->passes[i].name, nm)) { r = ref.t->passes[i].handle; break; }
        break;
    case 16: case 17: r = 0; break;
    case 18: case 19: {
        FxParam *ann = NULL; uint32_t na = 0; r = 0;
        if (resolve(fx, A(1), &ref)) {
            if (ref.ps) { ann = ref.ps->ann; na = ref.ps->nann; }
            else if (ref.t) { ann = ref.t->ann; na = ref.t->nann; }
            else if (ref.p && ref.kind == HK_PARAM) { ann = ref.p->ann; na = ref.p->nann; }
        }
        if (m == 18) { if (A(2) < na) r = ann[A(2)].handle; }
        else if ((nm = guest_cstr(A(2), nb, sizeof nb)))
            for (uint32_t i = 0; i < na; i++)
                if (!strcmp(ann[i].name, nm)) { r = ann[i].handle; break; }
        break;
    }
    case 20: case 21: case 78:
        if ((p = num_param(fx, A(1), &dst, &n)) && A(2) && mem_is_committed(A(2))) {
            uint32_t off = m == 78 ? A(3) : 0, bytes = m == 78 ? A(4) : A(3);
            if (off > 4u * n) off = 4u * n;
            if (bytes > 4u * n - off) bytes = 4u * n - off;
            if (!mem_range_ok(A(2), bytes)) { r = D3DERR_INVALIDCALL; break; }
            int changed = 1;
            if (m == 21) {
                if (fx_is_colmajor_mat4(p) && !(off & 3u)) {
                    uint32_t *o = (uint32_t *)(g_mem + A(2));
                    if (!(bytes & 63u)) {
                        for (uint32_t i = 0; i < (bytes >> 2); i += 16u) {
#if defined(__aarch64__) && defined(__ARM_NEON)
                            uint32x4x4_t mt = vld4q_u32(dst + i);
                            vst1q_u32(o + i, mt.val[0]); vst1q_u32(o + i + 4, mt.val[1]);
                            vst1q_u32(o + i + 8, mt.val[2]); vst1q_u32(o + i + 12, mt.val[3]);
#else
                            const uint32_t *si = dst + i; uint32_t *di = o + i;
                            di[0]=si[0]; di[1]=si[4]; di[2]=si[8];  di[3]=si[12];
                            di[4]=si[1]; di[5]=si[5]; di[6]=si[9];  di[7]=si[13];
                            di[8]=si[2]; di[9]=si[6]; di[10]=si[10]; di[11]=si[14];
                            di[12]=si[3]; di[13]=si[7]; di[14]=si[11]; di[15]=si[15];
#endif
                        }
                    } else {
                        for (uint32_t i = 0; i + 4u <= bytes; i += 4u) {
                            uint32_t j = i >> 2, e = j >> 4, w = j & 15u;
                            o[j] = dst[e * 16u + (w & 3u) * 4u + (w >> 2)];
                        }
                    }
                } else {
                    memcpy(g_mem + A(2), dst, bytes);
                }
            } else if (m == 78 && fx_is_colmajor_mat4(p)) {
                if (__builtin_expect(!((off | bytes) & 63u), 1)) {
                    const uint32_t *s = (const uint32_t *)(g_mem + A(2));
                    uint32_t *d = dst + (off >> 2);
                    changed = 0;
                    for (uint32_t i = 0; i < (bytes >> 2); i += 16u) {
#if defined(__aarch64__) && defined(__ARM_NEON)
                        uint32x4_t sv0 = vld1q_u32(s + i);
                        uint32x4_t sv1 = vld1q_u32(s + i + 4);
                        uint32x4_t sv2 = vld1q_u32(s + i + 8);
                        uint32x4_t sv3 = vld1q_u32(s + i + 12);
                        uint32x4_t df = veorq_u32(vld1q_u32(d + i), sv0);
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 4), sv1));
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 8), sv2));
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 12), sv3));
                        uint64x2_t d64 = vreinterpretq_u64_u32(df);
                        if ((vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) != 0ull) {
                            vst1q_u32(d + i, sv0); vst1q_u32(d + i + 4, sv1);
                            vst1q_u32(d + i + 8, sv2); vst1q_u32(d + i + 12, sv3);
                            changed = 1;
                        }
#else
                        if (memcmp(d + i, s + i, 64u) != 0) { memcpy(d + i, s + i, 64u); changed = 1; }
#endif
                    }
                } else {
                    if (memcmp((uint8_t *)dst + off, g_mem + A(2), bytes) == 0) changed = 0;
                    else memcpy((uint8_t *)dst + off, g_mem + A(2), bytes);
                }
            } else if (m == 78 && p->cls == 2 && p->rows == p->cols && !(off & 3)) {
                uint32_t dim = p->cols, per = dim * dim;
                for (uint32_t i = 0; i + 4 <= bytes; i += 4) {
                    uint32_t j = (off + i) / 4, e = j / per, w = j % per;
                    dst[e * per + (w % dim) * dim + w / dim] = MR32(A(2) + i);
                }
            } else if (m == 20 && fx_is_colmajor_mat4(p) && !(off & 3u)) {
                if (!((off | bytes) & 63u)) {
                    const uint32_t *s = (const uint32_t *)(g_mem + A(2));
                    uint32_t *d = dst + (off >> 2);
                    changed = 0;
                    for (uint32_t i = 0; i < (bytes >> 2); i += 16u) {
#if defined(__aarch64__) && defined(__ARM_NEON)
                        uint32x4x4_t mt = vld4q_u32(s + i);
                        uint32x4_t df = veorq_u32(vld1q_u32(d + i), mt.val[0]);
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 4), mt.val[1]));
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 8), mt.val[2]));
                        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 12), mt.val[3]));
                        uint64x2_t d64 = vreinterpretq_u64_u32(df);
                        if ((vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) != 0ull) {
                            vst1q_u32(d + i, mt.val[0]); vst1q_u32(d + i + 4, mt.val[1]);
                            vst1q_u32(d + i + 8, mt.val[2]); vst1q_u32(d + i + 12, mt.val[3]);
                            changed = 1;
                        }
#else
                        const uint32_t *si = s + i; uint32_t *di = d + i;
                        di[0]=si[0]; di[4]=si[1]; di[8]=si[2];  di[12]=si[3];
                        di[1]=si[4]; di[5]=si[5]; di[9]=si[6];  di[13]=si[7];
                        di[2]=si[8]; di[6]=si[9]; di[10]=si[10]; di[14]=si[11];
                        di[3]=si[12]; di[7]=si[13]; di[11]=si[14]; di[15]=si[15];
                        changed = 1;
#endif
                    }
                } else {
                    changed = 0;
                    for (uint32_t i = 0; i + 4u <= bytes; i += 4u) {
                        uint32_t j = (off + i) >> 2, e = j >> 4, w = j & 15u;
                        uint32_t idx = e * 16u + (w & 3u) * 4u + (w >> 2), val = MR32(A(2) + i);
                        if (dst[idx] != val) { dst[idx] = val; changed = 1; }
                    }
                }
            } else {
                if (memcmp((uint8_t *)dst + off, g_mem + A(2), bytes) == 0) changed = 0;
                else memcpy((uint8_t *)dst + off, g_mem + A(2), bytes);
            }
            if (m != 21 && p->is_blur) { memset(dst, 0, 4u * n); changed = 1; }
            if (m != 21 && changed) fx_bump_param(fx, p);
        } else if (m != 78 && resolve(fx, A(1), &ref) && ref.p && ref.p->cls == 4 && A(2) && mem_is_committed(A(2))) {
            if (m == 20) fx_set_param_tex(fx, ref.p, MR32(A(2)));
            else MR32(A(2)) = ref.p->ts ? ref.p->ts->tex : 0u;
        } else r = D3DERR_INVALIDCALL;
        break;
    case 22: case 26: case 30:
        if ((p = num_param(fx, A(1), &dst, &n))) {
            if (set_comp_cmp(p, dst, m == 22 ? 1 : m == 26 ? 2 : 3, p->is_blur ? 0 : A(2)))
                fx_bump_param(fx, p);
        } else r = D3DERR_INVALIDCALL;
        break;
    case 23: case 27: case 31:
        if ((p = num_param(fx, A(1), &dst, &n))) OUT32(A(2), get_comp(p, dst[0], m == 23 ? 1 : m == 27 ? 2 : 3));
        else r = D3DERR_INVALIDCALL;
        break;
    case 24: case 28: case 32: case 25: case 29: case 33:
        if ((p = num_param(fx, A(1), &dst, &n)) && A(2) && mem_is_committed(A(2))) {
            int kind = (m == 24 || m == 25) ? 1 : (m == 28 || m == 29) ? 2 : 3, get = m & 1, ch = 0;
            if (!mem_range_ok(A(2), 4u * (A(3) < n ? A(3) : n))) { r = D3DERR_INVALIDCALL; break; }
            for (uint32_t i = 0; i < A(3) && i < n; i++) {
                if (get) MR32(A(2) + 4 * i) = get_comp(p, dst[i], kind);
                else ch |= set_comp_cmp(p, &dst[i], kind, MR32(A(2) + 4 * i));
            }
            if (!get && ch) fx_bump_param(fx, p);
        } else r = D3DERR_INVALIDCALL;
        break;
    case 34: case 35: case 36: case 37:
        if ((p = num_param(fx, A(1), &dst, &n)) && A(2) && mem_is_committed(A(2))) {
            uint32_t per = p->rows * p->cols, cnt = m >= 36 ? A(3) : 1, comps = per < 4 ? per : 4;
            int ch = 0;
            if (per && cnt > n / per) cnt = n / per;
            if (!per || !mem_range_ok(A(2), 16u * cnt)) { r = D3DERR_INVALIDCALL; break; }
            for (uint32_t e = 0; e < cnt && (e + 1) * per <= n; e++)
                for (uint32_t q = 0; q < comps; q++) {
                    if (m & 1) MR32(A(2) + 16 * e + 4 * q) = get_comp(p, dst[e * per + q], 3);
                    else ch |= set_comp_cmp(p, &dst[e * per + q], 3, p->is_blur ? 0 : MR32(A(2) + 16 * e + 4 * q));
                }
            if (!(m & 1) && ch) fx_bump_param(fx, p);
        } else r = D3DERR_INVALIDCALL;
        break;
    case 38: case 39: case 40: case 41: case 42: case 43:
    case 44: case 45: case 46: case 47: case 48: case 49:
        if ((p = num_param(fx, A(1), &dst, &n)) && A(2) && mem_is_committed(A(2))) {
            unsigned base = m >= 44 ? m - 44 : m - 38;
            int tr = m >= 44, get = base & 1, col_stored = fx_is_colmajor_mat4(p), ch = 0;
            uint32_t per = p->rows * p->cols, cnt = base >= 2 ? A(3) : 1;
            for (uint32_t e = 0; e < cnt && (e + 1) * per <= n; e++) {
                if (base >= 4 && !mem_range_committed(A(2) + 4 * e, 4)) break;
                uint32_t mp = base >= 4 ? MR32(A(2) + 4 * e) : A(2) + 64 * e;
                if (!mem_range_ok(mp, 64)) break;
                for (uint32_t row = 0; row < 4; row++) for (uint32_t col = 0; col < 4; col++) {
                    uint32_t g = mp + 4 * (tr ? col * 4 + row : row * 4 + col);
                    int in = row < p->rows && col < p->cols;
                    uint32_t di = e * per + (col_stored ? col * 4u + row : row * p->cols + col);
                    if (get) { float one = row == col ? 1.0f : 0.0f; uint32_t u; memcpy(&u, &one, 4);
                               MR32(g) = in ? get_comp(p, dst[di], 3) : u; }
                    else if (in) ch |= set_comp_cmp(p, &dst[di], 3, MR32(g));
                }
            }
            if (!get && ch) fx_bump_param(fx, p);
        } else r = D3DERR_INVALIDCALL;
        break;
    case 50: break;
    case 51: OUT32(A(2), 0); r = D3DERR_INVALIDCALL; break;
    case 52:
        if (resolve(fx, A(1), &ref) && ref.p && ref.kind == HK_PARAM) fx_set_param_tex(fx, ref.p, A(2)); else r = D3DERR_INVALIDCALL;
        break;
    case 53:
        if (resolve(fx, A(1), &ref) && ref.p) OUT32(A(2), ref.p->ts ? ref.p->ts->tex : 0u); else r = D3DERR_INVALIDCALL;
        break;
    case 54: case 55: OUT32(A(2), 0); break;
    case 56: break;
    case 57: OUT32(A(1), 0); break;
    case 58:
        if (resolve(fx, A(1), &ref) && ref.t && !ref.ps) fx->cur_tech = (int)(ref.t - fx->techs); else r = D3DERR_INVALIDCALL;
        break;
    case 59: r = fx->ntechs ? fx->techs[fx->cur_tech].handle : 0; break;
    case 60: break;
    case 61: {
        uint32_t next = 0;
        if (!A(1)) next = fx->ntechs ? fx->techs[0].handle : 0;
        else if (resolve(fx, A(1), &ref) && ref.t && (uint32_t)(ref.t - fx->techs) + 1 < fx->ntechs) next = ref.t[1].handle;
        OUT32(A(2), next);
        r = next ? 0 : 1;
        break;
    }
    case 62: r = 1; break;
    case 63: {
        uint32_t np = fx->ntechs ? fx->techs[fx->cur_tech].npasses : 0;
        if (fx->ntechs && fx->techs[fx->cur_tech].is_blur_tech) np = 0;
        fx_sr_begin(fx);
        OUT32(A(1), np);
        fx->cur_pass = -1;
        break;
    }
    case 64:
        if (fx->ntechs && A(1) < fx->techs[fx->cur_tech].npasses) {
            fx->cur_pass = (int)A(1);
            fx->techs[fx->cur_tech].pass_hits++;
            apply_pass(c, fx, &fx->techs[fx->cur_tech].passes[fx->cur_pass], 1);
        } else r = D3DERR_INVALIDCALL;
        break;
    case 65:
        if (fx->ntechs && fx->cur_pass >= 0) apply_pass(c, fx, &fx->techs[fx->cur_tech].passes[fx->cur_pass], 0);
        break;
    case 66: fx->cur_pass = -1; break;
    case 67: fx_sr_end(fx); break;
    case 68: OUT32(A(1), com_get_device()); break;
    case 69: case 70: break;
    case 71: fx->manager = A(1); fx->known_mgr = (uint8_t)sm_is_known_mgr(A(1)); break;
    case 72: OUT32(A(1), fx->manager); break;
    case 73: case 75: case 76: break;
    case 74: r = 0; break;
    case 77: OUT32(A(2), 0); r = D3DERR_INVALIDCALL; break;
    default: return 0;
    }
    c->eip = eip;
    *ret = r;
    return 1;
}

static inline Fx *fx_obj_fast(uint32_t obj) {
    if (__builtin_expect(!obj || !mem_is_committed(obj + 4u), 0)) return NULL;
    uint32_t id = MR32(obj + 4u);
    if (__builtin_expect(!id || id > (uint32_t)g_nfx, 0)) return NULL;
    return &g_fx[id - 1u];
}

/* Direct-mapped (obj, handle) cache for immortal Fx/DFXH pairs (g_fx is append-only). */
typedef struct {
    uint32_t obj;
    uint32_t handle;
    Fx *fx;
    FxParam *p;
} FxHandleCacheEnt;
enum { FX_HC_MASK = 1023u };
static FxHandleCacheEnt g_fx_hc[FX_HC_MASK + 1u];

static inline FxParam *fx_param_cached(uint32_t obj, uint32_t handle, int need_unindexed, Fx **out_fx) {
    if (__builtin_expect(!obj || !handle, 0)) return NULL;
    uint32_t slot = (((obj >> 3) * 0x9e3779b1u) ^ ((handle >> 4) * 0x85ebca77u)) & FX_HC_MASK;
    FxHandleCacheEnt *e = &g_fx_hc[slot];
    if (__builtin_expect(e->obj == obj && e->handle == handle && e->p != NULL, 1)) {
        if (out_fx) *out_fx = e->fx;
        return e->p;
    }
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx || !mem_is_committed(handle), 0)) return NULL;
    const uint32_t *hp = (const uint32_t *)(g_mem + handle);
    uint32_t fxi = (uint32_t)(fx - g_fx);
    if (__builtin_expect(hp[0] != H_MAGIC || hp[1] != HK_PARAM || hp[2] != fxi || hp[3] >= fx->nparams, 0)) return NULL;
    if (need_unindexed && __builtin_expect(hp[4] != 0xFFFFFFFFu, 0)) return NULL;
    FxParam *p = &fx->params[hp[3]];
    if (need_unindexed) {
        e->obj = obj; e->handle = handle; e->fx = fx; e->p = p;
    }
    if (out_fx) *out_fx = fx;
    return p;
}

int ps_fx_set_raw_matrix4_ptr(uint32_t obj, uint32_t handle, const uint32_t *s) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_raw_matrix4_ptr(obj, handle, s);
    if (__builtin_expect(!s, 0)) return 0;
    FxParam *p = fx_param_cached(obj, handle, 1, NULL);
    if (__builtin_expect(!p || !p->pv || !p->pv->val || p->cls != 2u || p->rows != 4u || p->cols != 4u || p->elements || p->is_blur, 0)) return 0;
    uint32_t *dst = p->pv->val;
#if defined(__aarch64__) && defined(__ARM_NEON)
    uint32x4_t sv0 = vld1q_u32(s);
    uint32x4_t sv1 = vld1q_u32(s + 4);
    uint32x4_t sv2 = vld1q_u32(s + 8);
    uint32x4_t sv3 = vld1q_u32(s + 12);
    uint32x4_t diff = veorq_u32(vld1q_u32(dst), sv0);
    diff = vorrq_u32(diff, veorq_u32(vld1q_u32(dst + 4), sv1));
    diff = vorrq_u32(diff, veorq_u32(vld1q_u32(dst + 8), sv2));
    diff = vorrq_u32(diff, veorq_u32(vld1q_u32(dst + 12), sv3));
    uint64x2_t d64 = vreinterpretq_u64_u32(diff);
    if ((vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) == 0ull) return 1;
    vst1q_u32(dst, sv0); vst1q_u32(dst + 4, sv1);
    vst1q_u32(dst + 8, sv2); vst1q_u32(dst + 12, sv3);
#else
    if (memcmp(dst, s, 64u) == 0) return 1;
    memcpy(dst, s, 64u);
#endif
    fx_bump_pv(p->pv);
    return 1;
}

int ps_fx_set_raw_matrix4(uint32_t obj, uint32_t handle, uint32_t src_va) {
    if (__builtin_expect(!src_va || !mem_is_committed(src_va), 0)) return 0;
    if (__builtin_expect((src_va & 0x3fffu) > (0x4000u - 64u) && !mem_range_committed(src_va, 64u), 0)) return 0;
    return ps_fx_set_raw_matrix4_ptr(obj, handle, (const uint32_t *)(g_mem + src_va));
}

static void check_bad_bone_palette(Fx *fx, FxParam *p, uint32_t src_va, uint32_t count, const float *sf, uint32_t nmats) {
    static int s_badbone = 0;
    static uint32_t s_tot = 0, s_nan = 0, s_allz = 0, s_det0 = 0, s_row3 = 0, s_calls = 0;
    static uint32_t s_lsrc = 0, s_lcnt = 0, s_lgood = 0, s_lbad = 0;
    static const char *s_lfx = "", *s_lp = "";
    static int64_t s_next_ns = 0;
    s_calls++;
    for (uint32_t bi = 0; bi < nmats; bi++) {
        const float *m = sf + bi * 16u;
        const char *reason = NULL;
        int rk = 0;
        for (int k = 0; k < 16; k++) {
            float v = m[k];
            if (!(v == v) || v > 1e6f || v < -1e6f) { reason = "nan_or_huge"; rk = 1; break; }
        }
        if (!reason && p->is_bone_name && count >= 2u) {
            float det = m[0]*(m[5]*m[10] - m[6]*m[9])
                      - m[1]*(m[4]*m[10] - m[6]*m[8])
                      + m[2]*(m[4]*m[9]  - m[5]*m[8]);
            int allz = (m[0]==0.f && m[1]==0.f && m[2]==0.f && m[4]==0.f && m[5]==0.f && m[6]==0.f && m[8]==0.f && m[9]==0.f && m[10]==0.f);
            if (allz) { reason = "all_zero_3x3"; rk = 2; }
            else if (det > -1e-6f && det < 1e-6f) { reason = "singular_det"; rk = 3; }
            else if (fabsf(m[15] - 1.0f) > 0.05f || fabsf(m[12]) > 0.05f || fabsf(m[13]) > 0.05f) { reason = "bad_row3"; rk = 4; }
        }
        if (reason) {
            uint32_t good = 0u, bad_n = 0u;
            for (uint32_t bj = 0; bj < nmats; bj++) {
                const float *q = sf + bj * 16u;
                float qd = q[0]*(q[5]*q[10]-q[6]*q[9]) - q[1]*(q[4]*q[10]-q[6]*q[8]) + q[2]*(q[4]*q[9]-q[5]*q[8]);
                if (qd > -1e-6f && qd < 1e-6f) bad_n++; else good++;
            }
            s_tot++;
            if (rk == 1) s_nan++; else if (rk == 2) s_allz++; else if (rk == 3) s_det0++; else s_row3++;
            s_lfx = fx->name; s_lp = p->name ? p->name : "?";
            s_lsrc = src_va; s_lcnt = count; s_lgood = good; s_lbad = bad_n;
            if (s_badbone < 16) {
                s_badbone++;
                const uint32_t *mu = (const uint32_t *)m;
                char buf[512];
                snprintf(buf, sizeof buf,
                         "BADMAT(%s) fx=%s p=%s src=%08x cnt=%u bi=%u good=%u bad=%u ovf=%u: %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g | %.3g %.3g %.3g %.3g hex=%08x %08x %08x %08x %08x %08x",
                         reason, fx->name, p->name ? p->name : "?", src_va, count, bi, good, bad_n, MR32(0xbfbe4cu),
                         m[0],m[1],m[2],m[3], m[4],m[5],m[6],m[7], m[8],m[9],m[10],m[11], m[12],m[13],m[14],m[15],
                         mu[0],mu[4],mu[8],mu[12],mu[13],mu[14]);
                plat_fatal_log(buf);
            }
            break;
        }
    }
    if (__builtin_expect((s_calls & 255u) == 0u, 0)) {
        struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
        int64_t now = (int64_t)ts.tv_sec * 1000000000ll + ts.tv_nsec;
        if (!s_next_ns) s_next_ns = now + 1000000000ll;
        else if (now >= s_next_ns) {
            char buf[260];
            snprintf(buf, sizeof buf,
                     "BADMAT_RACE: calls=%u tot=%u nan=%u allz=%u det0=%u row3=%u last=%s.%s src=%08x cnt=%u g=%u b=%u",
                     s_calls, s_tot, s_nan, s_allz, s_det0, s_row3, s_lfx, s_lp, s_lsrc, s_lcnt, s_lgood, s_lbad);
            plat_fatal_log(buf);
            s_calls = s_tot = s_nan = s_allz = s_det0 = s_row3 = 0u;
            s_next_ns = now + 1000000000ll;
        }
    }
}

int ps_fx_set_raw_matrices(uint32_t obj, uint32_t handle, uint32_t src_va, uint32_t count) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_raw_matrices(obj, handle, src_va, count);
    if (__builtin_expect(!src_va || !count || !mem_is_committed(src_va), 0)) return 0;
    Fx *fx = NULL;
    FxParam *p = fx_param_cached(obj, handle, 1, &fx);
    if (__builtin_expect(!p || !p->pv || !p->pv->val || p->cls != 2u || p->rows != 4u || p->cols != 4u || p->is_blur, 0)) return 0;
    uint32_t bytes = count << 6;
    if (bytes > 4u * p->n) bytes = 4u * p->n;
    if (__builtin_expect(!bytes || (bytes & 63u) || !mem_range_ok(src_va, bytes), 0)) return 0;
    const uint32_t *s = (const uint32_t *)(g_mem + src_va);
    if (__builtin_expect(fx->is_car_fx != 0u && count >= 1u, 0))
        check_bad_bone_palette(fx, p, src_va, count, (const float *)s, bytes >> 6);
    float fix_stack[64 * 16];
    float *fix_heap = NULL;
    if (__builtin_expect(fx->is_car_fx != 0u && p->is_bone_name && count >= 2u && ps_fix_allz_bone_enabled(), 0)) {
        uint32_t nmats = bytes >> 6;
        const float *sf = (const float *)s;
        int any_allz = 0;
        for (uint32_t bi = 0; bi < nmats; bi++) {
            const float *m = sf + bi * 16u;
            if (m[0]==0.f && m[1]==0.f && m[2]==0.f &&
                m[4]==0.f && m[5]==0.f && m[6]==0.f &&
                m[8]==0.f && m[9]==0.f && m[10]==0.f) {
                any_allz = 1;
                break;
            }
        }
        if (__builtin_expect(any_allz, 0)) {
            float *dst_fix = nmats <= 64u ? fix_stack : (fix_heap = (float *)malloc(bytes));
            if (dst_fix) {
                memcpy(dst_fix, s, bytes);
                for (uint32_t bi = 0; bi < nmats; bi++) {
                    float *m = dst_fix + bi * 16u;
                    if (m[0]==0.f && m[1]==0.f && m[2]==0.f &&
                        m[4]==0.f && m[5]==0.f && m[6]==0.f &&
                        m[8]==0.f && m[9]==0.f && m[10]==0.f) {
                        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f;
                        if (m[12]==0.f && m[13]==0.f && m[14]==0.f && m[15]==0.f) m[15] = 1.0f;
                    }
                }
                s = (const uint32_t *)dst_fix;
            }
        }
    }
    uint32_t *d = p->pv->val;
    int changed = 0;
    for (uint32_t i = 0; i < (bytes >> 2); i += 16u) {
#if defined(__aarch64__) && defined(__ARM_NEON)
        uint32x4_t sv0 = vld1q_u32(s + i);
        uint32x4_t sv1 = vld1q_u32(s + i + 4);
        uint32x4_t sv2 = vld1q_u32(s + i + 8);
        uint32x4_t sv3 = vld1q_u32(s + i + 12);
        uint32x4_t df = veorq_u32(vld1q_u32(d + i), sv0);
        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 4), sv1));
        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 8), sv2));
        df = vorrq_u32(df, veorq_u32(vld1q_u32(d + i + 12), sv3));
        uint64x2_t d64 = vreinterpretq_u64_u32(df);
        if ((vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) != 0ull) {
            vst1q_u32(d + i, sv0); vst1q_u32(d + i + 4, sv1);
            vst1q_u32(d + i + 8, sv2); vst1q_u32(d + i + 12, sv3);
            changed = 1;
        }
#else
        if (memcmp(d + i, s + i, 64u) != 0) { memcpy(d + i, s + i, 64u); changed = 1; }
#endif
    }
    if (__builtin_expect(fix_heap != NULL, 0)) free(fix_heap);
    if (changed) fx_bump_pv(p->pv);
    return 1;
}

int ps_fx_set_raw_vec4_ptr(uint32_t obj, uint32_t handle, const uint32_t *s) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_raw_vec4_ptr(obj, handle, s);
    if (__builtin_expect(!s, 0)) return 0;
    FxParam *p = fx_param_cached(obj, handle, 1, NULL);
    if (__builtin_expect(!p || !p->pv || !p->pv->val || p->cls == 2u || p->n < 4u || p->is_blur, 0)) return 0;
    uint32_t *dst = p->pv->val;
    if (dst[0] == s[0] && dst[1] == s[1] && dst[2] == s[2] && dst[3] == s[3]) return 1;
    dst[0] = s[0]; dst[1] = s[1]; dst[2] = s[2]; dst[3] = s[3];
    fx_bump_pv(p->pv);
    return 1;
}

int ps_fx_set_raw_vec4(uint32_t obj, uint32_t handle, uint32_t src_va) {
    if (__builtin_expect(!src_va || !mem_is_committed(src_va), 0)) return 0;
    if (__builtin_expect((src_va & 0x3fffu) > (0x4000u - 16u) && !mem_range_committed(src_va, 16u), 0)) return 0;
    return ps_fx_set_raw_vec4_ptr(obj, handle, (const uint32_t *)(g_mem + src_va));
}

int ps_fx_set_texture(uint32_t obj, uint32_t handle, uint32_t tex) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_texture(obj, handle, tex);
    Fx *fx = NULL;
    FxParam *p = fx_param_cached(obj, handle, 0, &fx);
    if (__builtin_expect(!p || !fx, 0)) return 0;
    fx_set_param_tex(fx, p, tex);
    return 1;
}

int ps_fx_set_float(uint32_t obj, uint32_t handle, uint32_t fbits) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_float(obj, handle, fbits);
    FxParam *p = fx_param_cached(obj, handle, 1, NULL);
    if (__builtin_expect(!p || !p->pv || !p->pv->val || p->type != 3u || p->is_blur, 0)) return 0;
    if (p->pv->val[0] == fbits) return 1;
    p->pv->val[0] = fbits;
    fx_bump_pv(p->pv);
    return 1;
}

int ps_fx_get_technique(uint32_t obj, uint32_t idx, uint32_t *out_h) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_get_technique(obj, idx, out_h);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx, 0)) return 0;
    *out_h = idx < fx->ntechs ? fx->techs[idx].handle : 0u;
    return 1;
}

int ps_fx_set_technique(uint32_t obj, uint32_t handle) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_set_technique(obj, handle);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx || !handle || !mem_is_committed(handle), 0)) return 0;
    const uint32_t *hp = (const uint32_t *)(g_mem + handle);
    uint32_t fxi = (uint32_t)(fx - g_fx);
    if (__builtin_expect(hp[0] != H_MAGIC || hp[1] != HK_TECH || hp[2] != fxi || hp[3] >= fx->ntechs, 0)) return 0;
    fx->cur_tech = (int)hp[3];
    return 1;
}

int ps_fx_begin(uint32_t obj, uint32_t out_passes_va) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_begin(obj, out_passes_va);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx, 0)) return 0;
    uint32_t np = fx->ntechs ? fx->techs[fx->cur_tech].npasses : 0;
    if (fx->ntechs && fx->techs[fx->cur_tech].is_blur_tech) np = 0;
    fx_sr_begin(fx);
    OUT32(out_passes_va, np);
    fx->cur_pass = -1;
    return 1;
}

int ps_fx_begin_pass(CPU *c, uint32_t obj, uint32_t pass) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_begin_pass(obj, pass);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx || !fx->ntechs || pass >= fx->techs[fx->cur_tech].npasses, 0)) return 0;
    fx->cur_pass = (int)pass;
    fx->techs[fx->cur_tech].pass_hits++;
    apply_pass(c, fx, &fx->techs[fx->cur_tech].passes[pass], 1);
    {
        static uint32_t s_sh_pdump = 0u;
        const char *tn = fx->techs[fx->cur_tech].name ? fx->techs[fx->cur_tech].name : "";
        int bit = -1;
        if (!strcmp(fx->name, "IDI_SHADOWMAPMESH_FX")) bit = 0;
        else if (!strcmp(fx->name, "IDI_ROAD_FX") && strstr(tn, "LiSPSM")) bit = 1;
        else if (!strcmp(fx->name, "IDI_ROAD_FX")) bit = 2;
        else if (!strcmp(fx->name, "IDI_WORLDNORMALMAP_FX")) bit = 3;
        else if (!strcmp(fx->name, "IDI_CAR_FX") && strstr(tn, "LiSPSM")) bit = 4;
        if (__builtin_expect(bit >= 0 && !(s_sh_pdump & (1u << bit)), 0)) {
            s_sh_pdump |= (1u << bit);
            uint32_t cull = 0u; float sh_en = -1.f, sh_rx = -1.f, p0[4] = {}, p1[4] = {}, bm[16] = {};
            int hb = 0;
            for (uint32_t i = 0; i < fx->nparams; i++) {
                FxParam *p = &fx->params[i];
                if (!p->pv || !p->pv->val || !p->name) continue;
                if (!strcmp(p->name, "Cull_Mode") && p->n >= 1) cull = p->pv->val[0];
                else if (!strcmp(p->name, "cfShadowMapEnabled") && p->n >= 1) memcpy(&sh_en, p->pv->val, 4);
                else if (!strcmp(p->name, "cfReceiveShadow") && p->n >= 1) memcpy(&sh_rx, p->pv->val, 4);
                else if (!strcmp(p->name, "cvShadowParams0") && p->n >= 4) memcpy(p0, p->pv->val, 16);
                else if (!strcmp(p->name, "cvShadowParams1") && p->n >= 4) memcpy(p1, p->pv->val, 16);
                else if (!strcmp(p->name, "cmShadowMapBiasMatrix") && p->n >= 16) { memcpy(bm, p->pv->val, 64); hb = 1; }
            }
            char sbuf[512];
            snprintf(sbuf, sizeof sbuf,
                     "SHADOW_PARAMS fx=%s tech=%s cull=%u en=%.2f rx=%.2f p0=(%.4g %.4g %.4g %.4g) p1=(%.4g %.4g %.4g %.4g) bm%d=[%.4g %.4g %.4g %.4g | %.4g %.4g %.4g %.4g | %.4g %.4g %.4g %.4g | %.4g %.4g %.4g %.4g]",
                     fx->name, tn, cull, sh_en, sh_rx,
                     p0[0], p0[1], p0[2], p0[3], p1[0], p1[1], p1[2], p1[3], hb,
                     bm[0], bm[1], bm[2], bm[3], bm[4], bm[5], bm[6], bm[7],
                     bm[8], bm[9], bm[10], bm[11], bm[12], bm[13], bm[14], bm[15]);
            plat_fatal_log(sbuf);
        }
    }
    return 1;
}

int ps_fx_commit_changes(CPU *c, uint32_t obj) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_commit_changes(obj);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx, 0)) return 0;
    if (fx->ntechs && fx->cur_pass >= 0) apply_pass(c, fx, &fx->techs[fx->cur_tech].passes[fx->cur_pass], 0);
    return 1;
}

int ps_fx_end_pass(uint32_t obj) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_end_pass(obj);
    Fx *fx = fx_obj_fast(obj);
    if (__builtin_expect(!fx, 0)) return 0;
    fx->cur_pass = -1;
    return 1;
}

int ps_fx_end(uint32_t obj) {
    if (__builtin_expect(ps_vk_router_is_active(), 1)) return ps_vk_router_fx_end(obj);
    Fx *fx = fx_obj_fast(obj);
    if (!fx) return 0;
    fx_sr_end(fx);
    return 1;
}

void ps_fx_prof_dump(char *buf, int cap) {
    if (!buf || cap <= 32) return;
    struct { const char *fx; const char *tech; uint32_t cnt; } top[8];
    memset(top, 0, sizeof top);
    uint32_t total = 0;
    for (int i = 0; i < g_nfx; i++) {
        Fx *fx = &g_fx[i];
        for (uint32_t t = 0; t < fx->ntechs; t++) {
            uint32_t h = fx->techs[t].pass_hits;
            if (!h) continue;
            fx->techs[t].pass_hits = 0;
            total += h;
            for (int k = 0; k < 8; k++) {
                if (h > top[k].cnt) {
                    for (int j = 7; j > k; j--) top[j] = top[j - 1];
                    top[k].fx = fx->name;
                    top[k].tech = fx->techs[t].name ? fx->techs[t].name : "?";
                    top[k].cnt = h;
                    break;
                }
            }
        }
    }
    if (!total) { buf[0] = 0; return; }
    int p = snprintf(buf, (size_t)cap, "fx_top(%u):", total);
    for (int k = 0; k < 8 && top[k].cnt && p < cap - 32; k++)
        p += snprintf(buf + p, (size_t)(cap - p), " %s.%s=%u", top[k].fx, top[k].tech, top[k].cnt);
}
