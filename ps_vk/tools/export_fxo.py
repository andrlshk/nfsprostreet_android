#!/usr/bin/env python3
"""
Phase 0 exporter and analyzer for NFS ProStreet (fx_2_0 -> ps_vk manifest).

Parses all 34 IDI_*_FX.fxo files extracted from nfs.exe, decodes every SM1.x/2.0/3.0
vertex and pixel shader (matching DXSO rules in dxvk-source/src/dxso/), validates SHA-1
keys against DXVK runtime logs, and emits:
  - generated/shaders/{vs,ps}_<sha1_12>.dxso
  - generated/disasm/{vs,ps}_<sha1_12>.asm
  - generated/manifest.json   (descriptor/bindless metadata + pass liveness + fp16 audit)
  - generated/report_phase0.md (concise summary + annotated disasm for #08/#07/#13/#17)
"""

from __future__ import annotations

import collections
import glob
import hashlib
import json
import math
import os
import re
import struct
import sys
from typing import Any

ROOT = r"C:\Project\nfsps-android"
FXO_DIR = os.path.join(ROOT, "work", "shaders")
OUT_DIR = os.path.join(ROOT, "ps_vk", "generated")
SHADERS_DIR = os.path.join(OUT_DIR, "shaders")
DISASM_DIR = os.path.join(OUT_DIR, "disasm")

LOG_PATHS = [
    os.path.join(ROOT, "work", "v1010_nfsps_on.log"),
    os.path.join(ROOT, "work", "v1012_nfsps_on.log"),
    os.path.join(ROOT, "work", "v1013_nfsps_on.log"),
]

FX_MAGIC = 0xFEFF0901

# Exact fx_2_0 render-state map from d3dx_effect.c (extracted from d3dx9_36.dll;
# fixes MS typos op 89 -> 186 D3DRS_CCW_STENCILFAIL, op 102 -> 209 D3DRS_BLENDOPALPHA).
RS_MAP = [
    #  0..7
    7, 8, 9, 14, 15, 16, 19, 20,
    #  8..15
    22, 23, 24, 25, 26, 27, 28, 29,
    # 16..23
    34, 35, 36, 37, 38, 48, 52, 53,
    # 24..31
    54, 55, 56, 57, 58, 59, 60, 128,
    # 32..39
    129, 130, 131, 132, 133, 134, 135, 198,
    # 40..47
    199, 200, 201, 202, 203, 204, 205, 136,
    # 48..55
    137, 139, 140, 141, 142, 143, 145, 146,
    # 56..63
    147, 148, 151, 152, 154, 155, 166, 156,
    # 64..71
    157, 158, 159, 160, 161, 162, 163, 165,
    # 72..79
    167, 168, 170, 171, 172, 173, 174, 175,
    # 80..87
    176, 178, 179, 180, 181, 182, 183, 184,
    # 88..95
    185, 186, 187, 188, 189, 190, 191, 192,
    # 96..102
    193, 194, 195, 206, 207, 208, 209,
]

RS_NAMES = {
    7: "ZENABLE", 8: "FILLMODE", 9: "SHADEMODE", 14: "ZWRITEENABLE",
    15: "ALPHATESTENABLE", 16: "LASTPIXEL", 19: "SRCBLEND", 20: "DESTBLEND",
    22: "CULLMODE", 23: "ZFUNC", 24: "ALPHAREF", 25: "ALPHAFUNC",
    26: "DITHERENABLE", 27: "ALPHABLENDENABLE", 28: "FOGENABLE", 29: "SPECULARENABLE",
    52: "STENCILENABLE", 53: "STENCILFAIL", 54: "STENCILZFAIL", 55: "STENCILPASS",
    56: "STENCILFUNC", 57: "STENCILREF", 58: "STENCILMASK", 59: "STENCILWRITEMASK",
    168: "COLORWRITEENABLE", 171: "BLENDOP", 174: "SCISSORTESTENABLE",
    206: "SEPARATEALPHABLENDENABLE", 207: "SRCBLENDALPHA", 208: "DESTBLENDALPHA",
    209: "BLENDOPALPHA",
}

SAMP_STATE_NAMES = {
    1: "ADDRESSU", 2: "ADDRESSV", 3: "ADDRESSW", 4: "BORDERCOLOR",
    5: "MAGFILTER", 6: "MINFILTER", 7: "MIPFILTER", 8: "MIPMAPLODBIAS",
    9: "MAXMIPLEVEL", 10: "MAXANISOTROPY", 11: "SRGBTEXTURE",
    12: "ELEMENTINDEX", 13: "DMAPOFFSET",
}

