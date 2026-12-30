#include "ps_vk_fx.h"
#include "ps_vk_resources.h"

#include <android/log.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ps_vk {

static constexpr uint32_t kFxMagic = 0xFEFF0901u;

static inline uint32_t rd_u32(const uint8_t* buf, size_t len, size_t off, bool& ok) {
    if (off + 4 > len || off + 4 < off) { ok = false; return 0; }
    uint32_t v = 0;
    std::memcpy(&v, buf + off, 4);
    return v;
}

static inline uint32_t rotl32(uint32_t x, uint32_t n) { return (x << n) | (x >> (32u - n)); }

void FxRuntime::sha1_prefix8(const uint8_t* data, size_t len, uint8_t out8[8]) {
    uint32_t h0 = 0x67452301u, h1 = 0xEFCDAB89u, h2 = 0x98BADCFEu, h3 = 0x10325476u, h4 = 0xC3D2E1F0u;
    const size_t pad_len = ((len + 9u + 63u) & ~size_t(63));
    std::vector<uint8_t> msg(pad_len, 0u);
    if (len > 0) std::memcpy(msg.data(), data, len);
    msg[len] = 0x80u;
    const uint64_t bit_len = uint64_t(len) * 8ull;
    for (int i = 0; i < 8; ++i) msg[pad_len - 1u - size_t(i)] = uint8_t(bit_len >> (8u * i));

    uint32_t w[80];
    for (size_t off = 0; off < pad_len; off += 64u) {
        for (int i = 0; i < 16; ++i) {
            const uint8_t* p = msg.data() + off + size_t(i) * 4u;
            w[i] = (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
        }
        for (int i = 16; i < 80; ++i) w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; ++i) {
            uint32_t f = 0, k = 0;
            if (i < 20)      { f = (b & c) | ((~b) & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d;            k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else             { f = b ^ c ^ d;            k = 0xCA62C1D6u; }
            const uint32_t t = rotl32(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rotl32(b, 30); b = a; a = t;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }
    out8[0] = uint8_t(h0 >> 24); out8[1] = uint8_t(h0 >> 16); out8[2] = uint8_t(h0 >> 8); out8[3] = uint8_t(h0);
    out8[4] = uint8_t(h1 >> 24); out8[5] = uint8_t(h1 >> 16); out8[6] = uint8_t(h1 >> 8); out8[7] = uint8_t(h1);
}

size_t FxRuntime::trim_dxso_len(const uint8_t* data, size_t max_len) {
    static const uint8_t kOpLen1x[97] = {
        /* 0..15  */ 0,2,3,3,4,3,2,2,3,3,3,3,3,3,2,2,
        /* 16..31 */ 2,3,4,2,3,3,3,3,3,1,2,2,0,0,1,2,
        /* 32..47 */ 3,3,4,2,2,4,1,0,1,2,0,0,0,2,2,2,
        /* 48..63 */ 5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        /* 64..79 */ 1,1,1,2,2,2,2,2,2,2,2,0,3,2,2,2,
        /* 80..96 */ 4,5,2,2,2,2,2,1,4,3,4,2,2,5,3,3,2,
    };
    const size_t ndw = max_len / 4u;
    if (ndw < 2) return max_len;
    uint32_t ver = 0;
    std::memcpy(&ver, data, 4);
    const uint32_t major = (ver >> 8) & 0xFFu;
    const uint32_t minor = ver & 0xFFu;
    size_t i = 1;
    while (i < ndw) {
        uint32_t tok = 0;
        std::memcpy(&tok, data + i * 4u, 4);
        const uint32_t op = tok & 0xFFFFu;
        if (op == 0xFFFFu) return (i + 1u) * 4u;
        if (op == 0xFFFEu) { i += 1u + ((tok & 0x7FFF0000u) >> 16); continue; }
        if (op == 0xFFFDu) { ++i; continue; }
        uint32_t ln = (major >= 2) ? ((tok >> 24) & 0xFu) : ((op < 97u) ? kOpLen1x[op] : 0u);
        if (major == 1 && minor == 4 && (op == 64 || op == 66)) ++ln;
        i += 1u + ln;
    }
    return max_len;
}

int32_t FxRuntime::rs_of(uint32_t op) {
    /* Exact fx_2_0 render-state table from d3dx_effect.c (fixes op 89->186, op 102->209). */
    static const int16_t k_rs_map[103] = {
        7, 8, 9, 14, 15, 16, 19, 20,
        22, 23, 24, 25, 26, 27, 28, 29,
        34, 35, 36, 37, 38, 48, 52, 53,
        54, 55, 56, 57, 58, 59, 60, 128,
        129, 130, 131, 132, 133, 134, 135, 198,
        199, 200, 201, 202, 203, 204, 205, 136,
        137, 139, 140, 141, 142, 143, 145, 146,
        147, 148, 151, 152, 154, 155, 166, 156,
        157, 158, 159, 160, 161, 162, 163, 165,
        167, 168, 170, 171, 172, 173, 174, 175,
        176, 178, 179, 180, 181, 182, 183, 184,
        185, 186, 187, 188, 189, 190, 191, 192,
        193, 194, 195, 206, 207, 208, 209
    };
    return (op < 103u) ? static_cast<int32_t>(k_rs_map[op]) : -1;
}

static bool ci_contains(const char* s, const char* sub) {
    if (!s || !sub || !*sub) return false;
    for (; *s; ++s) {
        const char* a = s;
        const char* b = sub;
        while (*a && *b) {
            char ca = (*a >= 'A' && *a <= 'Z') ? char(*a + 32) : *a;
            char cb = (*b >= 'A' && *b <= 'Z') ? char(*b + 32) : *b;
            if (ca != cb) break;
            ++a; ++b;
        }
        if (!*b) return true;
    }
    return false;
}

static std::string read_fx_str(const uint8_t* buf, size_t len, uint32_t off, bool& ok) {
    if (off == 0) return {};
    const size_t o = 8u + off;
    const uint32_t n = rd_u32(buf, len, o, ok);
    if (!ok || n > 4096 || o + 4u + n > len) { ok = false; return {}; }
    const char* s = reinterpret_cast<const char*>(buf + o + 4u);
    size_t sl = strnlen(s, n);
    return std::string(s, sl);
}

static int32_t pres_inputs(uint32_t op) {
    switch (op >> 8) {
    case 0x1: return 1;
    case 0x2: case 0xA: return 2;
    case 0x3: return 3;
    case 0x5: return (op == 0x502) ? 1 : 2;
    case 0xD: return (op == 0xD00) ? 6 : 8;
    default:  return -1;
    }
}

static float pres_op(uint32_t op, const float a[3]) {
    switch (op) {
    case 0x100: return a[0];
    case 0x101: return -a[0];
    case 0x103: return (a[0] == 0.0f) ? 0.0f : (1.0f / a[0]);
    case 0x104: return a[0] - std::floor(a[0]);
    case 0x105: return std::exp2(a[0]);
    case 0x106: return (a[0] == 0.0f) ? -3.4028234e38f : std::log2(std::fabs(a[0]));
    case 0x107: return (a[0] == 0.0f) ? 0.0f : (1.0f / std::sqrt(std::fabs(a[0])));
    case 0x108: return std::sin(a[0]);
    case 0x109: return std::cos(a[0]);
    case 0x10A: return std::asin(a[0]);
    case 0x10B: return std::acos(a[0]);
    case 0x10C: return std::atan(a[0]);
    case 0x200: case 0xA00: return (a[0] < a[1]) ? a[0] : a[1];
    case 0x201: case 0xA01: return (a[0] > a[1]) ? a[0] : a[1];
    case 0x202: case 0xA02: return (a[0] < a[1]) ? 1.0f : 0.0f;
    case 0x203: case 0xA03: return (a[0] >= a[1]) ? 1.0f : 0.0f;
    case 0x204: case 0xA04: return a[0] + a[1];
    case 0x205: case 0xA05: return a[0] * a[1];
    case 0x206: case 0xA06: return std::atan2(a[0], a[1]);
    case 0x208: case 0xA08: return (a[1] == 0.0f) ? 0.0f : (a[0] / a[1]);
    case 0x300: return (a[0] >= 0.0f) ? a[1] : a[2];
    case 0x301: return (a[0] != 0.0f) ? a[1] : a[2];
    default:    return 0.0f;
    }
}

void FxRuntime::destroy_all() {
    for (auto& fx : effects_) {
        for (auto* pv : fx.owned_pvs) delete pv;
        for (auto* ts : fx.owned_tss) delete ts;
    }
    effects_.clear();
}

int32_t FxRuntime::create_effect(const char* label,
                                 const uint8_t* d,
                                 uint32_t len,
                                 uint32_t pool_id,
                                 const ResourceManager* res,
                                 HandleAllocFn h_alloc,
                                 void* h_ctx) {
    if (!d || len < 16 || effects_.size() >= kMaxEffects) return -1;
    bool ok = true;
    if (rd_u32(d, len, 0, ok) != kFxMagic || !ok) return -1;

    Effect fx{};
    fx.name = label ? label : "";
    fx.pool_id = pool_id;
    size_t cur = 8u + rd_u32(d, len, 4, ok);
    auto rd = [&]() { uint32_t v = rd_u32(d, len, cur, ok); cur += 4u; return v; };
    auto skip_aligned = [&](uint32_t n) {
        size_t end = cur + ((size_t(n) + 3u) & ~size_t(3u));
        if (end > len) { ok = false; return false; }
        cur = end;
        return true;
    };

    auto read_state_at = [&](size_t o, StateEntry& s) {
        s.op = rd_u32(d, len, o, ok);
        s.index = rd_u32(d, len, o + 4, ok);
        const uint32_t td_off = rd_u32(d, len, o + 8, ok);
        s.type = rd_u32(d, len, 8u + td_off, ok);
        s.cls  = rd_u32(d, len, 8u + td_off + 4u, ok);
        const uint32_t voff = rd_u32(d, len, o + 12, ok);
        s.val = rd_u32(d, len, 8u + voff, ok);
        s.kind = 0;
        s.ref = -1;
        s.shader_idx = -1;
    };

    const uint32_t nparams = rd();
    const uint32_t ntechs  = rd();
    (void)rd(); (void)rd();
    if (!ok || nparams > 1024 || ntechs > 256) return -1;

    auto read_annotations = [&](uint32_t nann, uint32_t& out_begin, uint32_t& out_count) {
        out_begin = static_cast<uint32_t>(fx.anns.size());
        out_count = 0;
        if (nann > 256u) { ok = false; return; }
        for (uint32_t a = 0; a < nann && ok; ++a) {
            const uint32_t toff = rd();
            const uint32_t voff = rd();
            if (!ok) break;
            Annotation ann{};
            const size_t o = 8u + toff;
            ann.type = rd_u32(d, len, o, ok);
            ann.cls  = rd_u32(d, len, o + 4u, ok);
            ann.name = read_fx_str(d, len, rd_u32(d, len, o + 8u, ok), ok);
            ann.elements = rd_u32(d, len, o + 16u, ok);
            if (ann.type == 4u) {
                const uint32_t so = rd_u32(d, len, 8u + voff, ok);
                ann.str_val = read_fx_str(d, len, so, ok);
            } else if (ann.cls <= 3u) {
                ann.cols = rd_u32(d, len, o + 20u, ok);
                ann.rows = rd_u32(d, len, o + 24u, ok);
                const uint32_t per = ann.rows * ann.cols;
                const uint32_t ne = ann.elements ? ann.elements : 1u;
                if (!per || per > 16u || ne > 256u) { ok = false; break; }
                ann.n = per * ne;
                ann.val.resize(ann.n, 0u);
                for (uint32_t k = 0; k < ann.n && ok; ++k) {
                    ann.val[k] = rd_u32(d, len, 8u + voff + 4u * k, ok);
                }
            }
            fx.anns.push_back(std::move(ann));
            ++out_count;
        }
    };

    fx.params.resize(nparams);
    for (uint32_t i = 0; i < nparams && ok; ++i) {
        auto& p = fx.params[i];
        const uint32_t toff = rd();
        const uint32_t voff = rd();
        p.flags = rd();
        const uint32_t nann = rd();
        const size_t o = 8u + toff;
        p.type = rd_u32(d, len, o, ok);
        p.cls  = rd_u32(d, len, o + 4, ok);
        p.name = read_fx_str(d, len, rd_u32(d, len, o + 8, ok), ok);
        p.sem  = read_fx_str(d, len, rd_u32(d, len, o + 12, ok), ok);
        p.is_shadow = ci_contains(p.name.c_str(), "SHADOW");
        p.elements = rd_u32(d, len, o + 16, ok);
        if (p.cls <= 3) {
            p.cols = rd_u32(d, len, o + 20, ok);
            p.rows = rd_u32(d, len, o + 24, ok);
        }
        p.is_blur = (strcasecmp(p.name.c_str(), "cvBlurParams") == 0);
        p.is_colmajor_mat4 = (p.type == 3 && p.cls == 2 && p.rows == 4 && p.cols == 4);

        auto* pv = new ParamVal();
        auto* ts = new TexSlot();
        fx.owned_pvs.push_back(pv);
        fx.owned_tss.push_back(ts);
        p.pv = pv;
        p.ts = ts;

        if (p.cls <= 3) {
            const uint32_t per = p.rows * p.cols;
            const uint32_t ne = p.elements ? p.elements : 1u;
            if (!per || per > 16 || ne > 4096) { ok = false; break; }
            p.n = per * ne;
            pv->val.resize(p.n, 0u);
            for (uint32_t k = 0; k < p.n && ok; ++k) {
                pv->val[k] = rd_u32(d, len, 8u + voff + 4u * k, ok);
            }
            if (p.is_colmajor_mat4 && ok) {
                for (uint32_t e = 0; e < ne; ++e) {
                    uint32_t* m = pv->val.data() + e * 16u;
                    uint32_t t[16];
                    for (uint32_t r = 0; r < 4; ++r)
                        for (uint32_t c = 0; c < 4; ++c)
                            t[c * 4u + r] = m[r * 4u + c];
                    std::memcpy(m, t, 64u);
                }
            }
        } else if (p.cls == 4 && p.type >= 10 && p.type <= 14) {
            const size_t so = 8u + voff;
            const uint32_t ns = rd_u32(d, len, so, ok);
            if (ns > 64) { ok = false; break; }
            p.states.resize(ns);
            for (uint32_t s = 0; s < ns && ok; ++s) {
                read_state_at(so + 4u + 16u * s, p.states[s]);
            }
        }
        read_annotations(nann, p.ann_begin, p.ann_count);
    }

    fx.techs.resize(ntechs);
    for (uint32_t ti = 0; ti < ntechs && ok; ++ti) {
        auto& t = fx.techs[ti];
        const uint32_t nameo = rd();
        const uint32_t tann = rd();
        const uint32_t npasses = rd();
        t.name = read_fx_str(d, len, nameo, ok);
        t.is_blur_tech = (strcasecmp(t.name.c_str(), "motionblur") == 0 ||
                          strcasecmp(t.name.c_str(), "DownScale2x2ForMotionBlur") == 0);
        read_annotations(tann, t.ann_begin, t.ann_count);
        if (npasses > 64) { ok = false; break; }
        t.passes.resize(npasses);
        for (uint32_t pi = 0; pi < npasses && ok; ++pi) {
            auto& ps = t.passes[pi];
            const uint32_t pnameo = rd();
            const uint32_t pann = rd();
            const uint32_t ns = rd();
            ps.name = read_fx_str(d, len, pnameo, ok);
            read_annotations(pann, ps.ann_begin, ps.ann_count);
            if (ns > 256 || cur + 16ull * ns > len) { ok = false; break; }
            ps.states.resize(ns);
            for (uint32_t s = 0; s < ns; ++s) read_state_at(cur + 16u * s, ps.states[s]);
            cur += 16u * ns;
        }
    }
    if (!ok) return -1;

    const uint32_t nsmall = rd();
    const uint32_t nres = rd();
    for (uint32_t i = 0; i < nsmall && ok; ++i) { (void)rd(); skip_aligned(rd()); }

    auto parse_ctab = [&](const uint8_t* t, uint32_t tsz, std::vector<ConstBind>& out_c,
                          std::vector<ConstBind>& out_s) {
        if (tsz < 20) return;
        bool cok = true;
        const uint32_t cnt = rd_u32(t, tsz, 12, cok);
        const uint32_t info = rd_u32(t, tsz, 16, cok);
        if (!cok || cnt > 256 || info + 20ull * cnt > tsz) return;
        for (uint32_t k = 0; k < cnt; ++k) {
            const uint8_t* ci = t + info + 20u * k;
            uint32_t nameo = 0, typeo = 0;
            ConstBind cb{};
            std::memcpy(&nameo, ci, 4);
            std::memcpy(&cb.regset, ci + 4, 2);
            std::memcpy(&cb.reg, ci + 6, 2);
            std::memcpy(&cb.count, ci + 8, 2);
            std::memcpy(&typeo, ci + 12, 4);
            uint32_t defo = 0;
            std::memcpy(&defo, ci + 16, 4);
            if (nameo >= tsz || typeo + 12u > tsz) continue;
            std::memcpy(&cb.cls, t + typeo, 2);
            std::snprintf(cb.name, sizeof(cb.name), "%.*s",
                          int(tsz - nameo), reinterpret_cast<const char*>(t + nameo));
            cb.is_uv_scale = (std::strcmp(cb.name, "cfScaleUVs") == 0) ? 1u : 0u;
            for (size_t q = 0; q < fx.params.size(); ++q) {
                if (fx.params[q].name == cb.name) { cb.param_idx = static_cast<int32_t>(q); break; }
            }
            if (cb.regset == 2 && cb.param_idx < 0 && defo != 0u && defo + 4u <= tsz) {
                const uint32_t nbytes = std::min<uint32_t>(16u, tsz - defo);
                std::memcpy(cb.def_val, t + defo, nbytes);
                cb.has_default = 1u;
            }
            if (cb.regset == 2) out_c.push_back(cb);
            else if (cb.regset == 3) out_s.push_back(cb);
        }
    };

    for (uint32_t i = 0; i < nres && ok; ++i) {
        const uint32_t ti = rd();
        const uint32_t idx = rd();
        const uint32_t el = rd();
        const uint32_t si = rd();
        const uint32_t usage = rd();
        const uint32_t n = rd();
        const size_t at = cur;
        (void)el;
        if (!ok || !skip_aligned(n)) return -1;

        StateEntry* st = nullptr;
        Pass* ps = nullptr;
        if (ti == 0xFFFFFFFFu) {
            if (idx < fx.params.size() && si < fx.params[idx].states.size()) st = &fx.params[idx].states[si];
        } else if (ti < fx.techs.size() && idx < fx.techs[ti].passes.size() &&
                   si < fx.techs[ti].passes[idx].states.size()) {
            ps = &fx.techs[ti].passes[idx];
            st = &ps->states[si];
        }
        if (!st) continue;
        const uint32_t first = (n >= 4) ? rd_u32(d, len, at, ok) : 0u;
        if (usage == 1) {
            st->kind = 3;
            const size_t sl = strnlen(reinterpret_cast<const char*>(d + at), n);
            for (size_t q = 0; q < fx.params.size(); ++q) {
                if (fx.params[q].name.size() == sl &&
                    std::memcmp(fx.params[q].name.data(), d + at, sl) == 0) {
                    st->ref = static_cast<int32_t>(q);
                    break;
                }
            }
        } else if (usage == 0 && ((first >> 16) == 0xFFFEu || (first >> 16) == 0xFFFFu) && ps) {
            Shader sh{};
            sh.is_ps = ((first >> 16) == 0xFFFFu);
            const size_t trim_sz = trim_dxso_len(d + at, n);
            sha1_prefix8(d + at, trim_sz, sh.sha1_p8);
            if (res) {
                sh.shader_id = res->lookup_shader_id_by_sha1(sh.sha1_p8);
            }
            /* Parse CTAB + PRES */
            const uint8_t* b = d + at;
            const uint32_t ndw = n / 4u;
            for (uint32_t k = 1; k < ndw;) {
                uint32_t tok = 0;
                std::memcpy(&tok, b + 4u * k, 4);
                if ((tok & 0xFFFFu) != 0xFFFEu) break;
                const uint32_t ln = tok >> 16;
                if (!ln || k + 1u + ln > ndw) break;
                uint32_t cid = 0;
                std::memcpy(&cid, b + 4u * (k + 1u), 4);
                const uint8_t* body = b + 4u * (k + 2u);
                const uint32_t bsz = (ln - 1u) * 4u;
                if (cid == 0x42415443u) {
                    parse_ctab(body, bsz, sh.consts, sh.samplers);
                } else if (cid == 0x53455250u && ln > 1) {
                    sh.has_pres = true;
                    const uint32_t pndw = ln - 1u;
                    for (uint32_t pi = 1; pi < pndw;) {
                        uint32_t ptok = 0;
                        std::memcpy(&ptok, body + 4u * pi, 4);
                        if (ptok == 0x0000FFFFu || (ptok & 0xFFFFu) != 0xFFFEu) break;
                        const uint32_t pln = ptok >> 16;
                        if (!pln || pi + 1u + pln > pndw) break;
                        uint32_t pid = 0;
                        std::memcpy(&pid, body + 4u * (pi + 1u), 4);
                        const uint8_t* pb = body + 4u * (pi + 2u);
                        const uint32_t pbdw = pln - 1u;
                        if (pid == 0x42415443u) {
                            std::vector<ConstBind> dummy_s;
                            parse_ctab(pb, pbdw * 4u, sh.pres.inputs, dummy_s);
                            sh.pres.cache_in_ver.resize(sh.pres.inputs.size(), 0u);
                        } else if (pid == 0x54494C43u && pbdw >= 1) {
                            uint32_t cnt = 0;
                            std::memcpy(&cnt, pb, 4);
                            if (cnt && 1u + 2ull * cnt <= pbdw) {
                                sh.pres.literals.resize(cnt);
                                for (uint32_t li = 0; li < cnt; ++li) {
                                    double dv = 0.0;
                                    std::memcpy(&dv, pb + 4u + 8u * li, 8);
                                    sh.pres.literals[li] = static_cast<float>(dv);
                                }
                            }
                        } else if (pid == 0x434C5846u && pbdw >= 1) {
                            uint32_t cnt = 0;
                            std::memcpy(&cnt, pb, 4);
                            sh.pres.nins = static_cast<int32_t>(cnt);
                            sh.pres.code.resize(pbdw - 1u);
                            std::memcpy(sh.pres.code.data(), pb + 4u, (pbdw - 1u) * 4u);
                        }
                        pi += 1u + pln;
                    }
                }
                k += 1u + ln;
            }
            const int32_t sidx = static_cast<int32_t>(fx.shaders.size());
            fx.shaders.push_back(std::move(sh));
            st->kind = 1;
            st->shader_idx = sidx;
            if (fx.shaders[sidx].is_ps) ps->ps_idx = sidx;
            else ps->vs_idx = sidx;
        } else if (usage == 0 && first == 0x46580200u && n >= 16) {
            /* Single-mov FXLC parameter expression (e.g. CullMode = (Cull_Mode)) */
            int32_t ref_p = -1;
            bool single_mov = false, has_lits = false;
            const size_t nw = n / 4u;
            bool eok = true;
            for (size_t k = 1; k < nw;) {
                const uint32_t tok = rd_u32(d, len, at + 4u * k, eok);
                if (!eok || (tok & 0xFFFFu) != 0xFFFEu) break;
                const uint32_t ln = tok >> 16;
                if (!ln || k + 1u + ln > nw) break;
                const uint32_t cid = rd_u32(d, len, at + 4u * (k + 1u), eok);
                const size_t body = at + 4u * (k + 2u);
                if (cid == 0x42415443u && ln >= 8) {
                    const uint32_t cnt = rd_u32(d, len, body + 12, eok);
                    const uint32_t info = rd_u32(d, len, body + 16, eok);
                    if (cnt == 1 && info + 20u <= (ln - 1u) * 4u) {
                        const uint32_t no = rd_u32(d, len, body + info, eok);
                        if (no < (ln - 1u) * 4u) {
                            const char* nm = reinterpret_cast<const char*>(d + body + no);
                            const size_t maxlen = (ln - 1u) * 4u - no;
                            for (size_t q = 0; q < fx.params.size(); ++q) {
                                if (fx.params[q].name.size() <= maxlen &&
                                    std::strncmp(fx.params[q].name.c_str(), nm, maxlen) == 0) {
                                    ref_p = static_cast<int32_t>(q);
                                    break;
                                }
                            }
                        }
                    }
                } else if (cid == 0x434C5846u && ln >= 7) {
                    single_mov = (rd_u32(d, len, body, eok) == 1u) &&
                                 (((rd_u32(d, len, body + 4u, eok) >> 20) & 0x7FFu) == 0x100u) &&
                                 (rd_u32(d, len, body + 8u, eok) == 1u) &&
                                 (rd_u32(d, len, body + 12u, eok) == 0u) &&
                                 (rd_u32(d, len, body + 16u, eok) == 2u);
                } else if (cid == 0x54494C43u && ln >= 2) {
                    has_lits = (rd_u32(d, len, body, eok) != 0u);
                }
                k += 1u + ln;
            }
            if (single_mov && !has_lits && ref_p >= 0 && fx.params[size_t(ref_p)].pv &&
                !fx.params[size_t(ref_p)].pv->val.empty()) {
                st->kind = 4;
                st->ref = ref_p;
            } else {
                st->kind = 2;
            }
        }
    }

    /* Bind shared pool parameters across already-created effects */
    if (pool_id != 0) {
        for (auto& p : fx.params) {
            if ((p.flags & 1u) == 0 || p.name.empty()) continue;
            for (auto& of : effects_) {
                if (of.pool_id != pool_id) continue;
                for (auto& op : of.params) {
                    if ((op.flags & 1u) == 0 || op.name != p.name) continue;
                    if (p.cls <= 3 && op.cls == p.cls && op.type == p.type && op.n == p.n) {
                        p.pv = op.pv;
                        p.is_shared = true;
                        op.is_shared = true;
                        goto matched;
                    } else if (p.cls == 4 && op.cls == 4) {
                        p.ts = op.ts;
                        p.is_shared = true;
                        op.is_shared = true;
                        goto matched;
                    }
                }
            }
        matched:
            continue;
        }
    }

    if (fx.name == "IDI_WORLD_FX" || fx.name == "IDI_ROAD_FX" ||
        fx.name == "IDI_WORLDNORMALMAP_FX" || fx.name == "IDI_WORLDBAKEDLIGHTING_FX" ||
        fx.name == "IDI_ROADLIGHTMAP_FX" || fx.name == "IDI_WORLDENVIROMAP_FX") {
        std::string shbuf;
        for (size_t i = 0; i < fx.params.size(); ++i) {
            const auto& p = fx.params[i];
            if (p.name == "cmWorldMat" || p.name == "cmWorldMatTranspose" ||
                p.name == "cmWorldView" || p.name == "cmWorldViewProj" ||
                p.name == "cmShadowMapWVP" || p.name == "cmShadowMapBiasMatrix" ||
                p.name == "cvLocalEyePos" || p.name == "cvLocalLightVec" ||
                p.name == "cvShadowParams0" || p.name == "cvShadowMapParams" ||
                p.name == "kCompressCoeff") {
                char tb[128];
                std::snprintf(tb, sizeof(tb), " %s(f=%x,sh=%d,c=%u)", p.name.c_str(), p.flags, p.is_shared ? 1 : 0, p.cls);
                shbuf += tb;
            }
        }
        __android_log_print(ANDROID_LOG_INFO, "NFSPS_ON", "ps_vk_fx_shared: %s pool=0x%x%s",
                            fx.name.c_str(), pool_id, shbuf.c_str());
    }

    /* Pre-compile pass render-state lists using complete rs_of(0..102) and detect PixelShader = NULL */
    const int32_t out_idx = static_cast<int32_t>(effects_.size());
    for (uint32_t ti = 0; ti < fx.techs.size(); ++ti) {
        auto& t = fx.techs[ti];
        if (h_alloc) t.handle = h_alloc(h_ctx, 2u, uint32_t(out_idx), ti);
        for (uint32_t pi = 0; pi < t.passes.size(); ++pi) {
            auto& ps = t.passes[pi];
            if (h_alloc) ps.handle = h_alloc(h_ctx, 3u, uint32_t(out_idx), (ti << 16) | (pi & 0xFFFFu));
            for (const auto& s : ps.states) {
                if (s.kind == 0 && s.op < 103u) {
                    int32_t d3drs = rs_of(s.op);
                    if (d3drs >= 0) ps.comp_rs.push_back({uint16_t(d3drs), 0, s.val, -1});
                } else if (s.kind == 4 && s.ref >= 0 && s.op < 103u) {
                    int32_t d3drs = rs_of(s.op);
                    if (d3drs >= 0) ps.comp_rs.push_back({uint16_t(d3drs), 1, 0, s.ref});
                } else if (s.kind == 0 && s.op == 147u && s.val == 0u) {
                    ps.has_ps_null = true;
                }
            }
        }
    }
    if (h_alloc) {
        for (uint32_t i = 0; i < fx.params.size(); ++i) {
            fx.params[i].handle = h_alloc(h_ctx, 1u, uint32_t(out_idx), i);
        }
        for (uint32_t i = 0; i < fx.anns.size(); ++i) {
            fx.anns[i].handle = h_alloc(h_ctx, 4u, uint32_t(out_idx), i);
        }
    }

    effects_.push_back(std::move(fx));
    return out_idx;
}

int32_t FxRuntime::find_param(int32_t fx_idx, const char* name) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !name) return -1;
    const auto& ps = effects_[size_t(fx_idx)].params;
    for (size_t i = 0; i < ps.size(); ++i) {
        if (ps[i].name == name) return static_cast<int32_t>(i);
    }
    return -1;
}

int32_t FxRuntime::find_tech(int32_t fx_idx, const char* name) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !name) return -1;
    const auto& ts = effects_[size_t(fx_idx)].techs;
    for (size_t i = 0; i < ts.size(); ++i) {
        if (ts[i].name == name) return static_cast<int32_t>(i);
    }
    return -1;
}

