#!/usr/bin/env python3
"""
Phase 1 DXSO -> GLSL/SPIR-V compiler for NFS ProStreet (ps_vk).

Translates all 207 unique SM1.1/2.0/3.0 shaders (79 VS + 128 PS) from
ps_vk/generated/shaders/*.dxso into three validated SPIR-V packs:
  1. fp32_fallback  (vulkan1.1, combined_image_sampler, pure float, Qualcomm 512.502.0 & ref)
  2. fp32_bindless  (vulkan1.3, descriptor_indexing + push_constant, pure float, Turnip ref)
  3. fp16_bindless  (vulkan1.3, descriptor_indexing + float16_t islands + VOLUMEMAP guard)

Every generated SPV is compiled with NDK r27c glslc (-O) and validated with spirv-val.
"""

from __future__ import annotations

import concurrent.futures
import json
import math
import os
import struct
import subprocess
import sys
from typing import Any

ROOT = r"C:\Project\nfsps-android"
GEN_DIR = os.path.join(ROOT, "ps_vk", "generated")
SHADERS_DIR = os.path.join(GEN_DIR, "shaders")
MANIFEST_PATH = os.path.join(GEN_DIR, "manifest.json")

NDK_SHADER_TOOLS = (
    r"C:\Users\Andrew\AppData\Roaming\nx2android\toolchains"
    r"\android-ndk-r27c\shader-tools\windows-x86_64"
)
GLSLC = os.path.join(NDK_SHADER_TOOLS, "glslc.exe")
SPIRV_VAL = os.path.join(NDK_SHADER_TOOLS, "spirv-val.exe")

SWZ_CH = "xyzw"

# Canonical linkage locations (guaranteed 100% VS <-> PS match across SM1.1/2.0/3.0)
VS_IN_LOC = {
    ("POSITION", 0): 0,
    ("BLENDWEIGHT", 0): 1,
    ("BLENDINDICES", 0): 2,
    ("NORMAL", 0): 3,
    ("TANGENT", 0): 4,
    ("COLOR", 0): 5,
    ("COLOR", 1): 6,
    ("TEXCOORD", 0): 7,
    ("TEXCOORD", 1): 8,
    ("TEXCOORD", 2): 9,
    ("TEXCOORD", 3): 10,
    ("TEXCOORD", 4): 11,
    ("TEXCOORD", 5): 12,
    ("TEXCOORD", 6): 13,
    ("TEXCOORD", 7): 14,
    ("TEXCOORD", 8): 15,
}

VARYING_LOC = {
    ("COLOR", 0): 0,
    ("COLOR", 1): 1,
    ("FOG", 0): 2,
    ("TEXCOORD", 0): 3,
    ("TEXCOORD", 1): 4,
    ("TEXCOORD", 2): 5,
    ("TEXCOORD", 3): 6,
    ("TEXCOORD", 4): 7,
    ("TEXCOORD", 5): 8,
    ("TEXCOORD", 6): 9,
    ("TEXCOORD", 7): 10,
}

DEFAULT_OP_LEN = {
    0: 0, 1: 2, 2: 3, 3: 3, 4: 4, 5: 3, 6: 2, 7: 2, 8: 3, 9: 3, 10: 3, 11: 3,
    12: 3, 13: 3, 14: 2, 15: 2, 16: 2, 17: 3, 18: 4, 19: 2, 20: 3, 21: 3,
    22: 3, 23: 3, 24: 3, 25: 1, 26: 2, 27: 2, 28: 0, 29: 0, 30: 1, 31: 2,
    32: 3, 33: 3, 34: 4, 35: 2, 36: 2, 37: 4, 38: 1, 39: 0, 40: 1, 41: 2,
    42: 0, 43: 0, 44: 0, 45: 2, 46: 2, 47: 2, 48: 5,
    64: 1, 65: 1, 66: 1, 67: 2, 68: 2, 69: 2, 70: 2, 71: 2, 72: 2, 73: 2,
    74: 2, 76: 3, 77: 2, 78: 2, 79: 2, 80: 4, 81: 5, 82: 2, 83: 2, 84: 2,
    85: 2, 86: 2, 87: 1, 88: 4, 89: 3, 90: 4, 91: 2, 92: 2, 93: 5, 94: 3,
    95: 3, 96: 2,
}

USAGE_NAMES = {
    0: "POSITION", 1: "BLENDWEIGHT", 2: "BLENDINDICES", 3: "NORMAL",
    4: "PSIZE", 5: "TEXCOORD", 6: "TANGENT", 7: "BINORMAL",
    8: "TESSFACTOR", 9: "POSITIONT", 10: "COLOR", 11: "FOG",
    12: "DEPTH", 13: "SAMPLE",
}

TEX_TYPES = {2: "2d", 3: "cube", 4: "3d"}


def u32(buf: bytes, off: int) -> int:
    return struct.unpack_from("<I", buf, off)[0]


def decode_base_reg(tok: int) -> tuple[int, int]:
    rtype = ((tok & 0x00001800) >> 8) | ((tok & 0x70000000) >> 28)
    num = tok & 0x000007FF
    return rtype, num


def fmt_float(v: float) -> str:
    if not math.isfinite(v):
        return "0.0"
    if v == 0.0:
        return "0.0"
    s = f"{v:.9g}"
    if "." not in s and "e" not in s and "E" not in s:
        s += ".0"
    return s


def fmt_f16_ok(v: float) -> bool:
    if not math.isfinite(v):
        return False
    av = abs(v)
    return av == 0.0 or (1.0e-4 <= av <= 60000.0)


def mask_indices(mask: int) -> list[int]:
    return [i for i in range(4) if (mask & (1 << i))]


def vec_type(n: int, fp16: bool) -> str:
    if fp16:
        return "float16_t" if n == 1 else f"f16vec{n}"
    return "float" if n == 1 else f"vec{n}"


def swz_str(swz: int) -> str:
    return "".join(SWZ_CH[(swz >> (2 * i)) & 3] for i in range(4))


def mask_str(mask: int) -> str:
    return "".join(SWZ_CH[i] for i in range(4) if (mask & (1 << i)))


