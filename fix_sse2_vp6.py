#!/usr/bin/env python3
"""Patch the 247 unimplemented SSE2 instructions in gen/recomp_0095.c (243) and gen/recomp_0005.c (4)."""
import re

HELPERS = r"""
/* v38: local SSE2 helpers for VP6 decoder (avoids touching recomp_types.h) */
static inline xmm_t _v38_pmullw(xmm_t a, xmm_t b) {
    xmm_t r; for (int k = 0; k < 8; k++) r.i16[k] = (int16_t)((uint32_t)(int32_t)a.i16[k] * (uint32_t)(int32_t)b.i16[k]);
    return r;
}
static inline xmm_t _v38_pmulhw(xmm_t a, xmm_t b) {
    xmm_t r; for (int k = 0; k < 8; k++) r.i16[k] = (int16_t)(((int32_t)a.i16[k] * (int32_t)b.i16[k]) >> 16);
    return r;
}
static inline xmm_t _v38_paddsw(xmm_t a, xmm_t b) {
    xmm_t r; for (int k = 0; k < 8; k++) { int32_t v = (int32_t)a.i16[k] + (int32_t)b.i16[k]; r.i16[k] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v)); }
    return r;
}
static inline xmm_t _v38_psubsw(xmm_t a, xmm_t b) {
    xmm_t r; for (int k = 0; k < 8; k++) { int32_t v = (int32_t)a.i16[k] - (int32_t)b.i16[k]; r.i16[k] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v)); }
    return r;
}
static inline xmm_t _v38_packuswb(xmm_t a, xmm_t b) {
    xmm_t r;
    for (int k = 0; k < 8; k++) { int16_t v = a.i16[k]; r.u8[k] = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
    for (int k = 0; k < 8; k++) { int16_t v = b.i16[k]; r.u8[8 + k] = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
    return r;
}
static inline xmm_t _v38_packsswb(xmm_t a, xmm_t b) {
    xmm_t r;
    for (int k = 0; k < 8; k++) { int16_t v = a.i16[k]; r.u8[k] = (uint8_t)(int8_t)(v < -128 ? -128 : (v > 127 ? 127 : v)); }
    for (int k = 0; k < 8; k++) { int16_t v = b.i16[k]; r.u8[8 + k] = (uint8_t)(int8_t)(v < -128 ? -128 : (v > 127 ? 127 : v)); }
    return r;
}
static inline xmm_t _v38_packssdw(xmm_t a, xmm_t b) {
    xmm_t r;
    for (int k = 0; k < 4; k++) { int32_t v = a.i32[k]; r.i16[k] = (int16_t)(v < -32768 ? -32768 : (v > 32767 ? 32767 : v)); }
    for (int k = 0; k < 4; k++) { int32_t v = b.i32[k]; r.i16[4 + k] = (int16_t)(v < -32768 ? -32768 : (v > 32767 ? 32767 : v)); }
    return r;
}
"""

PAT = re.compile(
    r"; /\* UNIMPLEMENTED: (paddsw|psubsw|pmulhw|pmullw|packuswb|packssdw|packsswb) \*/ /\* (0x[0-9A-Fa-f]+): (\w+) (xmm(\d+)), (.+?) \*/",
    re.I,
)

def fmt_src(s):
    s = s.strip()
    m = re.fullmatch(r"xmm(\d+)", s, re.I)
    if m:
        return f"_xmm[{m.group(1)}]"
    m = re.fullmatch(r"xmmword ptr \[(.+)\]", s, re.I)
    if m:
        expr = m.group(1).strip()
        return f"xmm_ld({expr})"
    raise ValueError(f"Unsupported SSE2 src operand: {s!r}")

def patch_file(path, expected):
    txt = open(path, "r", encoding="utf-8", errors="replace").read()
    count = 0
    if "_v38_pmullw" not in txt:
        anchor = '#include "recomp_funcs.h"'
        idx = txt.find(anchor)
        assert idx >= 0, f"anchor not found in {path}"
        end_nl = txt.find("\n", idx)
        txt = txt[:end_nl + 1] + HELPERS + txt[end_nl + 1:]

    def repl(m):
        nonlocal count
        op = m.group(1).lower()
        va = m.group(2)
        op2 = m.group(3).lower()
        dst_str = m.group(4)
        dst_i = m.group(5)
        src_str = m.group(6)
        assert op == op2, f"{op} != {op2}"
        src_c = fmt_src(src_str)
        count += 1
        return f"_xmm[{dst_i}] = _v38_{op}(_xmm[{dst_i}], {src_c}); /* {va}: {op2} {dst_str}, {src_str} */"

    new_txt = PAT.sub(repl, txt)
    assert count == expected, f"{path}: patched {count}, expected {expected}"
    # Verify 0 remaining unimplemented for those 7 ops
    rem = re.findall(r"UNIMPLEMENTED: (paddsw|psubsw|pmulhw|pmullw|packuswb|packssdw|packsswb)\b", new_txt, re.I)
    assert not rem, f"{path}: remaining unimpl: {rem}"
    open(path, "w", encoding="utf-8", newline="\n").write(new_txt)
    print(f"Patched {path}: {count} SSE2 ops")

if __name__ == "__main__":
    patch_file(r"C:\Project\nfsps-android\gen\recomp_0095.c", 243)
    patch_file(r"C:\Project\nfsps-android\gen\recomp_0005.c", 4)