int32_t FxRuntime::set_matrix4(int32_t fx_idx, uint32_t pid, const uint32_t* mat16_row) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !mat16_row) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.size() < 16 || (p.is_blur && !motion_blur_enabled_)) return 0;
    uint32_t tmp[16];
    for (uint32_t r = 0; r < 4; ++r)
        for (uint32_t c = 0; c < 4; ++c)
            tmp[c * 4u + r] = mat16_row[r * 4u + c];
    if (std::memcmp(p.pv->val.data(), tmp, 64u) == 0) return 1;
    std::memcpy(p.pv->val.data(), tmp, 64u);
    ++p.pv->ver;
    return 1;
}

#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif

int32_t FxRuntime::set_matrix4_colmajor(int32_t fx_idx, uint32_t pid, const uint32_t* mat16_col) {
    if (__builtin_expect(fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !mat16_col, 0)) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (__builtin_expect(pid >= fx.params.size(), 0)) return 0;
    auto& p = fx.params[pid];
    if (__builtin_expect(!p.pv || p.pv->val.size() < 16 || (p.is_blur && !motion_blur_enabled_), 0)) return 0;
    uint32_t* dst = p.pv->val.data();
#if defined(__aarch64__) && defined(__ARM_NEON)
    uint32x4_t sv0 = vld1q_u32(mat16_col);
    uint32x4_t sv1 = vld1q_u32(mat16_col + 4);
    uint32x4_t sv2 = vld1q_u32(mat16_col + 8);
    uint32x4_t sv3 = vld1q_u32(mat16_col + 12);
    uint32x4_t df = veorq_u32(vld1q_u32(dst), sv0);
    df = vorrq_u32(df, veorq_u32(vld1q_u32(dst + 4), sv1));
    df = vorrq_u32(df, veorq_u32(vld1q_u32(dst + 8), sv2));
    df = vorrq_u32(df, veorq_u32(vld1q_u32(dst + 12), sv3));
    uint64x2_t d64 = vreinterpretq_u64_u32(df);
    if ((vgetq_lane_u64(d64, 0) | vgetq_lane_u64(d64, 1)) == 0ull) return 1;
    vst1q_u32(dst, sv0); vst1q_u32(dst + 4, sv1);
    vst1q_u32(dst + 8, sv2); vst1q_u32(dst + 12, sv3);
#else
    if (std::memcmp(dst, mat16_col, 64u) == 0) return 1;
    std::memcpy(dst, mat16_col, 64u);
#endif
    ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_matrices_colmajor(int32_t fx_idx, uint32_t pid, const uint32_t* src, uint32_t count) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !src || !count) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || (p.is_blur && !motion_blur_enabled_)) return 0;
    const size_t bytes = std::min<size_t>(size_t(count) * 64u, p.pv->val.size() * 4u);
    if (bytes == 0) return 0;
    if (fix_allz_bone_ && count >= 2u &&
        (p.name.find("Blend") != std::string::npos || p.name.find("blend") != std::string::npos ||
         p.name.find("Bone") != std::string::npos)) {
        const uint32_t nmats = static_cast<uint32_t>(bytes / 64u);
        std::vector<float> tmp(bytes / 4u);
        std::memcpy(tmp.data(), src, bytes);
        bool touched = false;
        for (uint32_t bi = 0; bi < nmats; ++bi) {
            float* m = tmp.data() + size_t(bi) * 16u;
            if (m[0] == 0.f && m[1] == 0.f && m[2] == 0.f &&
                m[4] == 0.f && m[5] == 0.f && m[6] == 0.f &&
                m[8] == 0.f && m[9] == 0.f && m[10] == 0.f) {
                m[0] = 1.f; m[5] = 1.f; m[10] = 1.f;
                if (m[12] == 0.f && m[13] == 0.f && m[14] == 0.f && m[15] == 0.f) m[15] = 1.f;
                touched = true;
            }
        }
        if (touched) {
            if (std::memcmp(p.pv->val.data(), tmp.data(), bytes) == 0) return 1;
            std::memcpy(p.pv->val.data(), tmp.data(), bytes);
            ++p.pv->ver;
            return 1;
        }
    }
    if (std::memcmp(p.pv->val.data(), src, bytes) == 0) return 1;
    std::memcpy(p.pv->val.data(), src, bytes);
    ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_vec4(int32_t fx_idx, uint32_t pid, const uint32_t* v4) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !v4) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.size() < 4 || (p.is_blur && !motion_blur_enabled_)) return 0;
    if (std::memcmp(p.pv->val.data(), v4, 16u) == 0) return 1;
    std::memcpy(p.pv->val.data(), v4, 16u);
    ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_float(int32_t fx_idx, uint32_t pid, uint32_t fbits) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.empty() || (p.is_blur && !motion_blur_enabled_)) return 0;
    if (p.pv->val[0] == fbits) return 1;
    p.pv->val[0] = fbits;
    ++p.pv->ver;
    return 1;
}

