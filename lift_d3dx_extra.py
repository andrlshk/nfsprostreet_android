#!/usr/bin/env python3
"""Lift d3dx9_34.dll's exact math dispatch table (0x02527048 lazy stubs + 0x02527170 pure C/x87
impls + 0x02527008..0x02527048 helpers), replace sub_02291742 with pure-C table init (no 3DNow/cpuid),
and lift the 2 static gaps in server.dll."""
import json
import os
import pefile
import re
import struct
import sys
import time

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
for sub in ("pe", "disasm", "lift"):
    sys.path.insert(0, os.path.join(PCRECOMP, "tools", sub))

import drive32

ROOT = r"C:\Project\nfsps-android"
D3DX_DLL = os.path.join(ROOT, "work", "d3dx", "d3dx9_34-reloc.dll")
SRV_DLL = os.path.join(ROOT, "work", "server", "server-reloc.dll")
OUT_D3DX = os.path.join(ROOT, "gen_d3dx_extra")
OUT_SRV = os.path.join(ROOT, "gen_server_extra")
D3DX_CS, D3DX_CE = 0x02201000, 0x02526F84
SRV_CS, SRV_CE = 0x02001000, 0x0206F000

CALL_RE = re.compile(r"RECOMP_(?:ICALL|ITAIL)\(0x([0-9A-F]{8})u\)")
FN_RE = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")