def parse_dxso(bytecode: bytes) -> dict[str, Any]:
    ver = u32(bytecode, 0)
    is_ps = (ver >> 16) == 0xFFFF
    major = (ver >> 8) & 0xFF
    minor = ver & 0xFF
    ndw = len(bytecode) // 4

    dcls_in: list[dict[str, Any]] = []
    dcls_out: list[dict[str, Any]] = []
    samplers: dict[int, str] = {}
    defs_f: dict[int, tuple[float, float, float, float]] = {}
    defs_i: dict[int, tuple[int, int, int, int]] = {}
    defs_b: dict[int, bool] = {}
    instrs: list[dict[str, Any]] = []

    idx = 1
    while idx < ndw:
        tok = u32(bytecode, 4 * idx)
        op = tok & 0xFFFF
        if op == 0xFFFF:
            break
        if op == 0xFFFE:
            ln = (tok & 0x7FFF0000) >> 16
            idx += 1 + ln
            continue
        if op == 0xFFFD:
            idx += 1
            continue

        predicated = bool(tok & (1 << 28))
        spec = (tok >> 16) & 0xFF
        if major >= 2:
            ln = (tok >> 24) & 0xF
        else:
            ln = DEFAULT_OP_LEN.get(op, 0)
            if major == 1 and minor == 4 and op in (64, 66):
                ln += 1
        raw_args = [u32(bytecode, 4 * (idx + 1 + k)) for k in range(ln)]
        idx += 1 + ln

        if op == 31 and len(raw_args) >= 2:  # dcl
            dtok, rtok = raw_args[0], raw_args[1]
            rtype, rnum = decode_base_reg(rtok)
            if rtype == 10:
                ttype = (dtok >> 27) & 0xF
                samplers[rnum] = TEX_TYPES.get(ttype, "2d")
            else:
                usage = dtok & 0xF
                uidx = (dtok >> 16) & 0xF
                uname = USAGE_NAMES.get(usage, f"U{usage}")
                ent = {
                    "rtype": rtype,
                    "rnum": rnum,
                    "usage": uname,
                    "index": uidx,
                    "mask": (rtok >> 16) & 0xF,
                }
                if rtype in (5, 6) and not is_ps:
                    dcls_out.append(ent)
                else:
                    dcls_in.append(ent)
            continue

        if op == 81 and len(raw_args) >= 5:  # def
            _, rnum = decode_base_reg(raw_args[0])
            defs_f[rnum] = struct.unpack("<4f", struct.pack("<4I", *raw_args[1:5]))
            continue
        if op == 48 and len(raw_args) >= 5:  # defi
            _, rnum = decode_base_reg(raw_args[0])
            defs_i[rnum] = struct.unpack("<4i", struct.pack("<4I", *raw_args[1:5]))
            continue
        if op == 47 and len(raw_args) >= 2:  # defb
            _, rnum = decode_base_reg(raw_args[0])
            defs_b[rnum] = bool(raw_args[1])
            continue

        no_dst_ops = {40, 41, 38, 27, 45, 96, 39, 42, 43, 44, 28, 29, 0}
        k = 0
        dst = None
        if op not in no_dst_ops and k < len(raw_args):
            dtok = raw_args[k]
            k += 1
            rtype, rnum = decode_base_reg(dtok)
            rel = None
            if bool(dtok & (1 << 13)):
                if major >= 3 and k < len(raw_args):
                    rt2, rn2 = decode_base_reg(raw_args[k])
                    sw2 = (raw_args[k] >> 16) & 0xFF
                    k += 1
                    rel = (rt2, rn2, sw2 & 3)
                else:
                    rel = (3, 0, 0)
            shift_raw = (dtok >> 24) & 0xF
            shift = (shift_raw & 7) - (shift_raw & 8)
            dst = {
                "rtype": rtype,
                "rnum": rnum,
                "mask": (dtok >> 16) & 0xF,
                "sat": bool(dtok & (1 << 20)),
                "pp": bool(dtok & (2 << 20)),
                "shift": shift,
                "rel": rel,
            }

        if predicated and k < len(raw_args):
            raise RuntimeError("Predicated instruction unexpected in NFSPS shaders")

        srcs = []
        while k < len(raw_args):
            stok = raw_args[k]
            k += 1
            rtype, rnum = decode_base_reg(stok)
            rel = None
            if bool(stok & (1 << 13)):
                if major >= 2 and k < len(raw_args):
                    rt2, rn2 = decode_base_reg(raw_args[k])
                    sw2 = (raw_args[k] >> 16) & 0xFF
                    k += 1
                    rel = (rt2, rn2, sw2 & 3)
                else:
                    rel = (3, 0, 0)
            srcs.append({
                "rtype": rtype,
                "rnum": rnum,
                "swz": (stok >> 16) & 0xFF,
                "mod": (stok >> 24) & 0xF,
                "pp": bool(stok & (2 << 20)),
                "rel": rel,
            })

        instrs.append({"op": op, "spec": spec, "dst": dst, "srcs": srcs})

    return {
        "is_ps": is_ps,
        "major": major,
        "minor": minor,
        "dcls_in": dcls_in,
        "dcls_out": dcls_out,
        "samplers": samplers,
        "defs_f": defs_f,
        "defs_i": defs_i,
        "defs_b": defs_b,
        "instrs": instrs,
    }


def apply_src_mod(expr: str, mod: int) -> str:
    if mod == 0: return expr
    if mod == 1: return f"(-({expr}))"
    if mod == 2: return f"(({expr}) - 0.5)"
    if mod == 3: return f"(-( ({expr}) - 0.5 ))"
    if mod == 4: return f"(({expr}) * 2.0 - 1.0)"
    if mod == 5: return f"(-( ({expr}) * 2.0 - 1.0 ))"
    if mod == 6: return f"(1.0 - ({expr}))"
    if mod == 7: return f"(({expr}) * 2.0)"
    if mod == 8: return f"(-({expr}) * 2.0)"
    if mod == 9: return f"(({expr}) / ({expr}).z)"
    if mod == 10: return f"(({expr}) / ({expr}).w)"
    if mod == 11: return f"abs({expr})"
    if mod == 12: return f"(-abs({expr}))"
    if mod == 13: return f"(1.0 - ({expr}))"
    raise ValueError(f"Unsupported src modifier {mod}")


def apply_src_mod_f16(expr: str, mod: int) -> str:
    if mod == 0: return expr
    if mod == 1: return f"(-({expr}))"
    if mod == 2: return f"(({expr}) - float16_t(0.5))"
    if mod == 3: return f"(-(({expr}) - float16_t(0.5)))"
    if mod == 4: return f"(({expr}) * float16_t(2.0) - float16_t(1.0))"
    if mod == 5: return f"(-(({expr}) * float16_t(2.0) - float16_t(1.0)))"
    if mod == 6: return f"(float16_t(1.0) - ({expr}))"
    if mod == 7: return f"(({expr}) * float16_t(2.0))"
    if mod == 8: return f"(-({expr}) * float16_t(2.0))"
    if mod == 11: return f"abs({expr})"
    if mod == 12: return f"(-abs({expr}))"
    return apply_src_mod(expr, mod)


def detect_vol_guard(parsed: dict[str, Any], meta: dict[str, Any]) -> dict[str, Any] | None:
    """
    Detect exact 3D VOLUMEMAP_SAMPLER double-texld flake block in the 12 car shaders.
    Returns dict with start_idx, end_idx (inclusive), kind ('pre_cmp' or 'post_eps'),
    and guard condition data so the emitter wraps only the verified 3D fetches.
    """
    if not parsed["is_ps"]:
        return None
    vol_regs = {
        s["reg"] for s in meta.get("ctab_samplers", []) if "VOLUME" in s["name"].upper()
    }
    if not vol_regs:
        return None
    # Skip debugpoly single-sample shader
    used_by = " ".join(meta.get("used_by", []))
    if "DEBUGPOLY" in used_by:
        return None

    instrs = parsed["instrs"]
    vol_tex_indices = [
        i for i, ins in enumerate(instrs)
        if ins["op"] == 66 and len(ins["srcs"]) >= 2
        and ins["srcs"][1]["rtype"] == 10 and ins["srcs"][1]["rnum"] in vol_regs
    ]
    if len(vol_tex_indices) != 2 or vol_tex_indices[1] != vol_tex_indices[0] + 1:
        return None

    t0, t1 = vol_tex_indices

    # Case A: pre_cmp — look back up to 20 instructions for `cmp rG.c, ..., c_zero, c_one`
    # optionally followed by `add rG.c, rG.c, cBool.x`
    for j in range(t0 - 1, max(-1, t0 - 21), -1):
        ins = instrs[j]
        if ins["op"] == 88 and ins["dst"] and ins["dst"]["rtype"] == 0:
            gr = ins["dst"]["rnum"]
            gm = mask_indices(ins["dst"]["mask"])
            if len(gm) != 1:
                continue
            gc = gm[0]
            # Confirm final cmp after t1 reads -rG.<gc>
            found_use = False
            for k in range(t1 + 1, min(len(instrs), t1 + 36)):
                kins = instrs[k]
                if kins["op"] == 88 and kins["srcs"]:
                    s0 = kins["srcs"][0]
                    if (
                        s0["rtype"] == 0 and s0["rnum"] == gr
                        and (s0["swz"] & 3) == gc and s0["mod"] == 1
                    ):
                        found_use = True
                        break
            if found_use:
                return {
                    "kind": "pre_cmp",
                    "start": t0,
                    "end": t1,
                    "gate_reg": gr,
                    "gate_comp": gc,
                }

    # Case B: post_eps (CARNORMALMAP_FX: 3 shaders) — look forward up to 10 instructions
    # for `add rW.w, cEps, vK.w; cmp rW.w, rW.w, c_zero, c_one`
    for j in range(t1 + 1, min(len(instrs), t1 + 10)):
        ins = instrs[j]
        if ins["op"] == 2 and len(ins["srcs"]) == 2:
            sa, sb = ins["srcs"]
            if sa["rtype"] == 2 and sa["rnum"] in parsed["defs_f"] and sb["rtype"] == 1:
                eps_val = parsed["defs_f"][sa["rnum"]][sa["swz"] & 3]
                if -0.01 <= eps_val < 0.0:
                    return {
                        "kind": "post_eps",
                        "start": t0,
                        "end": t1,
                        "eps_reg": sa["rnum"],
                        "eps_comp": sa["swz"] & 3,
                        "eps_val": eps_val,
                        "weight_reg": sb["rnum"],
                        "weight_comp": sb["swz"] & 3,
                    }
    return None