static uint32_t conv_scalar_bits(uint32_t raw, uint32_t dst_type, int src_kind /*1=bool,2=int,3=float*/) {
    if (dst_type == uint32_t(src_kind)) return raw;
    float fv = 0.0f;
    if (src_kind == 1) fv = raw ? 1.0f : 0.0f;
    else if (src_kind == 2) fv = float(int32_t(raw));
    else std::memcpy(&fv, &raw, 4);
    if (dst_type == 1u) return (fv != 0.0f) ? 1u : 0u;
    if (dst_type == 2u) return uint32_t(int32_t(fv));
    uint32_t u = 0;
    std::memcpy(&u, &fv, 4);
    return u;
}

int32_t FxRuntime::set_scalar_array(int32_t fx_idx, uint32_t pid, int kind, const uint32_t* src, uint32_t count) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !src || !count) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.empty() || (p.is_blur && !motion_blur_enabled_)) return 0;
    const uint32_t n = std::min<uint32_t>(count, uint32_t(p.pv->val.size()));
    bool ch = false;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t v = conv_scalar_bits(src[i], p.type, kind);
        if (p.pv->val[i] != v) { p.pv->val[i] = v; ch = true; }
    }
    if (ch) ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_vector_array(int32_t fx_idx, uint32_t pid, const uint32_t* src, uint32_t count) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !src || !count) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.empty() || (p.is_blur && !motion_blur_enabled_)) return 0;
    const uint32_t per = p.rows * p.cols;
    if (per == 0) return 0;
    const uint32_t max_e = uint32_t(p.pv->val.size()) / per;
    const uint32_t cnt = std::min(count, max_e);
    const uint32_t comps = std::min(per, 4u);
    bool ch = false;
    for (uint32_t e = 0; e < cnt; ++e) {
        for (uint32_t q = 0; q < comps; ++q) {
            const uint32_t v = conv_scalar_bits(src[e * 4u + q], p.type, 3);
            const size_t di = size_t(e) * per + q;
            if (p.pv->val[di] != v) { p.pv->val[di] = v; ch = true; }
        }
    }
    if (ch) ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_matrix_generic(int32_t fx_idx, uint32_t pid, const uint8_t* guest_mem, uint32_t guest_va,
                                      uint32_t guest_limit, uint32_t count, bool transpose, bool ptr_array) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !guest_mem || !guest_va || !count) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.empty() || (p.is_blur && !motion_blur_enabled_)) return 0;
    const uint32_t per = p.rows * p.cols;
    if (per == 0) return 0;
    const uint32_t max_e = uint32_t(p.pv->val.size()) / per;
    const uint32_t cnt = std::min(count, max_e);
    const bool col_stored = p.is_colmajor_mat4;
    const bool bone_fix = fix_allz_bone_ && cnt >= 2u &&
                          (p.name.find("Blend") != std::string::npos ||
                           p.name.find("blend") != std::string::npos ||
                           p.name.find("Bone") != std::string::npos);
    bool ch = false;
    for (uint32_t e = 0; e < cnt; ++e) {
        uint32_t mp = guest_va + e * 64u;
        if (ptr_array) {
            const uint32_t pp = guest_va + e * 4u;
            if (pp + 4u > guest_limit) break;
            std::memcpy(&mp, guest_mem + pp, 4);
        }
        if (!mp || mp + 64u > guest_limit) break;
        const uint32_t* src = reinterpret_cast<const uint32_t*>(guest_mem + mp);
        float mat[16];
        for (uint32_t row = 0; row < 4u; ++row) {
            for (uint32_t col = 0; col < 4u; ++col) {
                const uint32_t si = transpose ? (col * 4u + row) : (row * 4u + col);
                std::memcpy(&mat[row * 4u + col], &src[si], 4);
            }
        }
        if (bone_fix &&
            mat[0] == 0.f && mat[1] == 0.f && mat[2] == 0.f &&
            mat[4] == 0.f && mat[5] == 0.f && mat[6] == 0.f &&
            mat[8] == 0.f && mat[9] == 0.f && mat[10] == 0.f) {
            mat[0] = 1.f; mat[5] = 1.f; mat[10] = 1.f;
            if (mat[12] == 0.f && mat[13] == 0.f && mat[14] == 0.f && mat[15] == 0.f) mat[15] = 1.f;
        }
        for (uint32_t row = 0; row < p.rows && row < 4u; ++row) {
            for (uint32_t col = 0; col < p.cols && col < 4u; ++col) {
                uint32_t u = 0;
                std::memcpy(&u, &mat[row * 4u + col], 4);
                const size_t di = size_t(e) * per + (col_stored ? (col * 4u + row) : (row * p.cols + col));
                if (p.pv->val[di] != u) { p.pv->val[di] = u; ch = true; }
            }
        }
    }
    if (ch) ++p.pv->ver;
    return 1;
}