OP_NAMES = {
    0: "nop", 1: "mov", 2: "add", 3: "sub", 4: "mad", 5: "mul",
    6: "rcp", 7: "rsq", 8: "dp3", 9: "dp4", 10: "min", 11: "max",
    12: "slt", 13: "sge", 14: "exp", 15: "log", 16: "lit", 17: "dst",
    18: "lrp", 19: "frc", 20: "m4x4", 21: "m4x3", 22: "m3x4", 23: "m3x3",
    24: "m3x2", 25: "call", 26: "callnz", 27: "loop", 28: "ret",
    29: "endloop", 30: "label", 31: "dcl", 32: "pow", 33: "crs",
    34: "sgn", 35: "abs", 36: "nrm", 37: "sincos", 38: "rep", 39: "endrep",
    40: "if", 41: "ifc", 42: "else", 43: "endif", 44: "break", 45: "breakc",
    46: "mova", 47: "defb", 48: "defi",
    64: "texcoord", 65: "texkill", 66: "texld", 67: "texbem", 68: "texbeml",
    69: "texreg2ar", 70: "texreg2gb", 71: "texm3x2pad", 72: "texm3x2tex",
    73: "texm3x3pad", 74: "texm3x3tex", 75: "reserved0", 76: "texm3x3spec",
    77: "texm3x3vspec", 78: "expp", 79: "logp", 80: "cnd", 81: "def",
    82: "texreg2rgb", 83: "texdp3tex", 84: "texm3x2depth", 85: "texdp3",
    86: "texm3x3", 87: "texdepth", 88: "cmp", 89: "bem", 90: "dp2add",
    91: "dsx", 92: "dsy", 93: "texldd", 94: "setp", 95: "texldl",
    96: "breakp", 0xFFFD: "phase", 0xFFFE: "comment", 0xFFFF: "end",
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
CMP_NAMES = {0: "never", 1: "gt", 2: "eq", 3: "ge", 4: "lt", 5: "ne", 6: "le", 7: "always"}
REG_MOD_FMT = {
    0: "{r}", 1: "-{r}", 2: "({r}-0.5)", 3: "-({r}-0.5)",
    4: "({r}*2-1)", 5: "-({r}*2-1)", 6: "(1-{r})", 7: "({r}*2)",
    8: "(-{r}*2)", 9: "({r}/{r}.z)", 10: "({r}/{r}.w)", 11: "|{r}|",
    12: "-|{r}|", 13: "!{r}",
}
SWZ_CH = "xyzw"

PRES_OP_NAMES = {
    0x100: "mov", 0x101: "neg", 0x103: "rcp", 0x104: "frc", 0x105: "exp2",
    0x106: "log2", 0x107: "rsq", 0x108: "sin", 0x109: "cos", 0x10A: "asin",
    0x10B: "acos", 0x10C: "atan",
    0x200: "min", 0x201: "max", 0x202: "slt", 0x203: "sge", 0x204: "add",
    0x205: "mul", 0x206: "atan2", 0x208: "div",
    0xA00: "min_s", 0xA01: "max_s", 0xA02: "slt_s", 0xA03: "sge_s",
    0xA04: "add_s", 0xA05: "mul_s", 0xA06: "atan2_s", 0xA08: "div_s",
    0x300: "cmp", 0x301: "cnd",
}


def u32(buf: bytes, off: int) -> int:
    return struct.unpack_from("<I", buf, off)[0]


def read_fx_string(buf: bytes, off: int) -> str:
    if off == 0:
        return ""
    o = 8 + off
    if o + 4 > len(buf):
        return ""
    n = u32(buf, o)
    if n > 4096 or o + 4 + n > len(buf):
        return ""
    raw = buf[o + 4 : o + 4 + n]
    if b"\x00" in raw:
        raw = raw[: raw.index(b"\x00")]
    return raw.decode("latin-1", errors="replace")


def read_typedef(buf: bytes, off: int) -> dict[str, Any]:
    o = 8 + off
    ptype = u32(buf, o)
    pcls = u32(buf, o + 4)
    name = read_fx_string(buf, u32(buf, o + 8))
    sem = read_fx_string(buf, u32(buf, o + 12))
    elems = u32(buf, o + 16)
    cols = rows = 0
    if pcls <= 3:
        cols = u32(buf, o + 20)
        rows = u32(buf, o + 24)
    return {
        "type": ptype, "cls": pcls, "name": name, "sem": sem,
        "elements": elems, "rows": rows, "cols": cols,
    }


def read_state(buf: bytes, off: int) -> dict[str, Any]:
    op = u32(buf, off)
    idx = u32(buf, off + 4)
    td = read_typedef(buf, u32(buf, off + 8))
    val_off = u32(buf, off + 12)
    val = u32(buf, 8 + val_off) if 8 + val_off + 4 <= len(buf) else 0
    return {
        "op": op, "index": idx, "type": td["type"], "cls": td["cls"],
        "val": val, "kind": "const", "ref": None, "shader_id": None,
    }


def read_value(buf: bytes, toff: int, voff: int) -> dict[str, Any]:
    p = read_typedef(buf, toff)
    p["val_u32"] = None
    p["states"] = []
    p["is_blur"] = p["name"].lower() == "cvblurparams"
    p["is_bone_name"] = any(k in p["name"] for k in ("Blend", "blend", "Bone"))
    p["is_colmajor_mat4"] = (
        p["type"] == 3 and p["cls"] == 2 and p["rows"] == 4 and p["cols"] == 4
    )
    if p["cls"] <= 3:
        per = p["rows"] * p["cols"]
        ne = p["elements"] if p["elements"] else 1
        if 0 < per <= 16 and ne <= 4096:
            n = per * ne
            p["n"] = n
            if 8 + voff + 4 * n <= len(buf):
                p["val_u32"] = list(struct.unpack_from(f"<{n}I", buf, 8 + voff))
    elif p["cls"] == 4 and 10 <= p["type"] <= 14:
        o = 8 + voff
        nstates = u32(buf, o) if o + 4 <= len(buf) else 0
        if nstates <= 64:
            for i in range(nstates):
                p["states"].append(read_state(buf, o + 4 + 16 * i))
    return p


def parse_ctab(buf: bytes) -> list[dict[str, Any]]:
    if len(buf) < 20:
        return []
    cnt = u32(buf, 12)
    info = u32(buf, 16)
    if cnt > 256 or info + 20 * cnt > len(buf):
        return []
    out = []
    for k in range(cnt):
        ci = info + 20 * k
        nameo = u32(buf, ci)
        regset, reg, count = struct.unpack_from("<HHH", buf, ci + 4)
        typeo = u32(buf, ci + 12)
        if nameo >= len(buf) or typeo + 12 > len(buf):
            continue
        end = buf.find(b"\x00", nameo)
        name = buf[nameo : end if end != -1 else len(buf)].decode("latin-1", errors="replace")
        cls, ptype, rows, cols, elems = struct.unpack_from("<HHHHH", buf, typeo)
        out.append({
            "name": name, "regset": regset, "reg": reg, "count": count,
            "cls": cls, "type": ptype, "rows": rows, "cols": cols,
            "elements": elems, "is_uv_scale": name == "cfScaleUVs",
        })
    return out


def parse_pres(buf: bytes) -> dict[str, Any]:
    ndw = len(buf) // 4
    inputs: list[dict[str, Any]] = []
    lits: list[float] = []
    code_words: list[int] = []
    nins = 0
    ops: list[dict[str, Any]] = []
    unknown_ops: set[str] = set()
    i = 1
    while i < ndw:
        tok = u32(buf, 4 * i)
        if tok == 0x0000FFFF or (tok & 0xFFFF) != 0xFFFE:
            break
        ln = tok >> 16
        if ln == 0 or i + 1 + ln > ndw:
            break
        cid = u32(buf, 4 * (i + 1))
        body = buf[4 * (i + 2) : 4 * (i + 1 + ln)]
        bdw = ln - 1
        if cid == 0x42415443:  # CTAB
            inputs = parse_ctab(body)
        elif cid == 0x54494C43 and bdw >= 1:  # CLIT
            cnt = u32(body, 0)
            if cnt and 1 + 2 * cnt <= bdw:
                lits = [float(x) for x in struct.unpack_from(f"<{cnt}d", body, 4)]
        elif cid == 0x434C5846 and bdw >= 1:  # FXLC
            nins = u32(body, 0)
            code_words = list(struct.unpack_from(f"<{bdw - 1}I", body, 4))
        i += 1 + ln

    PRES_OP_NAMES.update({0x500: "dot", 0x502: "zero", 0xD00: "dot3", 0xD01: "dot4"})

    def pres_inputs(op_code: int) -> int:
        grp = op_code >> 8
        if grp == 0x1: return 1
        if grp in (0x2, 0xA): return 2
        if grp == 0x3: return 3
        if grp == 0x5: return 1 if op_code == 0x502 else 2
        if grp == 0xD: return 6 if op_code == 0xD00 else 8
        return -1

    # Exact FXLC decode matching d3dx_effect.c pres_run/pres_arg
    p = 0
    for _ in range(nins):
        if p + 2 > len(code_words):
            break
        code = code_words[p]
        nargs = code_words[p + 1]
        op = (code & 0x7FF00000) >> 20
        ncomp = code & 0xFFFF
        p += 2
        nin = pres_inputs(op)
        if op not in PRES_OP_NAMES:
            unknown_ops.add(f"0x{op:x}")
        if nin < 0 or nargs != nin or nin > 8 or ncomp > 4:
            ops.append({"op": f"0x{op:x}", "name": f"unk_{op:x}(nargs={nargs},ncomp={ncomp})"})
            break
        ok = True
        for _a in range(nin + 1):
            if p + 3 > len(code_words):
                ok = False
                break
            if code_words[p] == 1:
                if p + 5 > len(code_words):
                    ok = False
                    break
                p += 5
            else:
                p += 3
        ops.append({"op": f"0x{op:x}", "name": PRES_OP_NAMES.get(op, f"unk_{op:x}")})
        if not ok:
            break

    return {
        "inputs": inputs, "num_literals": len(lits), "literals": lits[:32],
        "num_ins": nins, "code_dwords": len(code_words),
        "op_names": [o["name"] for o in ops],
        "unknown_ops": sorted(unknown_ops),
    }


def reg_name(rtype: int, num: int, is_ps: bool, major: int) -> str:
    if rtype == 0: return f"r{num}"
    if rtype == 1: return f"v{num}"
    if rtype == 2: return f"c{num}"
    if rtype == 3: return f"t{num}" if is_ps else f"a{num}"
    if rtype == 4:
        return {0: "oPos", 1: "oFog", 2: "oPts"}.get(num, f"oRast{num}")
    if rtype == 5: return f"oD{num}"
    if rtype == 6: return f"o{num}" if major >= 3 else f"oT{num}"
    if rtype == 7: return f"i{num}"
    if rtype == 8: return f"oC{num}"
    if rtype == 9: return "oDepth"
    if rtype == 10: return f"s{num}"
    if rtype == 11: return f"c{num + 2048}"
    if rtype == 12: return f"c{num + 4096}"
    if rtype == 13: return f"c{num + 6144}"
    if rtype == 14: return f"b{num}"
    if rtype == 15: return "aL"
    if rtype == 16: return f"rf{num}"
    if rtype == 17: return {0: "vPos", 1: "vFace"}.get(num, f"vMisc{num}")
    if rtype == 18: return f"l{num}"
    if rtype == 19: return f"p{num}"
    if rtype == 20: return f"pt{num}"
    return f"unk{rtype}_{num}"


def decode_base_reg(tok: int) -> tuple[int, int]:
    rtype = ((tok & 0x00001800) >> 8) | ((tok & 0x70000000) >> 28)
    num = tok & 0x000007FF
    return rtype, num


def fmt_swz(swz: int) -> str:
    c = "".join(SWZ_CH[(swz >> (2 * i)) & 3] for i in range(4))
    if c == "xyzw":
        return ""
    while len(c) > 1 and c[-1] == c[-2]:
        c = c[:-1]
    return "." + c


def fmt_mask(mask: int) -> str:
    if (mask & 0xF) == 0xF:
        return ""
    return "." + "".join(SWZ_CH[i] for i in range(4) if (mask & (1 << i)))


def decode_shader(bytecode: bytes, sampler_names_by_stage: dict[int, dict[str, Any]] | None = None) -> dict[str, Any]:
    if len(bytecode) < 8:
        raise ValueError("Truncated shader bytecode")
    ver = u32(bytecode, 0)
    is_ps = (ver >> 16) == 0xFFFF
    major = (ver >> 8) & 0xFF
    minor = ver & 0xFF
    stage = "ps" if is_ps else "vs"
    profile = f"{stage}_{major}_{minor}"

    ctab: list[dict[str, Any]] = []
    pres: dict[str, Any] | None = None
    dcls_in: list[dict[str, Any]] = []
    dcls_out: list[dict[str, Any]] = []
    dcls_samp: list[dict[str, Any]] = []
    defs: list[dict[str, Any]] = []
    op_hist: collections.Counter[str] = collections.Counter()
    disasm: list[str] = [f"{profile}"]

    idx = 1
    ndw = len(bytecode) // 4
    instrs: list[dict[str, Any]] = []
    end_idx = ndw

    flags = {
        "uses_texkill": False,
        "uses_oDepth": False,
        "uses_relative_addr": False,
        "uses_branch": False,
        "uses_loop": False,
        "uses_pred": False,
        "uses_texld_proj": False,
        "uses_texld_bias": False,
        "uses_texldd": False,
        "uses_texldl": False,
        "uses_pow": False,
        "uses_log": False,
        "uses_exp": False,
        "uses_rcp": False,
        "uses_rsq": False,
        "uses_nrm": False,
        "uses_lit": False,
        "uses_cmp": False,
        "uses_sincos": False,
        "uses_deriv": False,
        "uses_dp2add": False,
        "uses_vPos": False,
        "uses_vFace": False,
    }
    pp_dst_ops = 0
    total_alu_tex_ops = 0
    max_temp_reg = -1
    max_const_reg_ref = -1
    max_sampler_reg = -1

    while idx < ndw:
        tok = u32(bytecode, 4 * idx)
        op = tok & 0xFFFF
        if op == 0xFFFF:
            end_idx = idx + 1
            break
        if op == 0xFFFE:
            ln = (tok & 0x7FFF0000) >> 16
            cid = u32(bytecode, 4 * (idx + 1)) if ln >= 1 and idx + 1 < ndw else 0
            body = bytecode[4 * (idx + 2) : 4 * (idx + 1 + ln)]
            if cid == 0x42415443:
                ctab = parse_ctab(body)
            elif cid == 0x53455250:
                pres = parse_pres(body)
            idx += 1 + ln
            continue
        if op == 0xFFFD:
            disasm.append("phase")
            idx += 1
            continue

        predicated = bool(tok & (1 << 28))
        coissue = bool(tok & 0x40000000)
        spec = (tok >> 16) & 0xFF
        if major >= 2:
            ln = (tok >> 24) & 0xF
        else:
            ln = DEFAULT_OP_LEN.get(op, 0)
            if major == 1 and minor == 4 and op in (64, 66):
                ln += 1

        if idx + 1 + ln > ndw:
            disasm.append(f"; truncated op {op} at {idx}")
            break

        raw_args = [u32(bytecode, 4 * (idx + 1 + k)) for k in range(ln)]
        idx += 1 + ln
        oname = OP_NAMES.get(op, f"op_{op}")
        op_hist[oname] += 1

        if op == 31 and len(raw_args) >= 2:  # dcl
            dtok, rtok = raw_args[0], raw_args[1]
            rtype, rnum = decode_base_reg(rtok)
            centroid = bool(rtok & (4 << 20))
            pp = bool(rtok & (2 << 20))
            if rtype == 10:
                ttype = (dtok >> 27) & 0xF
                tname = TEX_TYPES.get(ttype, f"t{ttype}")
                dcls_samp.append({"reg": rnum, "type": tname, "centroid": centroid})
                max_sampler_reg = max(max_sampler_reg, rnum)
                disasm.append(f"dcl_{tname} s{rnum}")
            else:
                usage = dtok & 0xF
                uidx = (dtok >> 16) & 0xF
                uname = USAGE_NAMES.get(usage, f"U{usage}")
                rn = reg_name(rtype, rnum, is_ps, major)
                if rtype == 17:
                    if rnum == 0: flags["uses_vPos"] = True
                    if rnum == 1: flags["uses_vFace"] = True
                entry = {"reg": rn, "rtype": rtype, "rnum": rnum, "usage": uname, "index": uidx, "mask": fmt_mask((rtok >> 16) & 0xF), "centroid": centroid, "pp": pp}
                if rtype in (5, 6):
                    dcls_out.append(entry)
                else:
                    dcls_in.append(entry)
                if is_ps and major < 3:
                    disasm.append(f"dcl {rn}{entry['mask']}{' _centroid' if centroid else ''}")
                else:
                    disasm.append(f"dcl_{uname.lower()}{uidx if uidx else ''} {rn}{entry['mask']}{' _centroid' if centroid else ''}")
            continue

        if op in (81, 48, 47) and len(raw_args) >= 2:  # def / defi / defb
            rtype, rnum = decode_base_reg(raw_args[0])
            rn = reg_name(rtype, rnum, is_ps, major)
            if op == 81 and len(raw_args) >= 5:
                vals = list(struct.unpack("<4f", struct.pack("<4I", *raw_args[1:5])))
                defs.append({"kind": "f", "reg": rnum, "values": [round(v, 7) if math.isfinite(v) else str(v) for v in vals]})
                disasm.append(f"def {rn}, {', '.join(f'{v:g}' for v in vals)}")
            elif op == 48 and len(raw_args) >= 5:
                vals = list(struct.unpack("<4i", struct.pack("<4I", *raw_args[1:5])))
                defs.append({"kind": "i", "reg": rnum, "values": vals})
                disasm.append(f"defi {rn}, {', '.join(str(v) for v in vals)}")
            else:
                defs.append({"kind": "b", "reg": rnum, "values": [raw_args[1]]})
                disasm.append(f"defb {rn}, {raw_args[1]}")
            continue

        # Parse generic dst/src tokens matching dxso_decoder.cpp
        no_dst_ops = {40, 41, 38, 27, 45, 96}  # if, ifc, rep, loop, breakc, breakp
        k = 0
        dst_info = None
        pred_str = ""
        src_infos = []

        if op not in no_dst_ops and k < len(raw_args):
            dtok = raw_args[k]; k += 1
            rtype, rnum = decode_base_reg(dtok)
            mask = (dtok >> 16) & 0xF
            sat = bool(dtok & (1 << 20))
            pp = bool(dtok & (2 << 20))
            shift_raw = (dtok >> 24) & 0xF
            shift = (shift_raw & 7) - (shift_raw & 8)
            has_rel = bool(dtok & (1 << 13))
            rel_str = ""
            if has_rel:
                flags["uses_relative_addr"] = True
                if major >= 3 and k < len(raw_args):
                    rt2, rn2 = decode_base_reg(raw_args[k]); sw2 = (raw_args[k] >> 16) & 0xFF; k += 1
                    rel_str = f"[{reg_name(rt2, rn2, is_ps, major)}{fmt_swz(sw2)}]"
                else:
                    rel_str = "[a0.x]"
            if rtype == 0: max_temp_reg = max(max_temp_reg, rnum)
            if rtype == 9: flags["uses_oDepth"] = True
            if pp: pp_dst_ops += 1
            rn = reg_name(rtype, rnum, is_ps, major)
            dst_str = f"{rn}{rel_str}{fmt_mask(mask)}"
            dst_info = {"rtype": rtype, "rnum": rnum, "mask": mask, "sat": sat, "pp": pp, "shift": shift, "has_rel": has_rel, "text": dst_str}

        if predicated and k < len(raw_args):
            flags["uses_pred"] = True
            ptok = raw_args[k]; k += 1
            prt, prn = decode_base_reg(ptok)
            pswz = (ptok >> 16) & 0xFF
            pmod = (ptok >> 24) & 0xF
            pred_str = "(" + REG_MOD_FMT.get(pmod, "{r}").format(r=reg_name(prt, prn, is_ps, major) + fmt_swz(pswz)) + ") "

        while k < len(raw_args):
            stok = raw_args[k]; k += 1
            rtype, rnum = decode_base_reg(stok)
            swz = (stok >> 16) & 0xFF
            mod = (stok >> 24) & 0xF
            pp = bool(stok & (2 << 20))
            has_rel = bool(stok & (1 << 13))
            rel_str = ""
            if has_rel:
                flags["uses_relative_addr"] = True
                if major >= 2 and k < len(raw_args):
                    rt2, rn2 = decode_base_reg(raw_args[k]); sw2 = (raw_args[k] >> 16) & 0xFF; k += 1
                    rel_str = f"[{reg_name(rt2, rn2, is_ps, major)}{fmt_swz(sw2)}]"
                else:
                    rel_str = "[a0.x]"
            if rtype == 0: max_temp_reg = max(max_temp_reg, rnum)
            if rtype == 2 and not has_rel: max_const_reg_ref = max(max_const_reg_ref, rnum)
            if rtype == 10: max_sampler_reg = max(max_sampler_reg, rnum)
            if rtype == 17:
                if rnum == 0: flags["uses_vPos"] = True
                if rnum == 1: flags["uses_vFace"] = True
            rn = reg_name(rtype, rnum, is_ps, major)
            stext = REG_MOD_FMT.get(mod, "{r}").format(r=f"{rn}{rel_str}{fmt_swz(swz)}")
            src_infos.append({"rtype": rtype, "rnum": rnum, "swz": swz, "mod": mod, "pp": pp, "has_rel": has_rel, "text": stext})

        # Track semantic feature flags
        total_alu_tex_ops += 1
        if op == 65: flags["uses_texkill"] = True
        elif op == 66:
            if spec == 1: flags["uses_texld_proj"] = True; oname = "texldp"
            elif spec == 2: flags["uses_texld_bias"] = True; oname = "texldb"
        elif op == 93: flags["uses_texldd"] = True
        elif op == 95: flags["uses_texldl"] = True
        elif op == 32: flags["uses_pow"] = True
        elif op in (15, 79): flags["uses_log"] = True
        elif op in (14, 78): flags["uses_exp"] = True
        elif op == 6: flags["uses_rcp"] = True
        elif op == 7: flags["uses_rsq"] = True
        elif op == 36: flags["uses_nrm"] = True
        elif op == 16: flags["uses_lit"] = True
        elif op == 88: flags["uses_cmp"] = True
        elif op == 37: flags["uses_sincos"] = True
        elif op in (91, 92): flags["uses_deriv"] = True
        elif op == 90: flags["uses_dp2add"] = True
        elif op in (40, 41, 42, 43, 25, 26): flags["uses_branch"] = True
        elif op in (27, 29, 38, 39, 44, 45, 96): flags["uses_loop"] = True

        sfx = ""
        if op in (41, 45): sfx = f"_{CMP_NAMES.get(spec, spec)}"
        if dst_info:
            if dst_info["pp"]: sfx += "_pp"
            if dst_info["sat"]: sfx += "_sat"
            if dst_info["shift"]: sfx += f"_x{dst_info['shift']}"
        if coissue:
            pred_str = "+ " + pred_str

        args_txt = []
        if dst_info: args_txt.append(dst_info["text"])
        args_txt.extend(s["text"] for s in src_infos)
        line = f"{pred_str}{oname}{sfx}" + (" " + ", ".join(args_txt) if args_txt else "")
        disasm.append(line)
        instrs.append({
            "op": op, "name": oname, "dst": dst_info, "srcs": src_infos,
            "pred": predicated, "spec": spec, "text": line,
        })

    trimmed = bytecode[: end_idx * 4]
    sha1_trimmed = hashlib.sha1(trimmed).hexdigest()
    sha1_full = hashlib.sha1(bytecode).hexdigest()
    short_id = sha1_trimmed[:12]

    # Constant register bounds from CTAB + def + static refs
    max_ctab_c = -1
    samplers_ctab = []
    consts_ctab = []
    for k in ctab:
        if k["regset"] == 2:
            max_ctab_c = max(max_ctab_c, k["reg"] + max(k["count"], 1) - 1)
            consts_ctab.append(k)
        elif k["regset"] == 3:
            samplers_ctab.append(k)
            max_sampler_reg = max(max_sampler_reg, k["reg"])
    if flags["uses_relative_addr"]:
        max_const_reg = max(max_ctab_c, max_const_reg_ref, 255 if not is_ps else max_ctab_c)
    else:
        max_def_c = max((d["reg"] for d in defs if d["kind"] == "f"), default=-1)
        max_const_reg = max(max_ctab_c, max_const_reg_ref, max_def_c)

    # Relaxed precision / float16_t classification (especially critical for PS #08!)
    fp16_audit = None
    if is_ps:
        fp16_audit = classify_ps_fp16(instrs, ctab, dcls_samp, flags, pp_dst_ops, total_alu_tex_ops)

    return {
        "stage": stage,
        "profile": profile,
        "major": major,
        "minor": minor,
        "bytecode_bytes": len(trimmed),
        "raw_bytes": len(bytecode),
        "sha1_dxvk": sha1_trimmed,
        "sha1_dxvk_36": sha1_trimmed[:36],
        "sha1_full": sha1_full,
        "short_id": f"{stage.upper()}_{short_id}",
        "file_stem": f"{stage}_{short_id}",
        "instr_count": total_alu_tex_ops,
        "op_hist": dict(sorted(op_hist.items())),
        "flags": flags,
        "partial_precision_dst_ops": pp_dst_ops,
        "dcls_in": dcls_in,
        "dcls_out": dcls_out,
        "dcls_samp": dcls_samp,
        "defs": defs,
        "ctab_consts": consts_ctab,
        "ctab_samplers": samplers_ctab,
        "preshader": pres,
        "max_temp_reg": max_temp_reg,
        "max_const_reg": max_const_reg,
        "max_sampler_reg": max_sampler_reg,
        "fp16_audit": fp16_audit,
        "bytecode_trimmed": trimmed,
        "disasm_lines": disasm,
    }


def classify_ps_fp16(
    instrs: list[dict[str, Any]],
    ctab: list[dict[str, Any]],
    dcls_samp: list[dict[str, Any]],
    flags: dict[str, bool],
    pp_dst_ops: int,
    total_ops: int,
) -> dict[str, Any]:
    """
    Conservative static FP32 vs FP16 (RelaxedPrecision) classifier for SM2/3 pixel shaders.
    Never promotes shadow R32F compares, texcoord math, un-tonemap divisions, pow/log/exp,
    or depth outputs to FP16.
    """
    shadow_regs = set()
    env_regs = set()
    vol_regs = set()
    for s in ctab:
        if s["regset"] == 3:
            nm = s["name"].upper()
            if "SHADOW" in nm:
                shadow_regs.add(s["reg"])
            if "ENVIRO" in nm or "CUBE" in nm or "REFLECT" in nm:
                env_regs.add(s["reg"])
            if "VOLUME" in nm:
                vol_regs.add(s["reg"])

    # Taint temps that hold FP32-required values (shadow depth, UV, high-range HDR/env, pow/rcp/log/exp)
    fp32_taint_temps: set[int] = set()
    reasons: set[str] = set()
    fp32_ops = 0
    fp16_safe_ops = 0

    if flags["uses_oDepth"]:
        reasons.add("writes_oDepth")
    if shadow_regs:
        reasons.add(f"shadow_R32F_samplers:{sorted(shadow_regs)}")
    if flags["uses_deriv"]:
        reasons.add("uses_dsx_dsy")

    sensitive_ops = {6, 7, 14, 15, 32, 36, 78, 79, 88, 91, 92, 65}  # rcp, rsq, exp, log, pow, nrm, expp, logp, cmp, dsx, dsy, texkill
    for ins in instrs:
        op = ins["op"]
        dst = ins["dst"]
        srcs = ins["srcs"]

        # Check if any source reads a sensitive register
        reads_shadow = any(s["rtype"] == 10 and s["rnum"] in shadow_regs for s in srcs)
        reads_env = any(s["rtype"] == 10 and s["rnum"] in env_regs for s in srcs)
        reads_tainted = any(s["rtype"] == 0 and s["rnum"] in fp32_taint_temps for s in srcs)
        reads_texcoord_arith = (op not in (66, 93, 95)) and any(s["rtype"] in (1, 3) for s in srcs)
        is_tex_shadow = (op in (66, 93, 95)) and reads_shadow
        is_tex_env = (op in (66, 93, 95)) and reads_env
        writes_depth = dst is not None and dst["rtype"] == 9
        is_sensitive_op = op in sensitive_ops

        need_fp32 = False
        if is_tex_shadow:
            need_fp32 = True
            reasons.add("shadow_R32F_texld")
        elif is_tex_env and (flags["uses_rcp"] or flags["uses_pow"]):
            need_fp32 = True
            reasons.add("hdr_env_un_tonemap")
        elif writes_depth:
            need_fp32 = True
        elif op in (6, 7, 14, 15, 32, 78, 79):
            need_fp32 = True
            reasons.add(f"transcendental_or_rcp:{ins['name']}")
        elif op == 88 and reads_tainted:
            need_fp32 = True
            reasons.add("shadow_or_fp32_cmp")
        elif op == 65:
            need_fp32 = True
            reasons.add("texkill_compare")
        elif reads_tainted and op not in (18,):  # conservative: keep tainted chain FP32 except final blend check
            need_fp32 = True
        elif reads_texcoord_arith and op in (2, 3, 4, 5, 6, 7, 8, 9):
            # UV / position / lighting vectors passed as texcoords stay FP32 for world-space precision
            if any(s["rtype"] == 3 for s in srcs):
                need_fp32 = True
                reasons.add("texcoord_math")

        if need_fp32:
            fp32_ops += 1
            if dst is not None and dst["rtype"] == 0:
                fp32_taint_temps.add(dst["rnum"])
        else:
            fp16_safe_ops += 1

    ratio = (fp16_safe_ops / total_ops) if total_ops else 0.0
    if fp32_ops == 0:
        tier = "full_fp16_candidate"
    elif ratio >= 0.45:
        tier = "mixed_fp16_fp32"
    else:
        tier = "fp32_only"

    return {
        "tier": tier,
        "fp16_safe_ops": fp16_safe_ops,
        "fp32_required_ops": fp32_ops,
        "fp16_safe_ratio": round(ratio, 3),
        "partial_precision_dst_ops": pp_dst_ops,
        "shadow_samplers": sorted(shadow_regs),
        "env_samplers": sorted(env_regs),
        "volume_samplers": sorted(vol_regs),
        "fp32_reasons": sorted(reasons),
    }


def parse_fxo(path: str, unique_shaders: dict[str, dict[str, Any]]) -> dict[str, Any]:
    with open(path, "rb") as f:
        buf = f.read()
    fx_name = os.path.splitext(os.path.basename(path))[0]
    if len(buf) < 16 or u32(buf, 0) != FX_MAGIC:
        raise ValueError(f"{fx_name}: invalid FX magic")
    cur = 8 + u32(buf, 4)
    nparams, ntechs = u32(buf, cur), u32(buf, cur + 4)
    cur += 16

    def rd() -> int:
        nonlocal cur
        v = u32(buf, cur)
        cur += 4
        return v

    def skip_aligned(n: int) -> None:
        nonlocal cur
        cur += (n + 3) & ~3

    params = []
    for _ in range(nparams):
        toff = rd(); voff = rd(); pflags = rd(); nann = rd()
        p = read_value(buf, toff, voff)
        p["flags"] = pflags
        p["is_shared"] = bool(pflags & 1)
        p["nann"] = nann
        # Keep only compact default info in manifest
        p.pop("val_u32", None)
        params.append(p)

    def skip_anns(nann: int) -> None:
        for _ in range(nann):
            rd(); rd()

    techs = []
    for _ in range(ntechs):
        nameo = rd(); nann = rd(); npasses = rd()
        tname = read_fx_string(buf, nameo)
        skip_anns(nann)
        passes = []
        for _ in range(npasses):
            pnameo = rd(); pnann = rd(); nstates = rd()
            pname = read_fx_string(buf, pnameo)
            skip_anns(pnann)
            states = []
            for s in range(nstates):
                states.append(read_state(buf, cur + 16 * s))
            cur += 16 * nstates
            passes.append({
                "name": pname, "states": states, "vs_id": None, "ps_id": None,
            })
        techs.append({
            "name": tname,
            "is_blur_tech": tname.lower() in ("motionblur", "downscale2x2formotionblur"),
            "passes": passes,
        })

    nsmall = rd(); nres = rd()
    for _ in range(nsmall):
        rd(); skip_aligned(rd())

    pass_rs_ops = set()
    shadow_samplers = []
    for _ in range(nres):
        ti = rd(); idx = rd(); el = rd(); si = rd(); usage = rd(); n = rd()
        at = cur
        skip_aligned(n)
        st = None
        ps_obj = None
        if ti == 0xFFFFFFFF:
            if idx < len(params) and si < len(params[idx]["states"]):
                st = params[idx]["states"][si]
        elif ti < len(techs) and idx < len(techs[ti]["passes"]) and si < len(techs[ti]["passes"][idx]["states"]):
            ps_obj = techs[ti]["passes"][idx]
            st = ps_obj["states"][si]
        if st is None:
            continue
        first = u32(buf, at) if n >= 4 else 0
        if usage == 1:
            st["kind"] = "ref"
            raw = buf[at : at + n]
            if b"\x00" in raw: raw = raw[: raw.index(b"\x00")]
            ref_name = raw.decode("latin-1", errors="replace")
            st["ref"] = ref_name
        elif usage == 0 and ((first >> 16) in (0xFFFE, 0xFFFF)) and ps_obj is not None:
            st["kind"] = "shader"
            bc = buf[at : at + n]
            dec = decode_shader(bc)
            sid = dec["short_id"]
            if sid not in unique_shaders:
                dec["used_by"] = []
                unique_shaders[sid] = dec
            unique_shaders[sid]["used_by"].append(f"{fx_name}.{techs[ti]['name']}.{ps_obj['name']}")
            st["shader_id"] = sid
            if dec["stage"] == "ps":
                ps_obj["ps_id"] = sid
            else:
                ps_obj["vs_id"] = sid
        else:
            st["kind"] = "expr"

    # Annotate pass RS ops & shadow samplers (preserving sh_lin=0!)
    for p in params:
        if p["cls"] == 4 and p["type"] >= 10 and p["type"] <= 14:
            tex_ref = None
            ss = {}
            for st in p["states"]:
                if st["op"] == 164 and st["kind"] == "ref":
                    tex_ref = st["ref"]
                elif 165 <= st["op"] <= 177:
                    ss[SAMP_STATE_NAMES.get(st["op"] - 164, str(st["op"]))] = st["val"]
            p["tex_ref"] = tex_ref
            p["sampler_states"] = ss
            if "SHADOW" in p["name"].upper() or (tex_ref and "SHADOW" in tex_ref.upper()):
                shadow_samplers.append({"sampler": p["name"], "tex_ref": tex_ref, "states": ss, "sh_lin_override": 0})
        p.pop("states", None)

    for t in techs:
        for ps_obj in t["passes"]:
            rs_dict = {}
            for st in ps_obj["states"]:
                op = st["op"]
                pass_rs_ops.add(op)
                if op < len(RS_MAP):
                    d3drs = RS_MAP[op]
                    key = RS_NAMES.get(d3drs, f"D3DRS_{d3drs}")
                    rs_dict[key] = st["val"] if st["kind"] == "const" else f"<{st['kind']}:{st['ref']}>"
                elif op in (146, 147) and st["kind"] == "const":
                    rs_dict["VS_NULL" if op == 146 else "PS_NULL"] = st["val"]
            ps_obj["render_states"] = rs_dict
            ps_obj.pop("states", None)

    return {
        "name": fx_name,
        "bytes": len(buf),
        "nparams": len(params),
        "ntechs": len(techs),
        "shared_params": [p["name"] for p in params if p["is_shared"]],
        "shared_textures": [p["name"] for p in params if p["is_shared"] and p["cls"] == 4],
        "bone_params": [p["name"] for p in params if p["is_bone_name"]],
        "colmajor_mat4_params": [p["name"] for p in params if p["is_colmajor_mat4"]],
        "has_cvBlurParams": any(p["is_blur"] for p in params),
        "has_cfScaleUVs": any(p["name"] == "cfScaleUVs" for p in params),
        "shadow_samplers": shadow_samplers,
        "pass_state_opcodes": sorted(pass_rs_ops),
        "techniques": techs,
        "params": params,
    }


def collect_log_hashes() -> dict[str, set[str]]:
    seen: dict[str, set[str]] = collections.defaultdict(set)
    pat = re.compile(r"(FS_[0-9a-f]{12})|(VS_[0-9a-f]{12})")
    for lp in LOG_PATHS:
        if not os.path.exists(lp):
            continue
        bn = os.path.basename(lp)
        with open(lp, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                for m in pat.finditer(line):
                    tok = m.group(0)
                    seen[tok].add(bn)
    return seen


def build_render_pass_liveness() -> list[dict[str, Any]]:
    """
    Declarative pass -> attachment liveness table grounded in v1012/v1013 rp_prof logs.
    Serves as the contract for ps_vk VkRenderPass generation (storeOp=DONT_CARE,
    Subpass Merge, VK_KHR_multiview for cubeRT).
    """
    return [
        {
            "id": "shadow_lispsm",
            "log_slot": "#00",
            "extent": [1600, 1600],
            "extent_note": "sh_res=2 (g_ShadowEnable=2 via ShadowDetail opt 0x0e); 2048x2048 when sh_res=3",
            "color_attachments": [{"name": "shadow_r32f", "format": "R32_SFLOAT", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "shadow_d24s8", "format": "D24_UNORM_S8_UINT", "load": "CLEAR", "store_depth": "DONT_CARE", "store_stencil": "DONT_CARE"},
            "reads": [],
            "writes": ["shadow_r32f"],
            "subpass_merge_candidate": False,
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 3.23,
            "observed_v1013_f2040_draws": 409,
            "dominant_fs": ["FS_38790c3921ea", "FS_77fb55ba978a"],
            "dominant_vs": ["VS_75f9118eb531", "VS_68b8b63cabed"],
            "notes": "Shadow sampler MUST stay POINT (sh_lin=0) because PS #08 executes manual 5-tap binary PCF on raw R32F.",
        },
        {
            "id": "cube_env_6faces",
            "log_slot": "#01..#06",
            "extent": [256, 256],
            "layers": 6,
            "color_attachments": [{"name": "cube_rt", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "cube_d24s8", "format": "D24_UNORM_S8_UINT", "load": "CLEAR", "store_depth": "DONT_CARE", "store_stencil": "DONT_CARE"},
            "reads": [],
            "writes": ["cube_rt[0..5]"],
            "subpass_merge_candidate": False,
            "multiview_candidate": True,
            "multiview_view_mask": "0x3F",
            "observed_v1013_f2040_ms": 1.60,
            "observed_v1013_f2040_draws": 329,
            "dominant_fs": ["FS_3748aaab70e1", "FS_50f013765603", "FS_738875a13397", "FS_a890eda73e63", "FS_93d60e929ec4", "FS_3ce8f3613d6f"],
            "dominant_vs": ["VS_cf924ad90149", "VS_5fb9ee73bb94", "VS_ff507989132b", "VS_ff0a7c30e75f", "VS_4478e203e794", "VS_93cd6cef9b93"],
            "notes": "All 6 faces kept (no graphic cut). Only 1.60ms total (4.1% of f=2040). Multiview can collapse 6 RP into 1 when VS supports ViewIndex.",
        },
        {
            "id": "depth_prepass_r32f",
            "log_slot": "#07",
            "extent": [2400, 1080],
            "color_attachments": [{"name": "scene_r32f", "format": "R32_SFLOAT", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "scene_d24s8", "format": "D24_UNORM_S8_UINT", "load": "CLEAR", "store_depth": "DONT_CARE", "store_stencil": "DONT_CARE"},
            "reads": [],
            "writes": ["scene_r32f"],
            "subpass_merge_candidate": True,
            "subpass_merge_with": "scene_main",
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 8.65,
            "observed_v1013_f2040_draws": 479,
            "dominant_fs": ["FS_38790c3921ea"],
            "dominant_vs": ["VS_75f9118eb531", "VS_50cc2ba10a38", "VS_4d3172aaa9f8"],
            "notes": "Verify whether scene_main truly loads scene_d24s8 or re-clears; v1013 shows #08 L=C/C and #07 S=S/DC/DC, meaning depth is NOT reused between #07 and #08! Check why #07 exists (likely linear depth/fog/car reflections or soft particles).",
        },
        {
            "id": "scene_main",
            "log_slot": "#08",
            "extent": [2400, 1080],
            "color_attachments": [{"name": "scene_color", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "COLOR_ATTACHMENT"}],
            "depth_attachment": {"name": "main_d24s8", "format": "D24_UNORM_S8_UINT", "load": "CLEAR", "store_depth": "STORE", "store_stencil": "STORE"},
            "reads": ["shadow_r32f", "cube_rt", "scene_r32f_maybe"],
            "writes": ["scene_color", "main_d24s8"],
            "subpass_merge_candidate": True,
            "subpass_merge_with": "scene_overlay_pre",
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 17.57,
            "observed_v1013_f2040_draws": 1439,
            "dominant_fs": ["FS_e6e7aff5334a", "FS_9b4083cc5bf6", "FS_744b977e25c3", "FS_f5f2e95b5f3a", "FS_ffa1e1230b8d"],
            "dominant_vs": ["VS_f5f532073b7c", "VS_d77c281947af", "VS_b7233f2cbd14", "VS_4de1f587127a", "VS_576c9e059a19"],
            "notes": "#1 GPU consumer (44.6% of v1013 f=2040). Primary target for mixed FP16/FP32 RelaxedPrecision shaders + zero-overhead descriptor pushes.",
        },
        {
            "id": "bloom_downsample_0",
            "log_slot": "#09..#11",
            "extent": [600, 270],
            "color_attachments": [{"name": "bloom_a", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "bloom_d24s8", "format": "D24_UNORM_S8_UINT", "load": "CLEAR", "store_depth": "DONT_CARE", "store_stencil": "DONT_CARE", "optional": True},
            "reads": ["scene_color"],
            "writes": ["bloom_a"],
            "subpass_merge_candidate": False,
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 0.51,
            "observed_v1013_f2040_draws": 3,
            "dominant_fs": ["FS_0b1c640ac80b", "FS_225fdb2e64fc", "FS_8b14613ddb01"],
            "dominant_vs": ["VS_205bae5df030", "VS_45aee0ae97e9", "VS_351b10d2fa16"],
            "notes": "Low-cost post pyramid (600x270). Prime candidate for FP16.",
        },
        {
            "id": "scene_overlay_pre",
            "log_slot": "#12",
            "extent": [2400, 1080],
            "color_attachments": [{"name": "scene_color", "format": "B8G8R8A8_UNORM", "load": "LOAD", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "main_d24s8", "format": "D24_UNORM_S8_UINT", "load": "LOAD", "store_depth": "STORE", "store_stencil": "STORE"},
            "reads": ["scene_color", "main_d24s8"],
            "writes": ["scene_color", "main_d24s8"],
            "subpass_merge_candidate": True,
            "subpass_merge_with": "scene_main",
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 1.56,
            "observed_v1013_f2040_draws": 4,
            "dominant_fs": ["FS_f5f2e95b5f3a"],
            "dominant_vs": ["VS_4de1f587127a"],
            "notes": "Coalescable into scene_main in ps_vk (eliminates full 2400x1080 LOAD+STORE tile roundtrip!).",
        },
        {
            "id": "downsample_half",
            "log_slot": "#13",
            "extent": [1200, 540],
            "color_attachments": [{"name": "scene_half", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": None,
            "reads": ["scene_color"],
            "writes": ["scene_half"],
            "subpass_merge_candidate": False,
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 1.75,
            "observed_v1013_f2040_draws": 1,
            "dominant_fs": ["FS_5923652b3203"],
            "dominant_vs": ["VS_45aee0ae97e9"],
            "notes": "1 draw at 1200x540 costing 1.75ms (4.4%)! Inspect FS_5923652b3203 tap count & UBWC cache behavior.",
        },
        {
            "id": "bloom_blur_pyramid",
            "log_slot": "#14..#16",
            "extent": [600, 270],
            "color_attachments": [{"name": "bloom_b", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": None,
            "reads": ["scene_half", "bloom_a"],
            "writes": ["bloom_b"],
            "subpass_merge_candidate": False,
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 0.65,
            "observed_v1013_f2040_draws": 3,
            "dominant_fs": ["FS_225fdb2e64fc"],
            "dominant_vs": ["VS_45aee0ae97e9"],
            "notes": "Low-cost separable blur taps at 600x270.",
        },
        {
            "id": "post_fx_and_ui",
            "log_slot": "#17",
            "extent": [2400, 1080],
            "color_attachments": [{"name": "final_color", "format": "B8G8R8A8_UNORM", "load": "CLEAR", "store": "STORE", "final_layout": "SHADER_READ_ONLY"}],
            "depth_attachment": {"name": "main_d24s8", "format": "D24_UNORM_S8_UINT", "load": "LOAD", "store_depth": "DONT_CARE", "store_stencil": "DONT_CARE"},
            "reads": ["scene_color", "bloom_b", "main_d24s8"],
            "writes": ["final_color"],
            "subpass_merge_candidate": True,
            "subpass_merge_with": "present_swapchain",
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 3.02,
            "observed_v1013_f2040_draws": 67,
            "dominant_fs": ["FS_f5f2e95b5f3a", "FS_b54bef3c69c5", "FS_2fb9ed824941", "FS_a2c08cbd8a96", "FS_d366c97a84c0"],
            "dominant_vs": ["VS_4de1f587127a", "VS_a423b1257461", "VS_dfb48bd64aac", "VS_8447be58e230"],
            "notes": "First draw is fullscreen visual treatment (FS_b54bef3c69c5 / FS_2fb9ed824941), followed by UI quads (FS_f5f2e95b5f3a). Fusing into swapchain eliminates #18 blit (0.89ms) AND main_d24s8 can use DONT_CARE if UI stops depth-testing!",
        },
        {
            "id": "present_swapchain",
            "log_slot": "#18",
            "extent": [2400, 1080],
            "color_attachments": [{"name": "swapchain_rgba8", "format": "R8G8B8A8_UNORM", "load": "DONT_CARE", "store": "STORE", "final_layout": "PRESENT_SRC_KHR"}],
            "depth_attachment": None,
            "reads": ["final_color"],
            "writes": ["swapchain_rgba8"],
            "subpass_merge_candidate": True,
            "subpass_merge_with": "post_fx_and_ui",
            "multiview_candidate": False,
            "observed_v1013_f2040_ms": 0.89,
            "observed_v1013_f2040_draws": 1,
            "dominant_fs": ["swapchain_blit"],
            "dominant_vs": ["fullscreen_tri"],
            "notes": "In ps_vk draw touch atlas (640x256, 5x2 icons, alpha*2 state=0) & FPS overlay directly inside this pass with zero D3D9 StateBlock save/restore!",
        },
    ]


def main() -> None:
    os.makedirs(SHADERS_DIR, exist_ok=True)
    os.makedirs(DISASM_DIR, exist_ok=True)

    fxo_paths = sorted(glob.glob(os.path.join(FXO_DIR, "IDI_*_FX.fxo")))
    if not fxo_paths:
        raise SystemExit(f"No FXO files found in {FXO_DIR}")

    unique_shaders: dict[str, dict[str, Any]] = {}
    effects = []
    global_op_hist: collections.Counter[str] = collections.Counter()
    global_pres_unknown: set[str] = set()
    global_pass_ops: set[int] = set()
    global_shadow_samplers = []
    global_shared_textures = set()

    for path in fxo_paths:
        fx = parse_fxo(path, unique_shaders)
        effects.append(fx)
        global_pass_ops.update(fx["pass_state_opcodes"])
        global_shadow_samplers.extend({"fx": fx["name"], **s} for s in fx["shadow_samplers"])
        global_shared_textures.update(fx["shared_textures"])

    # Emit DXSO binaries & disasm, build descriptor/bindless/fp16 metadata
    log_hashes = collect_log_hashes()
    vs_list = []
    ps_list = []
    max_vs_c = 0
    max_ps_c = 0
    max_ps_samp = 0
    max_vs_samp = 0
    feature_totals: collections.Counter[str] = collections.Counter()
    fp16_tiers: collections.Counter[str] = collections.Counter()
    profile_counts: collections.Counter[str] = collections.Counter()
    def norm_log_id(sid_str: str) -> str:
        return "PS_" + sid_str[3:] if sid_str.startswith("FS_") else sid_str

    unmatched_log_hashes = sorted(h for h in log_hashes if norm_log_id(h) not in unique_shaders)

    shader_manifest: dict[str, Any] = {}
    for sid in sorted(unique_shaders.keys()):
        sh = unique_shaders[sid]
        bc = sh.pop("bytecode_trimmed")
        dlines = sh.pop("disasm_lines")

        with open(os.path.join(SHADERS_DIR, f"{sh['file_stem']}.dxso"), "wb") as f:
            f.write(bc)

        hdr = [
            f"; {sid}  sha1_dxvk={sh['sha1_dxvk']}  bytes={sh['bytecode_bytes']}  instrs={sh['instr_count']}",
            f"; used_by: {', '.join(sh['used_by'][:8])}{' ...' if len(sh['used_by']) > 8 else ''}",
            f"; ctab_consts: {len(sh['ctab_consts'])}  max_c=c{sh['max_const_reg']}  samplers={[(s['reg'], s['name']) for s in sh['ctab_samplers']]}",
        ]
        if sh["preshader"]:
            hdr.append(f"; preshader: nin={len(sh['preshader']['inputs'])} nlit={sh['preshader']['num_literals']} nins={sh['preshader']['num_ins']} ops={sh['preshader']['op_names']}")
            if sh["preshader"]["unknown_ops"]:
                global_pres_unknown.update(sh["preshader"]["unknown_ops"])
        if sh["fp16_audit"]:
            a = sh["fp16_audit"]
            hdr.append(f"; fp16_audit: tier={a['tier']} safe={a['fp16_safe_ops']}/{sh['instr_count']} ({a['fp16_safe_ratio']*100:.1f}%) pp_dst={a['partial_precision_dst_ops']} reasons={a['fp32_reasons']}")
        hdr.append("")
        with open(os.path.join(DISASM_DIR, f"{sh['file_stem']}.asm"), "w", encoding="utf-8") as f:
            f.write("\n".join(hdr + dlines) + "\n")

        profile_counts[sh["profile"]] += 1
        for k, v in sh["op_hist"].items():
            global_op_hist[f"{sh['stage']}:{k}"] += v
        for k, v in sh["flags"].items():
            if v:
                feature_totals[f"{sh['stage']}:{k}"] += 1

        max_c = sh["max_const_reg"]
        c_count = (max_c + 1) if max_c >= 0 else 0
        ubo_bytes = ((c_count * 16) + 255) & ~255  # 256B aligned for dynamic UBO offsets on Adreno
        samp_bindings = [
            {"slot": s["reg"], "name": s["name"], "type": next((d["type"] for d in sh["dcls_samp"] if d["reg"] == s["reg"]), "2d")}
            for s in sorted(sh["ctab_samplers"], key=lambda x: x["reg"])
        ]
        if sh["stage"] == "vs":
            max_vs_c = max(max_vs_c, c_count)
            max_vs_samp = max(max_vs_samp, sh["max_sampler_reg"] + 1)
            vs_list.append(sid)
        else:
            max_ps_c = max(max_ps_c, c_count)
            max_ps_samp = max(max_ps_samp, sh["max_sampler_reg"] + 1)
            ps_list.append(sid)
            fp16_tiers[sh["fp16_audit"]["tier"]] += 1

        # (a) Per-shader descriptor metadata: push_descriptor + descriptor_indexing + fallback pool
        sh["descriptor_meta"] = {
            "set0_push_bindings": [
                {"binding": 0, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "VS", "min_bytes": ubo_bytes if sh["stage"] == "vs" else 0},
                {"binding": 1, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "PS", "min_bytes": ubo_bytes if sh["stage"] == "ps" else 0},
            ] + [
                {"binding": 2 + sb["slot"], "type": "COMBINED_IMAGE_SAMPLER", "stage": sh["stage"].upper(), "tex_type": sb["type"], "name": sb["name"]}
                for sb in samp_bindings
            ],
            "set1_bindless_eligible": len(samp_bindings) > 0,
            "set1_sampler_count": len(samp_bindings),
            "ubo_const_regs": c_count,
            "ubo_aligned_bytes": ubo_bytes,
            "dxvk_log_id": f"{'FS' if sh['stage'] == 'ps' else 'VS'}_{sh['file_stem'].split('_')[1]}",
            "seen_in_logs": sorted(log_hashes.get(f"{'FS' if sh['stage'] == 'ps' else 'VS'}_{sh['file_stem'].split('_')[1]}", set())),
        }
        shader_manifest[sid] = sh

    # Global descriptor layout plan supporting Turnip 27 (push + bindless) and Qualcomm 512.502.0 (pool fallback)
    descriptor_plan = {
        "fast_path_turnip27": {
            "required_extensions": ["VK_KHR_push_descriptor", "VK_EXT_descriptor_indexing"],
            "set0_layout": {
                "flags": "VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR",
                "bindings": [
                    {"binding": 0, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "VERTEX", "max_bytes": ((max_vs_c * 16) + 255) & ~255, "note": "VS float4 constants (col-major mat4, bone palette)"},
                    {"binding": 1, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "FRAGMENT", "max_bytes": ((max_ps_c * 16) + 255) & ~255, "note": "PS float4 constants"},
                    {"binding": 2, "type": "UNIFORM_BUFFER", "stage": "VERTEX|FRAGMENT", "max_bytes": 128, "note": "push_constants alternative: draw metadata & bindless texture indices (u16[16])"},
                ],
                "max_push_constants_bytes": 128,
            },
            "set1_bindless": {
                "flags": "VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT",
                "binding0_textures_2d": {"type": "SAMPLED_IMAGE", "capacity": 1024, "flags": "PARTIALLY_BOUND|UPDATE_AFTER_BIND"},
                "binding1_textures_cube": {"type": "SAMPLED_IMAGE", "capacity": 64, "flags": "PARTIALLY_BOUND|UPDATE_AFTER_BIND"},
                "binding2_textures_3d": {"type": "SAMPLED_IMAGE", "capacity": 16, "flags": "PARTIALLY_BOUND|UPDATE_AFTER_BIND"},
                "binding3_samplers": {"type": "SAMPLER", "capacity": 32, "note": "deduped immutable/cached samplers (SHADOW_SAMP forced POINT, sh_lin=0)"},
            },
        },
        "fallback_qualcomm_512": {
            "required_extensions": [],
            "set0_pool_layout": {
                "bindings": [
                    {"binding": 0, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "VERTEX", "max_bytes": ((max_vs_c * 16) + 255) & ~255},
                    {"binding": 1, "type": "UNIFORM_BUFFER_DYNAMIC", "stage": "FRAGMENT", "max_bytes": ((max_ps_c * 16) + 255) & ~255},
                ] + [
                    {"binding": 2 + i, "type": "COMBINED_IMAGE_SAMPLER", "stage": "FRAGMENT"}
                    for i in range(max(max_ps_samp, 8))
                ],
                "note": "No descriptor_indexing / push_descriptor on Qualcomm 512.502.0 (Vulkan 1.1.128); use cached pool per command list.",
            },
        },
        "global_bounds": {
            "max_vs_const_regs": max_vs_c,
            "max_ps_const_regs": max_ps_c,
            "max_vs_samplers": max_vs_samp,
            "max_ps_samplers": max_ps_samp,
        },
    }

    render_passes = build_render_pass_liveness()

    manifest = {
        "schema_version": 1,
        "target": "NFS ProStreet (nfs.exe v1.1, 34 IDI_*_FX.fxo)",
        "policy": {
            "sh_res": 2,
            "sh_lin": 0,
            "cube_rt_faces": 6,
            "cube_rgba8_fallback": 1,
            "resolution": [2400, 1080],
            "fx_begin_respect_donotsavestate": True,
            "matrix_order": "column_major_canonical",
        },
        "summary": {
            "effects_count": len(effects),
            "unique_vs": len(vs_list),
            "unique_ps": len(ps_list),
            "unique_total": len(unique_shaders),
            "profiles": dict(sorted(profile_counts.items())),
            "pass_state_opcodes_used": sorted(global_pass_ops),
            "shared_textures": sorted(global_shared_textures),
            "unknown_preshader_ops": sorted(global_pres_unknown),
            "fp16_ps_tiers": dict(sorted(fp16_tiers.items())),
            "logged_hashes_total": len(log_hashes),
            "logged_hashes_matched": len(log_hashes) - len(unmatched_log_hashes),
            "logged_hashes_unmatched": unmatched_log_hashes,
        },
        "opcode_histogram": dict(sorted(global_op_hist.items())),
        "feature_shader_counts": dict(sorted(feature_totals.items())),
        "shadow_samplers": global_shadow_samplers,
        "descriptor_plan": descriptor_plan,
        "render_passes": render_passes,
        "effects": effects,
        "shaders": shader_manifest,
    }

    manifest_path = os.path.join(OUT_DIR, "manifest.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)

    # Generate concise markdown report + full disasm for #08 / #07 / #13 / #17
    hot_ids = [
        ("Pass #08 (Main 3D, 17.57ms)", ["PS_e6e7aff5334a", "PS_9b4083cc5bf6", "PS_744b977e25c3", "PS_ffa1e1230b8d"]),
        ("Pass #07 / #00 (R32F Depth / LiSPSM Shadow)", ["PS_38790c3921ea", "PS_77fb55ba978a", "VS_75f9118eb531"]),
        ("Pass #13 (Half-res 1200x540, 1.75ms / 1 draw!)", ["PS_5923652b3203", "VS_45aee0ae97e9"]),
        ("Pass #17 (Post FX + UI, 3.02ms)", ["PS_f5f2e95b5f3a", "PS_b54bef3c69c5", "PS_2fb9ed824941", "VS_4de1f587127a", "VS_a423b1257461"]),
    ]

    rp = [
        "# Phase 0 Shader & Pass Audit Report (`ps_vk`)",
        "",
        f"- **FXO effects:** `{len(effects)}` | **Unique VS:** `{len(vs_list)}` | **Unique PS:** `{len(ps_list)}` | **Total:** `{len(unique_shaders)}`",
        f"- **Profiles:** `{dict(sorted(profile_counts.items()))}`",
        f"- **Pass state opcodes (all 34 FX):** `{sorted(global_pass_ops)}`",
        f"- **Shared textures (`pool`):** `{sorted(global_shared_textures)}`",
        f"- **Unknown preshader ops:** `{sorted(global_pres_unknown)}`",
        f"- **Logged hashes matched:** `{len(log_hashes) - len(unmatched_log_hashes)}/{len(log_hashes)}` (unmatched: `{unmatched_log_hashes}`)",
        f"- **PS FP16 audit tiers:** `{dict(sorted(fp16_tiers.items()))}`",
        f"- **Descriptor bounds:** `max_vs_c={max_vs_c}`, `max_ps_c={max_ps_c}`, `max_vs_samp={max_vs_samp}`, `max_ps_samp={max_ps_samp}`",
        "",
        "## Feature Counts Across Unique Shaders",
        "```",
        "\n".join(f"{k:28s}: {v}" for k, v in sorted(feature_totals.items())),
        "```",
        "",
        "## Hot Shaders Disassembly (`#08`, `#07`, `#13`, `#17`)",
    ]

    for title, ids in hot_ids:
        rp.append("")
        rp.append(f"### {title}")
        for sid in ids:
            if sid not in shader_manifest:
                rp.append(f"- `{sid}`: **NOT FOUND IN FXOs**")
                continue
            sm = shader_manifest[sid]
            asm_path = os.path.join(DISASM_DIR, f"{sm['file_stem']}.asm")
            with open(asm_path, "r", encoding="utf-8") as f:
                asm_txt = f.read().rstrip()
            rp.append(f"#### `{sid}` ({sm['profile']}, `{sm['instr_count']}` ops, `{sm['bytecode_bytes']} B`)")
            rp.append("```asm")
            rp.append(asm_txt)
            rp.append("```")

    report_path = os.path.join(OUT_DIR, "report_phase0.md")
    with open(report_path, "w", encoding="utf-8") as f:
        f.write("\n".join(rp) + "\n")

    print(f"OK: effects={len(effects)} vs={len(vs_list)} ps={len(ps_list)} total={len(unique_shaders)}")
    print(f"profiles={dict(sorted(profile_counts.items()))}")
    print(f"pass_state_ops={sorted(global_pass_ops)}")
    print(f"shared_tex={sorted(global_shared_textures)}")
    print(f"unknown_pres={sorted(global_pres_unknown)}")
    print(f"fp16_tiers={dict(sorted(fp16_tiers.items()))}")
    print(f"logged_matched={len(log_hashes) - len(unmatched_log_hashes)}/{len(log_hashes)} unmatched={unmatched_log_hashes}")
    print(f"bounds: max_vs_c={max_vs_c} max_ps_c={max_ps_c} max_vs_samp={max_vs_samp} max_ps_samp={max_ps_samp}")
    print(f"manifest={manifest_path} ({os.path.getsize(manifest_path)} B)")
    print(f"report={report_path} ({os.path.getsize(report_path)} B)")


if __name__ == "__main__":
    main()