def analyze_ps_fp16(parsed: dict[str, Any], meta: dict[str, Any]) -> tuple[list[bool], set[int]]:
    """
    SSA per-(reg, component) def-use FP32 vs FP16 taint analyzer for SM2/3 pixel shaders.
    Each write to rK.<c> creates a fresh SSA node so reusing scratch registers (r0..r2)
    between shadow PCF / UV math and diffuse/normal/spec/fog shading does NOT smear FP32!
    Strictly keeps R32F shadow reads + compares, oDepth, texld UV chains, rcp/rsq/pow/log/exp,
    dsx/dsy, texkill, HDR env un-tonemap, and out-of-range literals in FP32.
    """
    instrs = parsed["instrs"]
    n = len(instrs)
    if not parsed["is_ps"]:
        return [False] * n, set()

    shadow_regs = {
        s["reg"] for s in meta.get("ctab_samplers", []) if "SHADOW" in s["name"].upper()
    }
    env_regs = {
        s["reg"] for s in meta.get("ctab_samplers", [])
        if any(k in s["name"].upper() for k in ("ENVIRO", "CUBE", "REFLECT"))
    }
    has_rcp_or_pow = any(ins["op"] in (6, 32) for ins in instrs)
    defs_f = parsed["defs_f"]

    def const_fp16_ok(src: dict[str, Any]) -> bool:
        if src["rtype"] != 2 or src["rnum"] not in defs_f:
            return True
        vals = defs_f[src["rnum"]]
        return all(fmt_f16_ok(vals[(src["swz"] >> (2 * i)) & 3]) for i in range(4))

    # Step 1: Build per-(rnum, comp) SSA producer index for each instruction source
    cur_def: dict[tuple[int, int], int] = {}
    ins_src_defs: list[set[int]] = [set() for _ in range(n)]
    for i, ins in enumerate(instrs):
        op = ins["op"]
        # Read operands (including texkill dst slot)
        if op == 65 and ins["dst"] and ins["dst"]["rtype"] == 0:
            for c in range(3):
                p = cur_def.get((ins["dst"]["rnum"], c))
                if p is not None:
                    ins_src_defs[i].add(p)
        for s in ins["srcs"]:
            if s["rtype"] == 0:
                sw = s["swz"]
                for lane in range(4):
                    c = (sw >> (2 * lane)) & 3
                    p = cur_def.get((s["rnum"], c))
                    if p is not None:
                        ins_src_defs[i].add(p)
        # Update cur_def for written components
        dst = ins["dst"]
        if dst and dst["rtype"] == 0 and op != 65:
            for c in mask_indices(dst["mask"]):
                cur_def[(dst["rnum"], c)] = i

    # Step 2: Backward taint from FP32 sinks (texld UV coords, oDepth, texkill, rcp/rsq/pow/log/exp/dsx/dsy)
    # Note: texld result breaks backward UV dependency except for its coordinate operand!
    must_fp32: list[bool] = [False] * n
    fp32_only_ops = {6, 7, 14, 15, 32, 78, 79, 65, 91, 92, 38, 39, 37, 16, 46}
    alu_fp16_ops = {1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 18, 19, 35, 36, 88, 90}

    work: list[int] = []
    for i, ins in enumerate(instrs):
        op = ins["op"]
        dst = ins["dst"]
        srcs = ins["srcs"]
        reads_shadow = op == 66 and len(srcs) >= 2 and srcs[1]["rtype"] == 10 and srcs[1]["rnum"] in shadow_regs
        reads_env = op == 66 and len(srcs) >= 2 and srcs[1]["rtype"] == 10 and srcs[1]["rnum"] in env_regs
        writes_depth = dst is not None and dst["rtype"] == 9
        const_bad = any(not const_fp16_ok(s) for s in srcs)

        if op in fp32_only_ops or reads_shadow or writes_depth or const_bad or (reads_env and has_rcp_or_pow):
            must_fp32[i] = True
            if op == 65:
                work.extend(ins_src_defs[i])
        elif op not in alu_fp16_ops and op != 66:
            must_fp32[i] = True

        # Backward-taint exact SSA producers of texld UV coordinates and oDepth!
        if op == 66 and srcs and srcs[0]["rtype"] == 0:
            s0 = srcs[0]
            # Wait: check coordinate register components (2 for 2d, 3 for cube/3d, +w if texldb)
            work.extend(p for p in ins_src_defs[i])
        elif writes_depth:
            work.extend(ins_src_defs[i])

    # Track shadow-derived producers forward so shadow depth compare (cmp) stays strictly FP32
    shadow_taint_ins: set[int] = set()
    for i, ins in enumerate(instrs):
        op = ins["op"]
        srcs = ins["srcs"]
        reads_shadow = op == 66 and len(srcs) >= 2 and srcs[1]["rtype"] == 10 and srcs[1]["rnum"] in shadow_regs
        if reads_shadow:
            shadow_taint_ins.add(i)
            must_fp32[i] = True
        elif ins_src_defs[i] & shadow_taint_ins:
            # Keep exact shadow compare/math island FP32, stop spreading once combined into final diffuse blend
            if op in (2, 3, 88, 9, 10, 11, 1):
                shadow_taint_ins.add(i)
                must_fp32[i] = True
                # Backward-taint ALL operands feeding a shadow depth compare (prevents FP16 reference acne vs R32F!)
                if op in (2, 3, 88):
                    work.extend(ins_src_defs[i])

    # Propagate backward UV/depth taint (stopping at texld reads so diffuse/normal samples stay fp16)
    seen = set()
    while work:
        p = work.pop()
        if p in seen:
            continue
        seen.add(p)
        must_fp32[p] = True
        if instrs[p]["op"] != 66:
            for q in ins_src_defs[p]:
                if q not in seen:
                    work.append(q)

    # Also keep direct non-_pp ALU from PS2/3 tN interpolants? Only if un-flagged and feeding UV/rcp
    # (already covered by backward taint above!).
    # Guard against loop-carried temp counters in `rep`: keep any op inside `rep..endrep` FP32
    rep_depth = 0
    for i, ins in enumerate(instrs):
        if ins["op"] == 38:
            rep_depth += 1
            must_fp32[i] = True
        elif ins["op"] == 39:
            must_fp32[i] = True
            rep_depth = max(0, rep_depth - 1)
        elif rep_depth > 0 and ins["op"] != 66:
            must_fp32[i] = True

    is_fp16_ins = [not m for m in must_fp32]

    # Native f16vec4 temp registers: those where ALL writes are fp16 and NEVER read by texld coord / texkill
    written_regs: set[int] = set()
    dirty_fp32_regs: set[int] = set()
    for i, ins in enumerate(instrs):
        dst = ins["dst"]
        if dst and dst["rtype"] == 0:
            written_regs.add(dst["rnum"])
            if not is_fp16_ins[i]:
                dirty_fp32_regs.add(dst["rnum"])
        if ins["op"] == 66 and ins["srcs"] and ins["srcs"][0]["rtype"] == 0:
            dirty_fp32_regs.add(ins["srcs"][0]["rnum"])
        if ins["op"] == 65 and ins["dst"] and ins["dst"]["rtype"] == 0:
            dirty_fp32_regs.add(ins["dst"]["rnum"])

    native_f16_regs = written_regs - dirty_fp32_regs
    return is_fp16_ins, native_f16_regs