int32_t FxRuntime::set_texture(int32_t fx_idx, uint32_t pid, uint32_t tex_handle) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0;
    auto& p = fx.params[pid];
    if (!p.ts) return 0;
    p.ts->tex_handle = tex_handle;
    return 1;
}

int32_t FxRuntime::set_technique(int32_t fx_idx, uint32_t tech_idx) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (tech_idx >= fx.techs.size()) return 0;
    fx.cur_tech = static_cast<int32_t>(tech_idx);
    return 1;
}

int32_t FxRuntime::begin(int32_t fx_idx, uint32_t /*flags*/, uint32_t* out_passes) {
    /* Respects D3DXFX_DONOTSAVESTATE (flags=1) — NO global save/restore thrashing! */
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    fx.cur_pass = -1;
    uint32_t np = 0;
    if (!fx.techs.empty()) {
        const auto& t = fx.techs[size_t(fx.cur_tech)];
        np = (t.is_blur_tech && !motion_blur_enabled_) ? 0u : static_cast<uint32_t>(t.passes.size());
    }
    if (out_passes) *out_passes = np;
    return 1;
}

void FxRuntime::apply_rs_to_state(uint32_t rs, uint32_t val, NativeDrawState& out) {
    auto& pk = out.pipe_key;
    switch (rs) {
    case 7:   pk.z_enable = val ? 1 : 0; break;
    case 8:   pk.fill_mode = uint8_t(val); break;
    case 14:  pk.z_write_enable = val ? 1 : 0; break;
    case 15:  out.alpha_test_enable = val ? 1 : 0; break;
    case 19:  pk.src_blend = uint8_t(val); break;
    case 20:  pk.dst_blend = uint8_t(val); break;
    case 22:  pk.cull_mode = uint8_t(val); break;
    case 23:  pk.z_func = uint8_t(val); break;
    case 24:  out.alpha_ref = uint8_t(val & 0xFFu); break;
    case 25:  out.alpha_func = uint8_t(val & 0xFu); break;
    case 27:  pk.blend_enable = val ? 1 : 0; break;
    case 52:  pk.stencil_enable = val ? 1 : 0; break;
    case 53:  pk.stencil_fail = uint8_t(val); break;
    case 54:  pk.stencil_zfail = uint8_t(val); break;
    case 55:  pk.stencil_pass = uint8_t(val); break;
    case 56:  pk.stencil_func = uint8_t(val); break;
    case 57:  out.stencil_ref = val; break;
    case 58:  pk.stencil_mask = uint8_t(val); break;
    case 59:  pk.stencil_wmask = uint8_t(val); break;
    case 168: pk.color_write_mask = uint8_t(val & 0xFu); break;
    case 171: pk.blend_op = uint8_t(val); break;
    case 175: std::memcpy(&out.slope_scale_depth_bias, &val, sizeof(float)); break;
    case 185: pk.two_sided_stencil = val ? 1 : 0; break;
    case 186: pk.stencil_ccw_fail = uint8_t(val); break;
    case 187: pk.stencil_ccw_zfail = uint8_t(val); break;
    case 188: pk.stencil_ccw_pass = uint8_t(val); break;
    case 189: pk.stencil_ccw_func = uint8_t(val); break;
    case 190: pk.color_write_mask1 = uint8_t(val & 0xFu); break;
    case 193: out.blend_factor_argb = val; break;
    case 195: std::memcpy(&out.depth_bias, &val, sizeof(float)); break;
    case 206: pk.sep_alpha = val ? 1 : 0; break;
    case 207: pk.src_blend_alpha = uint8_t(val); break;
    case 208: pk.dst_blend_alpha = uint8_t(val); break;
    case 209: pk.blend_op_alpha = uint8_t(val); break;
    default:  return;
    }
    out.rs_dirty = true;
}