def lift_scoped(dll_path, cat_path, out_dir, ib, cs, ce, func_list, split=300):
    os.makedirs(out_dir, exist_ok=True)
    for fn in os.listdir(out_dir):
        if fn.endswith(".c") or fn.endswith(".h"):
            os.remove(os.path.join(out_dir, fn))
    json.dump(
        {
            "exe": dll_path,
            "image_base": ib,
            "code_start": cs,
            "code_end": ce,
            "count": len(func_list),
            "functions": [{"address": a, "entry_kind": "start"} for a in func_list],
        },
        open(cat_path, "w"),
    )
    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = cs, ce
        return info

    drive32.analyze_pe = scoped
    try:
        return drive32.lift_image(dll_path, cat_path, out_dir, seeds=func_list, split=split, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an


def finalize_dir(out_dir, existing):
    rp = os.path.join(out_dir, "recomp_part.c")
    txt = open(rp).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    removed = kept = 0
    for fn in sorted(os.listdir(out_dir)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(out_dir, fn)
        lines = open(p).readlines()
        out, skipping, depth, changed = [], False, 0, False
        for line in lines:
            if not skipping:
                m = FN_RE.match(line)
                if m:
                    va = int(m.group(2), 16)
                    d = line.count("{") - line.count("}")
                    if va in existing:
                        removed += 1
                        changed = True
                        if d > 0:
                            skipping = True
                            depth = d
                        continue
                    kept += 1
                out.append(line)
            else:
                depth += line.count("{") - line.count("}")
                if depth <= 0:
                    skipping = False
        if changed:
            open(p, "w", newline="\n").writelines(out)
    return kept, removed


def main():
    t0 = time.time()
    disp_txt = open(os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")).read()
    # Exclude ONLY symbols defined in gen_d3dx_extra itself, NEVER symbols from gen_d3dx!
    d3dx_base = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(os.path.join(ROOT, "gen_d3dx", "recomp_part.c")).read())}
    disp_all = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}
    prev_d3dx_x = set()
    prev_rp = os.path.join(OUT_D3DX, "recomp_part.c")
    if os.path.exists(prev_rp):
        prev_d3dx_x = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(prev_rp).read())}
    existing = (disp_all - prev_d3dx_x) | d3dx_base

    pe = pefile.PE(D3DX_DLL, fast_load=False)
    ib = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()

    # Exact tables only:
    #   0x02527008..0x02527048 (16 helpers)
    #   0x02527048..0x02527170 (74 lazy stubs)
    #   0x02527170..0x02527298 (74 pure C/x87 implementations)
    d3dx_roots = set()
    for va in range(0x02527008, 0x02527298, 4):
        t = struct.unpack_from("<I", img, va - ib)[0]
        if D3DX_CS <= t < D3DX_CE and t not in existing:
            d3dx_roots.add(t)

    # v24: Also collect ALL missing eh_vector_constructor_iterator (0x02266DCC) callbacks
    # across the entire d3dx9_34.dll (incl. 0x0234604A/619E/622F). Skip speculative
    # heuristic PUSH32 scanning to avoid pulling inline data/ASCII tables from .text.
    tsec = pe.sections[0]
    t0_va, t1_va = tsec.VirtualAddress, tsec.VirtualAddress + tsec.Misc_VirtualSize
    eh_cb = set()
    for off in range(t0_va, t1_va - 5):
        if img[off] == 0xE8:
            rel = struct.unpack_from("<i", img, off + 1)[0]
            va = ib + off
            tgt = (va + 5 + rel) & 0xffffffff
            if tgt in (0x02266DCC, 0x02266DF4, 0x02266E10, 0x0226618B):
                for b_off in range(max(t0_va, off - 28), off - 4):
                    if img[b_off] == 0x68:
                        imm = struct.unpack_from("<I", img, b_off + 1)[0]
                        if D3DX_CS <= imm < D3DX_CE and imm not in existing:
                            # Reject strings/data: verify first 2 bytes aren't 00 00 / printable ASCII run
                            raw = img[imm - ib:imm - ib + 8]
                            if sum(0x20 <= b < 0x7f for b in raw) >= 6:
                                continue
                            eh_cb.add(imm)
    d3dx_roots |= eh_cb
    print(f"[*] Added eh_vector callbacks: {len(eh_cb)} -> {[hex(x) for x in sorted(eh_cb)]}", flush=True)

    # v25: Add ALL missing COM vtable slots in 0x02210000..0x02220000 (ID3DXEffect,
    # ID3DXEffectPool, ID3DXConstantTable, D3DX device wrappers — fixes 0x0235552E + siblings).
    vt_slots = set()
    p_vt, end_vt = 0x02210000 - ib, 0x02220000 - ib
    while p_vt + 4 <= end_vt:
        v = struct.unpack_from("<I", img, p_vt)[0]
        if D3DX_CS <= v < D3DX_CE:
            lo = p_vt
            while p_vt + 4 <= end_vt and D3DX_CS <= struct.unpack_from("<I", img, p_vt)[0] < D3DX_CE:
                p_vt += 4
            if p_vt - lo >= 12:
                slots = [struct.unpack_from("<I", img, q)[0] for q in range(lo, p_vt, 4)]
                good = sum(img[s - ib:s - ib + 3] == b"\x8b\xff\x55" for s in slots)
                if good >= 3:
                    for s in slots:
                        if s not in existing:
                            vt_slots.add(s)
        else:
            p_vt += 4
    d3dx_roots |= vt_slots
    print(f"[*] Added D3DX COM vtable slots: {len(vt_slots)} (has 0x0235552e={0x0235552e in vt_slots})", flush=True)

    # Always include sub_02291742 (we replace its body with pure-C table copy below)
    d3dx_roots.discard(0x02291742)
    print(f"[*] Combined d3dx9_34 roots (math table + ctors/callbacks): {len(d3dx_roots)}", flush=True)

    for rnd in range(4):
        st, _ = lift_scoped(
            D3DX_DLL,
            os.path.join(ROOT, "work", "d3dx_extra_cat.json"),
            OUT_D3DX,
            ib, D3DX_CS, D3DX_CE,
            sorted(d3dx_roots),
            split=250,
        )
        print(f"  d3dx round {rnd}: {st}", flush=True)
        known = existing | d3dx_roots | {0x02291742}
        new_add = set()
        for fn in os.listdir(OUT_D3DX):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            s = open(os.path.join(OUT_D3DX, fn)).read()
            for m in CALL_RE.finditer(s):
                va = int(m.group(1), 16)
                if D3DX_CS <= va < D3DX_CE and va not in known:
                    new_add.add(va)
        print(f"  d3dx round {rnd}: +new={len(new_add)}", flush=True)
        if not new_add:
            break
        d3dx_roots |= new_add

    kd, rd = finalize_dir(OUT_D3DX, existing | {0x02291742})

    # Write clean pure-C sub_02291742: copy C/x87 table 0x02527170 -> 0x02527048 (0x4A dwords), set [0x0252729C]=0
    helper_c = (
        '#define RECOMP_GENERATED_CODE\n'
        '#include "recomp_types.h"\n\n'
        'void sub_02291742(void) {\n'
        '    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0, _cf = 0;\n'
        '    RECOMP_REGS_LOCALS\n'
        '    RECOMP_ENTER(0x02291742u);\n'
        '    for (uint32_t _i = 0; _i < 0x4Au; _i++) {\n'
        '        MEM32(0x02527048u + _i * 4u) = MEM32(0x02527170u + _i * 4u);\n'
        '    }\n'
        '    MEM32(0x0252729Cu) = 0u;\n'
        '    eax = 0u;\n'
        '    esp += 8u; /* pop ret + stdcall 1 arg */\n'
        '    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT();\n'
        '}\n'
    )
    open(os.path.join(OUT_D3DX, "d3dx_psgp_init.c"), "w", newline="\n").write(helper_c)
    rp = os.path.join(OUT_D3DX, "recomp_part.c")
    rt = open(rp).read()
    rt = rt.replace("const recomp_dispatch_entry_t", "extern void sub_02291742(void);\nconst recomp_dispatch_entry_t", 1)
    rt = rt.replace("{\n", "{\n    { 0x02291742u, sub_02291742 },\n", 1)
    open(rp, "w", newline="\n").write(rt)
    print(f"[*] Finalized gen_d3dx_extra: kept={kd}+1(sub_02291742), dups_removed={rd}", flush=True)

    # Lift the 2 static gaps in server.dll (preserve existing gen_server_extra)
    pe_s = pefile.PE(SRV_DLL, fast_load=True)
    srv_roots = [0x02041572, 0x02046A96]
    prev_srv_x = set()
    prev_srp = os.path.join(OUT_SRV, "recomp_part.c")
    if os.path.exists(prev_srp):
        prev_srv_x = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(prev_srp).read())}
    st_s, _ = lift_scoped(
        SRV_DLL,
        os.path.join(ROOT, "work", "server_extra_cat.json"),
        OUT_SRV,
        pe_s.OPTIONAL_HEADER.ImageBase, SRV_CS, SRV_CE,
        srv_roots,
        split=200,
    )
    ks, rs = finalize_dir(OUT_SRV, existing - prev_srv_x)
    print(f"[*] Finalized gen_server_extra: {st_s}, kept={ks}, dups_removed={rs}", flush=True)
    print(f"[*] Total time: {time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