def translate_shader(
    sid: str,
    meta: dict[str, Any],
    bindless: bool,
    enable_fp16: bool,
    enable_vol_guard: bool,
    enable_alpha_test: bool = True,
) -> tuple[str, dict[str, Any]]:
    dxso_path = os.path.join(SHADERS_DIR, f"{meta['file_stem']}.dxso")
    with open(dxso_path, "rb") as f:
        bc = f.read()
    parsed = parse_dxso(bc)
    is_ps = parsed["is_ps"]
    major = parsed["major"]
    instrs = parsed["instrs"]
    defs_f = parsed["defs_f"]
    defs_i = parsed["defs_i"]
    samplers = dict(parsed["samplers"])
    for s in meta.get("ctab_samplers", []):
        samplers.setdefault(s["reg"], "2d")

    use_rel = any(
        (ins["dst"] and ins["dst"]["rel"]) or any(s["rel"] for s in ins["srcs"])
        for ins in instrs
    )
    if use_rel and not is_ps:
        max_c = 255
    else:
        max_c = -1
        for k in meta.get("ctab_consts", []):
            max_c = max(max_c, k["reg"] + max(k["count"], 1) - 1)
        for ins in instrs:
            for s in ins["srcs"]:
                if s["rtype"] == 2 and not s["rel"] and s["rnum"] not in defs_f:
                    max_c = max(max_c, s["rnum"])
    num_c_regs = max(1, max_c + 1)

    # Warn only if a relative-addressing base could plausibly land on a def constant
    rel_bases = sorted({
        s["rnum"] for ins in instrs for s in ins["srcs"] if s["rel"] is not None
    })
    if rel_bases and not is_ps:
        low_defs = sorted(r for r in defs_f if r < max(rel_bases) + 1)
        if low_defs:
            print(f"WARN {sid}: def overlaps relative base {rel_bases}: {low_defs}")

    # Map shader input/output registers
    vs_in_decls: list[tuple[int, int, str]] = []  # (loc, rnum, name)
    ps_in_map: dict[int, tuple[int, str]] = {}     # rnum -> (loc, glsl_name)
    ps_t_map: dict[int, tuple[int, str]] = {}      # tnum -> (loc, glsl_name)
    vs_out_map: dict[tuple[int, int], tuple[int | None, str]] = {}  # (rtype, rnum) -> (loc or None for gl_Position, var_name)
    used_out_locs: dict[int, str] = {}

    if not is_ps:
        for d in parsed["dcls_in"]:
            key = (d["usage"], d["index"])
            if key not in VS_IN_LOC:
                raise KeyError(f"{sid}: unmapped VS input {key}")
            loc = VS_IN_LOC[key]
            vs_in_decls.append((loc, d["rnum"], f"_in_v{d['rnum']}"))
        if major >= 3:
            for d in parsed["dcls_out"]:
                key = (d["usage"], d["index"])
                if key == ("POSITION", 0):
                    vs_out_map[(d["rtype"], d["rnum"])] = (None, "_oPos")
                else:
                    if key not in VARYING_LOC:
                        raise KeyError(f"{sid}: unmapped VS3 output {key}")
                    loc = VARYING_LOC[key]
                    vname = f"_out_l{loc}"
                    vs_out_map[(d["rtype"], d["rnum"])] = (loc, vname)
                    used_out_locs[loc] = vname
        else:
            # SM1.1 / SM2.0 implicit outputs scanned from instructions
            for ins in instrs:
                dst = ins["dst"]
                if not dst:
                    continue
                rt, rn = dst["rtype"], dst["rnum"]
                if rt == 4 and rn == 0:
                    vs_out_map[(rt, rn)] = (None, "_oPos")
                elif rt == 4 and rn == 1:
                    loc = VARYING_LOC[("FOG", 0)]
                    vs_out_map[(rt, rn)] = (loc, f"_out_l{loc}")
                    used_out_locs[loc] = f"_out_l{loc}"
                elif rt == 5:
                    loc = VARYING_LOC[("COLOR", rn)]
                    vs_out_map[(rt, rn)] = (loc, f"_out_l{loc}")
                    used_out_locs[loc] = f"_out_l{loc}"
                elif rt == 6:
                    loc = VARYING_LOC[("TEXCOORD", rn)]
                    vs_out_map[(rt, rn)] = (loc, f"_out_l{loc}")
                    used_out_locs[loc] = f"_out_l{loc}"
    else:
        if major >= 3:
            for d in parsed["dcls_in"]:
                if d["rtype"] == 17:
                    continue
                key = (d["usage"], d["index"])
                if key not in VARYING_LOC:
                    raise KeyError(f"{sid}: unmapped PS3 input {key}")
                loc = VARYING_LOC[key]
                ps_in_map[d["rnum"]] = (loc, f"_in_l{loc}")
        else:
            for d in parsed["dcls_in"]:
                if d["rtype"] == 1:  # v0, v1 -> COLOR0, COLOR1
                    loc = VARYING_LOC[("COLOR", d["rnum"])]
                    ps_in_map[d["rnum"]] = (loc, f"_in_l{loc}")
                elif d["rtype"] == 3:  # t0..t7 -> TEXCOORD0..7
                    loc = VARYING_LOC[("TEXCOORD", d["rnum"])]
                    ps_t_map[d["rnum"]] = (loc, f"_in_l{loc}")

    # Temp registers & PS outputs
    temp_regs: set[int] = set()
    ps_color_outs: set[int] = set()
    writes_depth = False
    uses_a0 = False
    uses_discard = False
    # Also guard a0 helper / texkill dst FP32
    for ins in instrs:
        if ins["op"] == 65:
            uses_discard = True
        dst = ins["dst"]
        if dst:
            if dst["rtype"] == 0:
                temp_regs.add(dst["rnum"])
            elif dst["rtype"] == 8:
                ps_color_outs.add(dst["rnum"])
            elif dst["rtype"] == 9:
                writes_depth = True
            elif dst["rtype"] == 3 and not is_ps:
                uses_a0 = True
        for s in ins["srcs"]:
            if s["rtype"] == 0:
                temp_regs.add(s["rnum"])
            if s["rel"] is not None:
                uses_a0 = True
    if is_ps and not ps_color_outs and not writes_depth:
        ps_color_outs.add(0)

    # Detect FP16 plan & VOLUMEMAP guard
    if is_ps and enable_fp16:
        is_fp16_ins, native_f16_regs = analyze_ps_fp16(parsed, meta)
    else:
        is_fp16_ins, native_f16_regs = [False] * len(instrs), set()
    vol_guard = detect_vol_guard(parsed, meta) if (is_ps and enable_vol_guard) else None

    # Identify which helper functions are needed
    ops_used = {ins["op"] for ins in instrs}

    lines: list[str] = []
    lines.append("#version 450")
    lines.append(f"// {sid}  profile={meta['profile']}  mode={'fp16' if (is_ps and enable_fp16) else 'fp32'}  bindless={int(bindless)}")
    if is_ps and enable_fp16 and (any(is_fp16_ins)):
        lines.append("#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require")
    if is_ps and bindless and samplers:
        lines.append("#extension GL_EXT_nonuniform_qualifier : require")
    lines.append("#ifndef PS_VK_SAFE_MATH")
    lines.append("#define PS_VK_SAFE_MATH 1")
    lines.append("#endif")
    if vol_guard is not None:
        lines.append("#ifndef PS_VK_GUARD_VOL")
        lines.append("#define PS_VK_GUARD_VOL 1")
        lines.append("#endif")
    lines.append("")

    # Descriptor bindings
    if not is_ps:
        lines.append(f"layout(set = 0, binding = 0, std140) uniform VsConsts {{ vec4 vs_c[{num_c_regs}]; }};")
    else:
        lines.append(f"layout(set = 0, binding = 1, std140) uniform PsConsts {{ vec4 ps_c[{num_c_regs}]; }};")
        if bindless:
            lines.append("layout(push_constant) uniform DrawPC { uvec4 tex_idx[4]; uvec4 samp_idx[2]; uvec4 alpha_cfg; } pc;")
            if samplers:
                if "2d" in samplers.values():
                    lines.append("layout(set = 1, binding = 0) uniform texture2D g_tex2d[];")
                if "cube" in samplers.values():
                    lines.append("layout(set = 1, binding = 1) uniform textureCube g_texcube[];")
                if "3d" in samplers.values():
                    lines.append("layout(set = 1, binding = 2) uniform texture3D g_tex3d[];")
                lines.append("layout(set = 1, binding = 3) uniform sampler g_samp[];")
        else:
            lines.append("layout(push_constant) uniform DrawPC { uvec4 alpha_cfg; } pc;")
            if samplers:
                for sreg, stype in sorted(samplers.items()):
                    gtype = {"2d": "sampler2D", "cube": "samplerCube", "3d": "sampler3D"}[stype]
                    lines.append(f"layout(set = 0, binding = {2 + sreg}) uniform {gtype} u_s{sreg};")
    lines.append("")

    # Stage I/O declarations
    if not is_ps:
        for loc, rnum, name in sorted(vs_in_decls):
            lines.append(f"layout(location = {loc}) in vec4 {name};")
        for loc, name in sorted(used_out_locs.items()):
            lines.append(f"layout(location = {loc}) out vec4 {name};")
    else:
        all_ps_locs = {}
        for rnum, (loc, name) in ps_in_map.items():
            all_ps_locs[loc] = name
        for tnum, (loc, name) in ps_t_map.items():
            all_ps_locs[loc] = name
        for loc, name in sorted(all_ps_locs.items()):
            lines.append(f"layout(location = {loc}) in vec4 {name};")
        for oc in sorted(ps_color_outs):
            lines.append(f"layout(location = {oc}) out vec4 _out_c{oc};")
    lines.append("")

    # Baked def / defi constants
    for rnum, vals in sorted(defs_f.items()):
        cs = ", ".join(fmt_float(v) for v in vals)
        lines.append(f"const vec4 _def_c{rnum} = vec4({cs});")
    for rnum, vals in sorted(defs_i.items()):
        cs = ", ".join(str(v) for v in vals)
        lines.append(f"const ivec4 _def_i{rnum} = ivec4({cs});")
    if defs_f or defs_i:
        lines.append("")

    # Safe math helpers (FP32)
    if 6 in ops_used:
        lines.append("float ps_rcp(float x) {")
        lines.append("#if PS_VK_SAFE_MATH")
        lines.append("    return (x == 0.0) ? 0.0 : (1.0 / x);")
        lines.append("#else")
        lines.append("    return 1.0 / x;")
        lines.append("#endif")
        lines.append("}")
    if 7 in ops_used or 36 in ops_used:
        lines.append("float ps_rsq(float x) {")
        lines.append("    float ax = abs(x);")
        lines.append("#if PS_VK_SAFE_MATH")
        lines.append("    return (ax == 0.0) ? 0.0 : inversesqrt(ax);")
        lines.append("#else")
        lines.append("    return inversesqrt(ax);")
        lines.append("#endif")
        lines.append("}")
    if 32 in ops_used or 16 in ops_used:
        lines.append("float ps_pow(float b, float e) {")
        lines.append("    float ab = abs(b);")
        lines.append("#if PS_VK_SAFE_MATH")
        lines.append("    if (ab == 0.0) return (e == 0.0) ? 1.0 : 0.0;")
        lines.append("#endif")
        lines.append("    return pow(ab, e);")
        lines.append("}")
    if 15 in ops_used or 79 in ops_used:
        lines.append("float ps_log(float x) {")
        lines.append("    float ax = abs(x);")
        lines.append("#if PS_VK_SAFE_MATH")
        lines.append("    return (ax == 0.0) ? -3.4028234e38 : log2(ax);")
        lines.append("#else")
        lines.append("    return log2(ax);")
        lines.append("#endif")
        lines.append("}")
    if 16 in ops_used:
        lines.append("vec4 ps_lit(vec4 s) {")
        lines.append("    float pw = clamp(s.w, -127.9961, 127.9961);")
        lines.append("    float z = (s.x >= 0.0 && s.y >= 0.0) ? ps_pow(max(s.y, 0.0), pw) : 0.0;")
        lines.append("    return vec4(1.0, max(s.x, 0.0), z, 1.0);")
        lines.append("}")
    if 36 in ops_used and is_ps and enable_fp16 and any(is_fp16_ins):
        lines.append("f16vec3 ps_nrm16(f16vec3 v) {")
        lines.append("    float d = dot(vec3(v), vec3(v));")
        lines.append("    return f16vec3((d > 0.0) ? (vec3(v) * inversesqrt(d)) : vec3(0.0));")
        lines.append("}")
    if uses_a0:
        lines.append("ivec4 ps_mova(vec4 v) { return ivec4(floor(v + 0.5)); }")
    lines.append("")

    def const_expr(rnum: int, rel: tuple[int, int, int] | None) -> str:
        if rel is None and rnum in defs_f:
            return f"_def_c{rnum}"
        arr = "ps_c" if is_ps else "vs_c"
        if rel is None:
            return f"{arr}[{min(rnum, num_c_regs - 1)}]"
        _, _, rcomp = rel
        acomp = SWZ_CH[rcomp]
        return f"{arr}[clamp({rnum} + a0.{acomp}, 0, {num_c_regs - 1})]"

    def reg_base_expr(rtype: int, rnum: int, rel: tuple[int, int, int] | None) -> tuple[str, bool]:
        """Returns (glsl_vec4_expr, is_native_f16)."""
        if rtype == 0:
            return (f"r{rnum}", rnum in native_f16_regs)
        if rtype == 1:
            if not is_ps:
                return (f"_in_v{rnum}", False)
            return (ps_in_map[rnum][1], False)
        if rtype == 2:
            return (const_expr(rnum, rel), False)
        if rtype == 3:
            if is_ps:
                return (ps_t_map[rnum][1], False)
            return ("vec4(a0)", False)
        if rtype == 4 and not is_ps:
            return (vs_out_map[(rtype, rnum)][1], False)
        if rtype in (5, 6) and not is_ps:
            return (vs_out_map[(rtype, rnum)][1], False)
        if rtype == 8 and is_ps:
            return (f"oC{rnum}", False)
        if rtype == 9 and is_ps:
            return ("vec4(_oDepth)", False)
        if rtype == 17 and is_ps:
            return ("gl_FragCoord" if rnum == 0 else "vec4(gl_FrontFacing ? 1.0 : -1.0)", False)
        raise ValueError(f"{sid}: unexpected register rtype={rtype} num={rnum}")

    def read_src_vec(src: dict[str, Any], lane_idxs: list[int], want_fp16: bool) -> str:
        base, is_f16 = reg_base_expr(src["rtype"], src["rnum"], src["rel"])
        sw = swz_str(src["swz"])
        sel = "".join(sw[i] for i in lane_idxs)
        expr = f"{base}.{sel}"
        if want_fp16:
            if not is_f16:
                expr = f"{vec_type(len(lane_idxs), True)}({expr})"
            expr = apply_src_mod_f16(expr, src["mod"])
        else:
            if is_f16:
                expr = f"{vec_type(len(lane_idxs), False)}({expr})"
            expr = apply_src_mod(expr, src["mod"])
        return expr

    def read_src_scalar(src: dict[str, Any], comp_pos: int, want_fp16: bool) -> str:
        return read_src_vec(src, [comp_pos], want_fp16)

    def write_dst(dst: dict[str, Any], expr: str, expr_is_f16: bool, indent: str) -> str:
        rtype, rnum = dst["rtype"], dst["rnum"]
        midx = mask_indices(dst["mask"])
        n = len(midx)
        ms = "".join(SWZ_CH[i] for i in midx)

        if rtype == 9:  # oDepth (always scalar FP32)
            val = f"float({expr})" if expr_is_f16 else expr
            if n > 1:
                val = f"({val}).x"
            return f"{indent}_oDepth = {val};"
        if rtype == 3 and not is_ps:  # a0
            if n == 1:
                return f"{indent}a0.{ms} = ps_mova(vec4({expr})).x;"
            return f"{indent}a0.{ms} = ps_mova(vec4({expr}, 0.0, 0.0, 0.0).{ 'x'*max(0,0) + SWZ_CH[:n] + 'x'*(4-n) }).{ms};" if n < 4 else f"{indent}a0 = ps_mova({expr});"

        target_name, target_f16 = reg_base_expr(rtype, rnum, dst["rel"])
        if dst["shift"] != 0:
            fac = fmt_float(2.0 ** dst["shift"])
            expr = f"(({expr}) * {'float16_t(' + fac + ')' if expr_is_f16 else fac})"
        if dst["sat"]:
            lo = f"{vec_type(n, expr_is_f16)}(0.0)"
            hi = f"{vec_type(n, expr_is_f16)}(1.0)"
            expr = f"clamp({expr}, {lo}, {hi})"

        if expr_is_f16 and not target_f16:
            expr = f"{vec_type(n, False)}({expr})"
        elif (not expr_is_f16) and target_f16:
            expr = f"{vec_type(n, True)}({expr})"

        if n == 4:
            return f"{indent}{target_name} = {expr};"
        return f"{indent}{target_name}.{ms} = {expr};"

    def sampler_expr(sreg: int, stype: str, coord_expr: str, bias_expr: str | None) -> str:
        if bindless:
            g_arr = {"2d": "g_tex2d", "cube": "g_texcube", "3d": "g_tex3d"}[stype]
            g_ctor = {"2d": "sampler2D", "cube": "samplerCube", "3d": "sampler3D"}[stype]
            ti_expr = f"pc.tex_idx[{sreg // 4}].{SWZ_CH[sreg % 4]}"
            si_expr = f"pc.samp_idx[{sreg // 4}].{SWZ_CH[sreg % 4]}"
            smp = f"{g_ctor}({g_arr}[{ti_expr}], g_samp[{si_expr}])"
        else:
            smp = f"u_s{sreg}"
        if bias_expr is not None:
            return f"texture({smp}, {coord_expr}, {bias_expr})"
        return f"texture({smp}, {coord_expr})"

    # Begin main()
    lines.append("void main() {")
    for r in sorted(temp_regs):
        if r in native_f16_regs:
            lines.append(f"    f16vec4 r{r} = f16vec4(0.0);")
        else:
            lines.append(f"    vec4 r{r} = vec4(0.0);")
    if uses_a0:
        lines.append("    ivec4 a0 = ivec4(0);")
    if not is_ps:
        lines.append("    vec4 _oPos = vec4(0.0, 0.0, 0.0, 1.0);")
        for loc, name in sorted(used_out_locs.items()):
            lines.append(f"    {name} = vec4(0.0);")
    else:
        for oc in sorted(ps_color_outs):
            lines.append(f"    vec4 oC{oc} = vec4(0.0);")
        if writes_depth:
            lines.append("    float _oDepth = 0.0;")

    indent_lvl = 1
    rep_counter = 0

    for i, ins in enumerate(instrs):
        op = ins["op"]
        dst = ins["dst"]
        srcs = ins["srcs"]
        fp16 = is_fp16_ins[i]

        # Open VOLUMEMAP guard if enabled
        if vol_guard is not None and i == vol_guard["start"]:
            lines.append("#if PS_VK_GUARD_VOL")
            if vol_guard["kind"] == "pre_cmp":
                gr = vol_guard["gate_reg"]
                gc = SWZ_CH[vol_guard["gate_comp"]]
                lines.append(f"{'    ' * indent_lvl}if ((-float(r{gr}.{gc})) >= 0.0) {{")
            else:
                wr = vol_guard["weight_reg"]
                wc = SWZ_CH[vol_guard["weight_comp"]]
                er = vol_guard["eps_reg"]
                ec = SWZ_CH[vol_guard["eps_comp"]]
                wname = ps_in_map[wr][1]
                lines.append(f"{'    ' * indent_lvl}if (({wname}.{wc} + _def_c{er}.{ec}) >= 0.0) {{")
            lines.append("#endif")
            indent_lvl += 1

        ind = "    " * indent_lvl

        if op == 0:  # nop
            continue
        if op == 38:  # rep iX
            ir = srcs[0]["rnum"]
            rep_counter += 1
            lines.append(f"{ind}for (int _rep{rep_counter} = 0; _rep{rep_counter} < _def_i{ir}.x; ++_rep{rep_counter}) {{")
            indent_lvl += 1
            continue
        if op == 39:  # endrep
            indent_lvl = max(1, indent_lvl - 1)
            lines.append(f"{'    ' * indent_lvl}}}")
            continue
        if op == 65:  # texkill (operand encoded in dst token slot)
            ktgt = dst if dst is not None else srcs[0]
            kbase, kf16 = reg_base_expr(ktgt["rtype"], ktgt["rnum"], ktgt["rel"])
            c_expr = f"vec3({kbase}.xyz)" if kf16 else f"{kbase}.xyz"
            lines.append(f"{ind}if (any(lessThan({c_expr}, vec3(0.0)))) discard;")
            continue

        midx = mask_indices(dst["mask"])
        if dst["rtype"] == 9:  # oDepth is always scalar float (D3D9 mask may be 0xF)
            midx = [0]
        n = len(midx)
        vt = vec_type(n, fp16)

        if op == 46:  # mova
            s_expr = read_src_vec(srcs[0], midx, False)
            ms = "".join(SWZ_CH[c] for c in midx)
            if n == 1:
                lines.append(f"{ind}a0.{ms} = int(floor({s_expr} + 0.5));")
            else:
                lines.append(f"{ind}a0.{ms} = ivec{n}(floor({s_expr} + 0.5));")
            continue

        if op == 1:  # mov
            # Preserve SM1.1 `mov a0.x, r1.y`
            if dst["rtype"] == 3 and not is_ps:
                s_expr = read_src_vec(srcs[0], midx, False)
                ms = "".join(SWZ_CH[c] for c in midx)
                if n == 1:
                    lines.append(f"{ind}a0.{ms} = int(floor({s_expr} + 0.5));")
                else:
                    lines.append(f"{ind}a0.{ms} = ivec{n}(floor({s_expr} + 0.5));")
                continue
            expr = read_src_vec(srcs[0], midx, fp16)
        elif op == 2:  # add
            expr = f"({read_src_vec(srcs[0], midx, fp16)} + {read_src_vec(srcs[1], midx, fp16)})"
        elif op == 3:  # sub
            expr = f"({read_src_vec(srcs[0], midx, fp16)} - {read_src_vec(srcs[1], midx, fp16)})"
        elif op == 4:  # mad
            expr = f"({read_src_vec(srcs[0], midx, fp16)} * {read_src_vec(srcs[1], midx, fp16)} + {read_src_vec(srcs[2], midx, fp16)})"
        elif op == 5:  # mul
            expr = f"({read_src_vec(srcs[0], midx, fp16)} * {read_src_vec(srcs[1], midx, fp16)})"
        elif op == 6:  # rcp (always FP32)
            s = read_src_scalar(srcs[0], 0, False)
            expr = f"ps_rcp({s})" if n == 1 else f"vec{n}(ps_rcp({s}))"
            fp16 = False
        elif op == 7:  # rsq (always FP32)
            s = read_src_scalar(srcs[0], 0, False)
            expr = f"ps_rsq({s})" if n == 1 else f"vec{n}(ps_rsq({s}))"
            fp16 = False
        elif op == 8:  # dp3
            d = f"dot({read_src_vec(srcs[0], [0,1,2], fp16)}, {read_src_vec(srcs[1], [0,1,2], fp16)})"
            expr = d if n == 1 else f"{vt}({d})"
        elif op == 9:  # dp4
            d = f"dot({read_src_vec(srcs[0], [0,1,2,3], fp16)}, {read_src_vec(srcs[1], [0,1,2,3], fp16)})"
            expr = d if n == 1 else f"{vt}({d})"
        elif op == 90:  # dp2add
            d = f"(dot({read_src_vec(srcs[0], [0,1], fp16)}, {read_src_vec(srcs[1], [0,1], fp16)}) + {read_src_scalar(srcs[2], 0, fp16)})"
            expr = d if n == 1 else f"{vt}({d})"
        elif op == 10:  # min
            expr = f"min({read_src_vec(srcs[0], midx, fp16)}, {read_src_vec(srcs[1], midx, fp16)})"
        elif op == 11:  # max
            expr = f"max({read_src_vec(srcs[0], midx, fp16)}, {read_src_vec(srcs[1], midx, fp16)})"
        elif op == 12:  # slt
            a = read_src_vec(srcs[0], midx, fp16)
            b = read_src_vec(srcs[1], midx, fp16)
            if n == 1:
                expr = f"(({a} < {b}) ? {vec_type(1, fp16)}(1.0) : {vec_type(1, fp16)}(0.0))"
            else:
                expr = f"{vt}(lessThan({a}, {b}))"
        elif op == 13:  # sge
            a = read_src_vec(srcs[0], midx, fp16)
            b = read_src_vec(srcs[1], midx, fp16)
            if n == 1:
                expr = f"(({a} >= {b}) ? {vec_type(1, fp16)}(1.0) : {vec_type(1, fp16)}(0.0))"
            else:
                expr = f"{vt}(greaterThanEqual({a}, {b}))"
        elif op in (14, 78):  # exp / expp (FP32)
            s = read_src_scalar(srcs[0], 0, False)
            expr = f"exp2({s})" if n == 1 else f"vec{n}(exp2({s}))"
            fp16 = False
        elif op in (15, 79):  # log / logp (FP32)
            s = read_src_scalar(srcs[0], 0, False)
            expr = f"ps_log({s})" if n == 1 else f"vec{n}(ps_log({s}))"
            fp16 = False
        elif op == 16:  # lit (FP32)
            lval = f"ps_lit({read_src_vec(srcs[0], [0,1,2,3], False)})"
            expr = lval if n == 4 else f"{lval}.{''.join(SWZ_CH[c] for c in midx)}"
            fp16 = False
        elif op == 18:  # lrp: mix(src2, src1, src0)
            expr = f"mix({read_src_vec(srcs[2], midx, fp16)}, {read_src_vec(srcs[1], midx, fp16)}, {read_src_vec(srcs[0], midx, fp16)})"
        elif op == 19:  # frc
            expr = f"fract({read_src_vec(srcs[0], midx, fp16)})"
        elif op == 32:  # pow (FP32)
            p = f"ps_pow({read_src_scalar(srcs[0], 0, False)}, {read_src_scalar(srcs[1], 0, False)})"
            expr = p if n == 1 else f"vec{n}({p})"
            fp16 = False
        elif op == 35:  # abs
            expr = f"abs({read_src_vec(srcs[0], midx, fp16)})"
        elif op == 36:  # nrm
            if fp16:
                v3 = read_src_vec(srcs[0], [0, 1, 2], True)
                if midx == [0, 1, 2]:
                    expr = f"ps_nrm16({v3})"
                else:
                    lines.append(f"{ind}vec3 _nrm_s = {read_src_vec(srcs[0], [0,1,2], False)};")
                    lines.append(f"{ind}vec4 _nrm_v = {read_src_vec(srcs[0], [0,1,2,3], False)} * ps_rsq(dot(_nrm_s, _nrm_s));")
                    expr = f"_nrm_v.{''.join(SWZ_CH[c] for c in midx)}"
                    fp16 = False
            else:
                v3 = read_src_vec(srcs[0], [0, 1, 2], False)
                lines.append(f"{ind}vec3 _nrm_s_{i} = {v3};")
                lines.append(f"{ind}vec4 _nrm_v_{i} = {read_src_vec(srcs[0], [0,1,2,3], False)} * ps_rsq(dot(_nrm_s_{i}, _nrm_s_{i}));")
                expr = f"_nrm_v_{i}.{''.join(SWZ_CH[c] for c in midx)}"
        elif op == 37:  # sincos (FP32)
            ang = read_src_scalar(srcs[0], 0, False)
            parts = []
            for c in midx:
                if c == 0: parts.append(f"cos({ang})")
                elif c == 1: parts.append(f"sin({ang})")
                elif c == 2: parts.append("0.0")
                else: parts.append("1.0")
            expr = parts[0] if n == 1 else f"vec{n}({', '.join(parts)})"
            fp16 = False
        elif op == 88:  # cmp: (src0 >= 0) ? src1 : src2
            c0 = read_src_vec(srcs[0], midx, fp16)
            s1 = read_src_vec(srcs[1], midx, fp16)
            s2 = read_src_vec(srcs[2], midx, fp16)
            if n == 1:
                expr = f"(({c0} >= {vec_type(1, fp16)}(0.0)) ? ({s1}) : ({s2}))"
            else:
                expr = f"mix({s2}, {s1}, {vt}(greaterThanEqual({c0}, {vt}(0.0))))"
        elif op == 91:  # dsx (FP32)
            expr = f"dFdx({read_src_vec(srcs[0], midx, False)})"
            fp16 = False
        elif op == 92:  # dsy (FP32)
            expr = f"dFdy({read_src_vec(srcs[0], midx, False)})"
            fp16 = False
        elif op == 66:  # texld / texldb
            sreg = srcs[1]["rnum"]
            stype = samplers.get(sreg, "2d")
            coord_lanes = [0, 1] if stype == "2d" else [0, 1, 2]
            coord_e = read_src_vec(srcs[0], coord_lanes, False)
            bias_e = read_src_scalar(srcs[0], 3, False) if ins["spec"] == 2 else None
            tex_e = sampler_expr(sreg, stype, coord_e, bias_e)
            if fp16:
                tex_e = f"f16vec4({tex_e})"
            expr = tex_e if n == 4 else f"({tex_e}).{''.join(SWZ_CH[c] for c in midx)}"
        else:
            raise NotImplementedError(f"{sid}: unsupported opcode {op}")

        lines.append(write_dst(dst, expr, fp16, ind))

        if vol_guard is not None and i == vol_guard["end"]:
            indent_lvl = max(1, indent_lvl - 1)
            lines.append("#if PS_VK_GUARD_VOL")
            lines.append(f"{'    ' * indent_lvl}}}")
            lines.append("#endif")

    # Stage epilogue
    if not is_ps:
        lines.append("    gl_Position = _oPos;")
    else:
        if 0 in ps_color_outs and enable_alpha_test:
            lines.append("    uint _at = pc.alpha_cfg.x;")
            lines.append("    if ((_at & 1u) != 0u) {")
            lines.append("        uint _af = (_at >> 1u) & 15u;")
            lines.append("        float _ar = float((_at >> 8u) & 255u) / 255.0;")
            lines.append("        float _av = oC0.a;")
            lines.append("        bool _ok = (_af == 8u) || (_af == 2u && _av < _ar) || (_af == 3u && _av == _ar) || (_af == 4u && _av <= _ar) || (_af == 5u && _av > _ar) || (_af == 6u && _av != _ar) || (_af == 7u && _av >= _ar);")
            lines.append("        if (!_ok) discard;")
            lines.append("    }")
        for oc in sorted(ps_color_outs):
            lines.append(f"    _out_c{oc} = oC{oc};")
        if writes_depth:
            lines.append("    gl_FragDepth = clamp(_oDepth, 0.0, 1.0);")
    lines.append("}")
    lines.append("")

    info = {
        "stage": "ps" if is_ps else "vs",
        "profile": meta["profile"],
        "c_regs": num_c_regs,
        "uses_relative_addr": use_rel,
        "samplers": {str(k): v for k, v in sorted(samplers.items())},
        "vs_inputs": {str(loc): rnum for loc, rnum, _ in vs_in_decls} if not is_ps else {},
        "mrt_count": len(ps_color_outs) if is_ps else 0,
        "writes_depth": writes_depth,
        "uses_discard": uses_discard,
        "vol_guard_kind": vol_guard["kind"] if vol_guard else "none",
        "fp16_ops": sum(1 for x in is_fp16_ins if x),
        "fp32_ops": sum(1 for x in is_fp16_ins if not x),
        "native_f16_temps": len(native_f16_regs),
    }
    return "\n".join(lines), info