bool FxRuntime::run_preshader(Effect& fx, Shader& sh, NativeDrawState& out) {
    auto& pr = sh.pres;
    if (!sh.has_pres || pr.code.empty()) return true;

    bool hit = pr.cache_valid;
    for (size_t i = 0; hit && i < pr.inputs.size(); ++i) {
        const auto& cb = pr.inputs[i];
        if (cb.param_idx < 0 || size_t(cb.param_idx) >= fx.params.size()) continue;
        const auto* pv = fx.params[size_t(cb.param_idx)].pv;
        if (pv && pv->ver != pr.cache_in_ver[i]) hit = false;
    }
    float* dst_base = sh.is_ps ? out.ps_const : out.vs_const;
    uint64_t* dmask = sh.is_ps ? out.ps_dirty_mask : out.vs_dirty_mask;
    if (hit) {
        ++pres_hits_;
        uint32_t pmax = 0;
        const void** slot_pv = sh.is_ps ? out.ps_slot_pv : out.vs_slot_pv;
        for (const auto& rg : pr.cache_ranges) {
            std::memcpy(dst_base + rg.first * 4u, pr.cache_out + rg.first * 4u, size_t(rg.second) * 16u);
            for (uint32_t k = 0; k < rg.second; ++k) {
                slot_pv[rg.first + k] = nullptr;
                dmask[(rg.first + k) >> 6] |= (1ull << ((rg.first + k) & 63u));
            }
            pmax = std::max(pmax, uint32_t(rg.first) + uint32_t(rg.second));
        }
        if (sh.is_ps) out.ps_c_count = std::max(out.ps_c_count, pmax);
        else          out.vs_c_count = std::max(out.vs_c_count, pmax);
        return true;
    }

    ++pres_runs_;
    float r_in[256 * 4]{}, r_tmp[256 * 4]{}, r_out[256 * 4]{};
    uint64_t wmask[4]{};

    for (size_t i = 0; i < pr.inputs.size(); ++i) {
        const auto& cb = pr.inputs[i];
        if (cb.param_idx < 0 || size_t(cb.param_idx) >= fx.params.size()) continue;
        const auto& p = fx.params[size_t(cb.param_idx)];
        if (!p.pv || p.pv->val.empty()) continue;
        pr.cache_in_ver[i] = p.pv->ver;
        const size_t nbytes = std::min<size_t>(size_t(cb.count) * 16u, p.pv->val.size() * 4u);
        if (cb.reg < 256 && cb.reg + cb.count <= 256) {
            std::memcpy(r_in + cb.reg * 4u, p.pv->val.data(), nbytes);
        }
    }

    auto slot_ptr = [&](uint32_t tbl, uint32_t off) -> float* {
        static float zero = 0.0f;
        if (tbl == 1 && off < pr.literals.size()) return &pr.literals[off];
        if (tbl == 2 && off < 256 * 4) return &r_in[off];
        if (tbl == 4 && off < 256 * 4) {
            const uint32_t reg = off >> 2;
            wmask[reg >> 6] |= (1ull << (reg & 63u));
            return &r_out[off];
        }
        if (tbl == 7 && off < 256 * 4) return &r_tmp[off];
        zero = 0.0f;
        return &zero;
    };

    int pc = 0;
    const int ncode = static_cast<int>(pr.code.size());
    auto read_arg = [&](uint32_t& tbl, uint32_t& off) -> bool {
        if (pc + 3 > ncode) return false;
        int32_t idx = 0;
        if (pr.code[pc] == 1) {
            if (pc + 5 > ncode) return false;
            idx = static_cast<int32_t>(std::lrintf(*slot_ptr(pr.code[pc + 1], pr.code[pc + 2]))) * 4;
            pc += 2;
        }
        tbl = pr.code[pc + 1];
        off = pr.code[pc + 2] + uint32_t(idx);
        pc += 3;
        return true;
    };

    for (int ins = 0; ins < pr.nins && pc + 2 <= ncode; ++ins) {
        const uint32_t code = pr.code[pc];
        const uint32_t nargs = pr.code[pc + 1];
        const uint32_t op = (code & 0x7FF00000u) >> 20;
        const uint32_t ncomp = code & 0xFFFFu;
        const bool scalar = (code & 0x80000000u) != 0;
        const int32_t nin = pres_inputs(op);
        pc += 2;
        if (nin < 0 || nargs != uint32_t(nin) || nin > 8 || ncomp > 4) return false;
        uint32_t tb[9]{}, of[9]{};
        for (int a = 0; a <= nin; ++a) if (!read_arg(tb[a], of[a])) return false;

        if (op == 0x500) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < ncomp; ++k) {
                sum += *slot_ptr(tb[0], of[0] + (scalar ? 0 : k)) * *slot_ptr(tb[1], of[1] + k);
            }
            *slot_ptr(tb[nin], of[nin]) = sum;
        } else if (op == 0xD00 || op == 0xD01) {
            const int pairs = nin / 2;
            float sum = 0.0f;
            for (int q = 0; q < pairs; ++q) {
                sum += *slot_ptr(tb[q], of[q]) * *slot_ptr(tb[q + pairs], of[q + pairs]);
            }
            *slot_ptr(tb[nin], of[nin]) = sum;
        } else if (op == 0x502) {
            for (uint32_t k = 0; k < ncomp; ++k) *slot_ptr(tb[1], of[1] + k) = 0.0f;
        } else {
            float res[4]{};
            for (uint32_t k = 0; k < ncomp; ++k) {
                float a[3]{};
                for (int q = 0; q < nin; ++q) {
                    a[q] = *slot_ptr(tb[q], of[q] + ((scalar && q == 0) ? 0 : k));
                }
                res[k] = pres_op(op, a);
            }
            for (uint32_t k = 0; k < ncomp; ++k) *slot_ptr(tb[nin], of[nin] + k) = res[k];
        }
    }

    pr.cache_ranges.clear();
    for (int w = 0; w < 4; ++w) {
        uint64_t m = wmask[w];
        while (m) {
            const int s = __builtin_ctzll(m);
            int b = s;
            while (b < 64 && ((m >> b) & 1ull)) ++b;
            const uint64_t clr = (b - s == 64) ? ~0ull : (((1ull << (b - s)) - 1ull) << s);
            m &= ~clr;
            const uint16_t reg = uint16_t(w * 64 + s);
            const uint16_t cnt = uint16_t(b - s);
            std::memcpy(pr.cache_out + reg * 4u, r_out + reg * 4u, size_t(cnt) * 16u);
            std::memcpy(dst_base + reg * 4u, r_out + reg * 4u, size_t(cnt) * 16u);
            const void** slot_pv = sh.is_ps ? out.ps_slot_pv : out.vs_slot_pv;
            for (uint16_t k = 0; k < cnt; ++k) {
                slot_pv[reg + k] = nullptr;
                dmask[(reg + k) >> 6] |= (1ull << ((reg + k) & 63u));
            }
            pr.cache_ranges.push_back({reg, cnt});
            if (sh.is_ps) out.ps_c_count = std::max(out.ps_c_count, uint32_t(reg) + uint32_t(cnt));
            else          out.vs_c_count = std::max(out.vs_c_count, uint32_t(reg) + uint32_t(cnt));
        }
    }
    pr.cache_valid = true;
    return true;
}

void FxRuntime::upload_shader(Effect& fx, Shader& sh, NativeDrawState& out) {
    float* dst_base = sh.is_ps ? out.ps_const : out.vs_const;
    uint64_t* dmask = sh.is_ps ? out.ps_dirty_mask : out.vs_dirty_mask;
    const void** slot_pv = sh.is_ps ? out.ps_slot_pv : out.vs_slot_pv;
    uint32_t* slot_ver = sh.is_ps ? out.ps_slot_ver : out.vs_slot_ver;
    uint16_t* slot_base = sh.is_ps ? out.ps_slot_base : out.vs_slot_base;
    uint8_t* slot_tag = sh.is_ps ? out.ps_slot_tag : out.vs_slot_tag;
    uint32_t max_c = 0;
    if (sh.is_ps) out.pipe_key.ps_id = sh.shader_id;
    else          out.pipe_key.vs_id = sh.shader_id;
    if (sh.is_ps) { out.ps_id = sh.shader_id; out.ps_null_explicit = false; }
    else          out.vs_id = sh.shader_id;

    static const int uv_fix = []() {
        const char* e = std::getenv("PROSTREET_UVSCALE_FIX");
        return !(e && *e == '0');
    }();

    for (const auto& cb : sh.consts) {
        if (cb.reg >= 256) continue;
        if (cb.param_idx < 0) {
            if (cb.has_default) {
                const uint32_t r = cb.reg;
                if (slot_pv[r] != &cb || slot_ver[r] != 0xDEFA017Du || slot_base[r] != cb.reg || slot_tag[r] != 0u) {
                    std::memcpy(dst_base + r * 4u, cb.def_val, 16u);
                    slot_pv[r] = &cb;
                    slot_ver[r] = 0xDEFA017Du;
                    slot_base[r] = cb.reg;
                    slot_tag[r] = 0u;
                    dmask[r >> 6] |= (1ull << (r & 63u));
                }
                max_c = std::max(max_c, uint32_t(r) + 1u);
            }
            continue;
        }
        if (size_t(cb.param_idx) >= fx.params.size()) continue;
        const auto& p = fx.params[size_t(cb.param_idx)];
        if (!p.pv || p.pv->val.empty()) continue;
        const uint32_t cnt = std::min<uint32_t>(cb.count, 256u - cb.reg);
        const bool do_tr = (p.is_colmajor_mat4 && cb.cls == 2u /* D3DXPC_MATRIX_ROWS -> transpose back */);
        const uint8_t tag = uint8_t((cb.is_uv_scale && uv_fix ? 1u : 0u) | (do_tr ? 2u : 0u));
        const uint32_t pv_ver = p.pv->ver;
        bool up_to_date = true;
        for (uint32_t k = 0; k < cnt; ++k) {
            const uint32_t r = cb.reg + k;
            if (slot_pv[r] != p.pv || slot_ver[r] != pv_ver || slot_base[r] != cb.reg || slot_tag[r] != tag) {
                up_to_date = false;
                break;
            }
        }
        if (!up_to_date) {
            if (do_tr) {
                const uint32_t nmats = std::min<uint32_t>(cnt / 4u, uint32_t(p.pv->val.size() / 16u));
                uint32_t* dst_u = reinterpret_cast<uint32_t*>(dst_base + cb.reg * 4u);
                const uint32_t* src_u = p.pv->val.data();
                for (uint32_t m = 0; m < nmats; ++m) {
                    const uint32_t* si = src_u + m * 16u;
                    uint32_t* di = dst_u + m * 16u;
                    for (uint32_t r = 0; r < 4u; ++r)
                        for (uint32_t c = 0; c < 4u; ++c)
                            di[r * 4u + c] = si[c * 4u + r];
                }
            } else {
                const size_t nbytes = std::min<size_t>(size_t(cnt) * 16u, p.pv->val.size() * 4u);
                std::memcpy(dst_base + cb.reg * 4u, p.pv->val.data(), nbytes);
            }
            if (cb.is_uv_scale && uv_fix && dst_base[cb.reg * 4u] == 0.0f) {
                dst_base[cb.reg * 4u] = 1.0f;
            }
            for (uint32_t k = 0; k < cnt; ++k) {
                const uint32_t r = cb.reg + k;
                slot_pv[r] = p.pv;
                slot_ver[r] = pv_ver;
                slot_base[r] = cb.reg;
                slot_tag[r] = tag;
                dmask[r >> 6] |= (1ull << (r & 63u));
            }
        }
        max_c = std::max(max_c, cb.reg + cnt);
    }
    if (sh.has_pres) run_preshader(fx, sh, out);

    if (sh.is_ps) {
        out.ps_c_count = std::max(out.ps_c_count, max_c);
        out.samp_used_mask = 0;
        out.fx_tex_set_mask = 0;
        out.fx_samp_emitted_mask = 0;
        for (uint32_t i = 0; i < 8; ++i) {
            out.tex_handle[i] = 0u;
            out.samp_mask[i] = 0u;
            out.samp_is_shadow[i] = 0u;
        }
        for (const auto& sb : sh.samplers) {
            if (sb.reg >= 8 || sb.param_idx < 0 || size_t(sb.param_idx) >= fx.params.size()) continue;
            const auto& sp = fx.params[size_t(sb.param_idx)];
            out.samp_used_mask |= uint8_t(1u << sb.reg);
            out.samp_is_shadow[sb.reg] = sp.is_shadow ? 1u : 0u;
            for (const auto& st : sp.states) {
                if (st.op == 164 && st.kind == 3 && st.ref >= 0 && size_t(st.ref) < fx.params.size()) {
                    const auto& tp = fx.params[size_t(st.ref)];
                    out.tex_handle[sb.reg] = tp.ts ? tp.ts->tex_handle : 0u;
                    out.fx_tex_set_mask |= uint8_t(1u << sb.reg);
                    if (tp.is_shadow) out.samp_is_shadow[sb.reg] = 1u;
                } else if (st.op >= 165 && st.op <= 177 && (st.kind == 0 || st.kind == 4)) {
                    const uint32_t tp = st.op - 164u;
                    if (tp < 13u) {
                        uint32_t sv = st.val;
                        if (st.kind == 4) {
                            if (st.ref < 0 || size_t(st.ref) >= fx.params.size()) continue;
                            const auto& rp = fx.params[size_t(st.ref)];
                            if (!rp.pv || rp.pv->val.empty()) continue;
                            if (rp.type == 3 && tp != 8u /* D3DSAMP_MIPMAPLODBIAS expects raw float bits */) {
                                float fv = 0.0f;
                                std::memcpy(&fv, &rp.pv->val[0], 4);
                                sv = uint32_t(int32_t(fv));
                            } else {
                                sv = rp.pv->val[0];
                            }
                        }
                        out.samp_val[sb.reg][tp] = sv;
                        out.samp_mask[sb.reg] |= uint16_t(1u << tp);
                        out.fx_samp_emitted_mask |= uint8_t(1u << sb.reg);
                    }
                }
            }
        }
    } else {
        out.vs_c_count = std::max(out.vs_c_count, max_c);
    }
}