def compile_one(job: tuple[str, str, str, str]) -> tuple[bool, str, int]:
    sid, glsl_path, spv_path, target_env = job
    rc = subprocess.run(
        [GLSLC, f"--target-env={target_env}", "-O", glsl_path, "-o", spv_path],
        capture_output=True, text=True,
    )
    if rc.returncode != 0:
        return False, f"glslc FAIL {sid} ({target_env}): {rc.stderr.strip()}", 0
    rv = subprocess.run(
        [SPIRV_VAL, "--target-env", target_env, spv_path],
        capture_output=True, text=True,
    )
    if rv.returncode != 0:
        return False, f"spirv-val FAIL {sid} ({target_env}): {rv.stderr.strip()}", 0
    return True, sid, os.path.getsize(spv_path)


def main() -> int:
    with open(MANIFEST_PATH, "r", encoding="utf-8") as f:
        manifest = json.load(f)
    shaders = manifest["shaders"]

    configs = [
        ("fp32_fallback", False, False, False, "vulkan1.1"),
        ("fp32_bindless", True,  False, False, "vulkan1.3"),
        ("fp16_bindless", True,  True,  True,  "vulkan1.3"),
    ]

    index: dict[str, Any] = {
        "schema_version": 1,
        "total_shaders": len(shaders),
        "packs": {},
        "shaders": {},
    }

    for pack_name, bindless, enable_fp16, enable_vol_guard, target_env in configs:
        glsl_dir = os.path.join(GEN_DIR, f"glsl_{pack_name}")
        spv_dir = os.path.join(GEN_DIR, f"spv_{pack_name}")
        os.makedirs(glsl_dir, exist_ok=True)
        os.makedirs(spv_dir, exist_ok=True)

        jobs = []
        vol_guarded = []
        fp16_shader_count = 0
        total_fp16_ops = 0
        total_fp32_ops = 0

        for sid, meta in sorted(shaders.items()):
            ext = ".frag" if meta["stage"] == "ps" else ".vert"
            glsl_src, info = translate_shader(sid, meta, bindless, enable_fp16, enable_vol_guard)
            glsl_path = os.path.join(glsl_dir, meta["file_stem"] + ext)
            spv_path = os.path.join(spv_dir, meta["file_stem"] + ".spv")
            with open(glsl_path, "w", encoding="utf-8") as gf:
                gf.write(glsl_src)
            jobs.append((sid, glsl_path, spv_path, target_env))

            if info["vol_guard_kind"] != "none":
                vol_guarded.append((sid, info["vol_guard_kind"]))
            if info["fp16_ops"] > 0:
                fp16_shader_count += 1
            total_fp16_ops += info["fp16_ops"]
            total_fp32_ops += info["fp32_ops"]

            rec = index["shaders"].setdefault(sid, {
                "file_stem": meta["file_stem"],
                "sha1_dxvk": meta["sha1_dxvk"],
                "stage": info["stage"],
                "profile": info["profile"],
                "c_regs": info["c_regs"],
                "uses_relative_addr": info["uses_relative_addr"],
                "samplers": info["samplers"],
                "vs_inputs": info["vs_inputs"],
                "mrt_count": info["mrt_count"],
                "writes_depth": info["writes_depth"],
                "uses_discard": info["uses_discard"],
                "packs": {},
            })
            rec["packs"][pack_name] = {
                "spv": f"spv_{pack_name}/{meta['file_stem']}.spv",
                "vol_guard_kind": info["vol_guard_kind"],
                "fp16_ops": info["fp16_ops"],
                "fp32_ops": info["fp32_ops"],
                "native_f16_temps": info["native_f16_temps"],
            }

        ok_cnt = 0
        fail_msgs = []
        total_spv_bytes = 0
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
            for ok, msg, sz in ex.map(compile_one, jobs):
                if ok:
                    ok_cnt += 1
                    total_spv_bytes += sz
                    index["shaders"][msg]["packs"][pack_name]["spv_bytes"] = sz
                else:
                    fail_msgs.append(msg)

        print(
            f"[{pack_name}] {ok_cnt}/{len(jobs)} validated ({target_env}), "
            f"spv_total={total_spv_bytes} B, fp16_shaders={fp16_shader_count}, "
            f"fp16_ops={total_fp16_ops}, fp32_ops={total_fp32_ops}, "
            f"vol_guarded={len(vol_guarded)}"
        )
        if vol_guarded:
            print(f"  vol_guarded: {vol_guarded}")
        if fail_msgs:
            for m in fail_msgs[:15]:
                print(" ", m)
            if len(fail_msgs) > 15:
                print(f"  ... and {len(fail_msgs) - 15} more failures")
            return 1

        index["packs"][pack_name] = {
            "target_env": target_env,
            "bindless": bindless,
            "fp16_enabled": enable_fp16,
            "vol_guard_enabled": enable_vol_guard,
            "validated": ok_cnt,
            "total": len(jobs),
            "spv_total_bytes": total_spv_bytes,
            "fp16_shaders": fp16_shader_count,
            "total_fp16_ops": total_fp16_ops,
            "total_fp32_ops": total_fp32_ops,
            "vol_guarded": vol_guarded,
        }

    idx_path = os.path.join(GEN_DIR, "shader_pack_index.json")
    with open(idx_path, "w", encoding="utf-8") as f:
        json.dump(index, f, indent=2)
    print(f"Wrote {idx_path} ({os.path.getsize(idx_path)} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