void FxRuntime::apply_pass_state(Effect& fx, const Pass& ps, bool apply_rs, NativeDrawState& out,
                                 RsCallback rs_cb, void* rs_ctx) {
    if (apply_rs) {
        for (const auto& r : ps.comp_rs) {
            uint32_t v = r.val;
            if (r.kind == 1 && r.param_idx >= 0 && size_t(r.param_idx) < fx.params.size()) {
                const auto& p = fx.params[size_t(r.param_idx)];
                if (p.pv && !p.pv->val.empty()) {
                    if (p.type == 3 && r.rs != 175u && r.rs != 195u /* SLOPESCALEDEPTHBIAS / DEPTHBIAS expect raw float bits */) {
                        float fv = 0.0f;
                        std::memcpy(&fv, &p.pv->val[0], 4);
                        v = uint32_t(int32_t(fv));
                    } else {
                        v = p.pv->val[0];
                    }
                }
            }
            apply_rs_to_state(r.rs, v, out);
            if (rs_cb) rs_cb(rs_ctx, r.rs, v);
        }
    }
    if (ps.vs_idx >= 0 && size_t(ps.vs_idx) < fx.shaders.size()) upload_shader(fx, fx.shaders[size_t(ps.vs_idx)], out);
    if (ps.ps_idx >= 0 && size_t(ps.ps_idx) < fx.shaders.size()) {
        upload_shader(fx, fx.shaders[size_t(ps.ps_idx)], out);
    } else if (ps.has_ps_null) {
        out.ps_id = 0u;
        out.pipe_key.ps_id = 0u;
        out.ps_null_explicit = true;
        out.samp_used_mask = 0u;
    }
}

int32_t FxRuntime::begin_pass(int32_t fx_idx, uint32_t pass_idx, NativeDrawState& state,
                              RsCallback rs_cb, void* rs_ctx) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (fx.techs.empty()) return 0;
    const auto& t = fx.techs[size_t(fx.cur_tech)];
    if (pass_idx >= t.passes.size()) return 0;
    fx.cur_pass = static_cast<int32_t>(pass_idx);
    state.fx_tex_set_mask = 0u;
    state.fx_samp_emitted_mask = 0u;
    apply_pass_state(fx, t.passes[pass_idx], true, state, rs_cb, rs_ctx);
    return 1;
}

int32_t FxRuntime::commit_changes(int32_t fx_idx, NativeDrawState& state) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    auto& fx = effects_[size_t(fx_idx)];
    if (fx.techs.empty() || fx.cur_pass < 0) return 0;
    const auto& t = fx.techs[size_t(fx.cur_tech)];
    if (size_t(fx.cur_pass) >= t.passes.size()) return 0;
    state.fx_tex_set_mask = 0u;
    state.fx_samp_emitted_mask = 0u;
    apply_pass_state(fx, t.passes[size_t(fx.cur_pass)], false, state);
    return 1;
}

int32_t FxRuntime::end_pass(int32_t fx_idx) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    effects_[size_t(fx_idx)].cur_pass = -1;
    return 1;
}

int32_t FxRuntime::end(int32_t fx_idx) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    effects_[size_t(fx_idx)].cur_pass = -1;
    return 1;
}

int32_t FxRuntime::find_param_by_semantic(int32_t fx_idx, const char* sem) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !sem) return -1;
    const auto& fx = effects_[size_t(fx_idx)];
    for (size_t i = 0; i < fx.params.size(); ++i) {
        if (!fx.params[i].sem.empty() && strcasecmp(fx.params[i].sem.c_str(), sem) == 0) {
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

int32_t FxRuntime::find_pass(int32_t fx_idx, uint32_t tech_idx, const char* name) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size() || !name) return -1;
    const auto& fx = effects_[size_t(fx_idx)];
    if (tech_idx >= fx.techs.size()) return -1;
    const auto& t = fx.techs[tech_idx];
    for (size_t i = 0; i < t.passes.size(); ++i) {
        if (t.passes[i].name == name) return static_cast<int32_t>(i);
    }
    return -1;
}

uint32_t FxRuntime::get_param_count(int32_t fx_idx) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    return static_cast<uint32_t>(effects_[size_t(fx_idx)].params.size());
}

uint32_t FxRuntime::get_tech_count(int32_t fx_idx) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    return static_cast<uint32_t>(effects_[size_t(fx_idx)].techs.size());
}

int32_t FxRuntime::get_current_tech(int32_t fx_idx) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return -1;
    return effects_[size_t(fx_idx)].cur_tech;
}

bool FxRuntime::get_param_desc(int32_t fx_idx, uint32_t pid, ParamDescInfo* out) const {
    if (!out || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return false;
    const auto& p = fx.params[pid];
    out->name = p.name.c_str();
    out->sem = p.sem.c_str();
    out->type = p.type;
    out->cls = p.cls;
    out->rows = p.rows;
    out->cols = p.cols;
    out->elements = p.elements;
    out->flags = p.flags;
    out->n = p.n;
    out->nanns = p.ann_count;
    return true;
}

bool FxRuntime::get_ann_desc(int32_t fx_idx, uint32_t aid, ParamDescInfo* out) const {
    if (!out || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (aid >= fx.anns.size()) return false;
    const auto& a = fx.anns[aid];
    out->name = a.name.c_str();
    out->sem = "";
    out->type = a.type;
    out->cls = a.cls;
    out->rows = a.rows;
    out->cols = a.cols;
    out->elements = a.elements;
    out->flags = 0u;
    out->n = a.n;
    out->nanns = 0u;
    return true;
}

bool FxRuntime::get_tech_desc(int32_t fx_idx, uint32_t tid, TechDescInfo* out) const {
    if (!out || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (tid >= fx.techs.size()) return false;
    out->name = fx.techs[tid].name.c_str();
    out->npasses = static_cast<uint32_t>(fx.techs[tid].passes.size());
    out->nanns = fx.techs[tid].ann_count;
    return true;
}

bool FxRuntime::get_pass_desc(int32_t fx_idx, uint32_t tid, uint32_t pass_idx, PassDescInfo* out) const {
    if (!out || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (tid >= fx.techs.size() || pass_idx >= fx.techs[tid].passes.size()) return false;
    out->name = fx.techs[tid].passes[pass_idx].name.c_str();
    out->nanns = fx.techs[tid].passes[pass_idx].ann_count;
    return true;
}

bool FxRuntime::is_colmajor_mat4(int32_t fx_idx, uint32_t pid) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    return pid < fx.params.size() && fx.params[pid].is_colmajor_mat4;
}

bool FxRuntime::get_ann_range(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx,
                              uint32_t& out_begin, uint32_t& out_count) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (owner_kind == 1u) {
        if (owner_idx >= fx.params.size()) return false;
        out_begin = fx.params[owner_idx].ann_begin;
        out_count = fx.params[owner_idx].ann_count;
        return true;
    }
    if (owner_kind == 2u) {
        if (owner_idx >= fx.techs.size()) return false;
        out_begin = fx.techs[owner_idx].ann_begin;
        out_count = fx.techs[owner_idx].ann_count;
        return true;
    }
    if (owner_kind == 3u) {
        const uint32_t tid = owner_idx >> 16;
        const uint32_t pid = owner_idx & 0xFFFFu;
        if (tid >= fx.techs.size() || pid >= fx.techs[tid].passes.size()) return false;
        out_begin = fx.techs[tid].passes[pid].ann_begin;
        out_count = fx.techs[tid].passes[pid].ann_count;
        return true;
    }
    return false;
}

uint32_t FxRuntime::get_param_handle(int32_t fx_idx, uint32_t pid) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0u;
    const auto& fx = effects_[size_t(fx_idx)];
    return (pid < fx.params.size()) ? fx.params[pid].handle : 0u;
}

uint32_t FxRuntime::get_tech_handle(int32_t fx_idx, uint32_t tid) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0u;
    const auto& fx = effects_[size_t(fx_idx)];
    return (tid < fx.techs.size()) ? fx.techs[tid].handle : 0u;
}

uint32_t FxRuntime::get_pass_handle(int32_t fx_idx, uint32_t tid, uint32_t pass_idx) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0u;
    const auto& fx = effects_[size_t(fx_idx)];
    if (tid >= fx.techs.size() || pass_idx >= fx.techs[tid].passes.size()) return 0u;
    return fx.techs[tid].passes[pass_idx].handle;
}

uint32_t FxRuntime::get_annotation_handle(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx, uint32_t ann_idx) const {
    uint32_t beg = 0, cnt = 0;
    if (!get_ann_range(fx_idx, owner_kind, owner_idx, beg, cnt) || ann_idx >= cnt) return 0u;
    return effects_[size_t(fx_idx)].anns[beg + ann_idx].handle;
}

uint32_t FxRuntime::get_annotation_by_name(int32_t fx_idx, uint32_t owner_kind, uint32_t owner_idx, const char* name) const {
    if (!name) return 0u;
    uint32_t beg = 0, cnt = 0;
    if (!get_ann_range(fx_idx, owner_kind, owner_idx, beg, cnt)) return 0u;
    const auto& anns = effects_[size_t(fx_idx)].anns;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (anns[beg + i].name == name) return anns[beg + i].handle;
    }
    return 0u;
}

bool FxRuntime::get_scalar(int32_t fx_idx, uint32_t kind, uint32_t idx, int dst_kind, uint32_t* out_val) const {
    if (!out_val || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    const auto& fx = effects_[size_t(fx_idx)];
    if (kind == 1u) {
        if (idx >= fx.params.size()) return false;
        const auto& p = fx.params[idx];
        if (!p.pv || p.pv->val.empty()) return false;
        *out_val = conv_scalar_bits(p.pv->val[0], uint32_t(dst_kind), int(p.type));
        return true;
    }
    if (kind == 4u) {
        if (idx >= fx.anns.size()) return false;
        const auto& a = fx.anns[idx];
        if (a.val.empty()) return false;
        *out_val = conv_scalar_bits(a.val[0], uint32_t(dst_kind), int(a.type));
        return true;
    }
    return false;
}

uint32_t FxRuntime::get_param_elem_handle(int32_t fx_idx, uint32_t pid, uint32_t elem,
                                          HandleAllocFn h_alloc, void* h_ctx) {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0u;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return 0u;
    auto& p = fx.params[pid];
    if (!p.elements || elem >= p.elements) return 0u;
    if (p.elem_handles.empty()) p.elem_handles.resize(p.elements, 0u);
    if (!p.elem_handles[elem] && h_alloc) {
        p.elem_handles[elem] = h_alloc(h_ctx, 5u, uint32_t(fx_idx), (pid << 16) | (elem & 0xFFFFu));
    }
    return p.elem_handles[elem];
}

uint32_t FxRuntime::get_texture(int32_t fx_idx, uint32_t pid) const {
    if (fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return 0;
    const auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size() || !fx.params[pid].ts) return 0;
    return fx.params[pid].ts->tex_handle;
}

bool FxRuntime::set_raw_value(int32_t fx_idx, uint32_t pid, const void* data, uint32_t off, uint32_t bytes) {
    if (!data || fx_idx < 0 || size_t(fx_idx) >= effects_.size()) return false;
    auto& fx = effects_[size_t(fx_idx)];
    if (pid >= fx.params.size()) return false;
    auto& p = fx.params[pid];
    if (!p.pv || p.pv->val.empty() || (p.is_blur && !motion_blur_enabled_)) return false;
    const uint32_t cap = static_cast<uint32_t>(p.pv->val.size() * 4u);
    if (off >= cap) return true;
    const uint32_t n = std::min(bytes, cap - off);
    if (n == 0) return true;
    uint8_t* dst = reinterpret_cast<uint8_t*>(p.pv->val.data()) + off;
    if (std::memcmp(dst, data, n) != 0) {
        std::memcpy(dst, data, n);
        ++p.pv->ver;
    }
    return true;
}

} // namespace ps_vk
