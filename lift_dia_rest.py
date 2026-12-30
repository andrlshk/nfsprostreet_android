#!/usr/bin/env python3
"""Lift all 243 missing seeds in 0x019F32D0..0x01A1B800 from seeds-boot.txt into gen_dia_rest/,
rewrite ALL 5 SecuROM obfuscated call shapes in a fixed-point loop, strip dups, and remove dangling labels."""
import json
import os
import pefile
import re
import sys
import time

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
for sub in ("pe", "disasm", "lift"):
    sys.path.insert(0, os.path.join(PCRECOMP, "tools", sub))

import drive32

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
SEEDS_BOOT = r"C:\Project\nfsps-android\refs\NFSProStreet_online\lifter\seeds-boot.txt"
OUT_DIR = r"C:\Project\nfsps-android\gen_dia_rest"
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2
RANGE_LO, RANGE_HI = 0x019F32D0, 0x01A1B800

PAT_JMP_IMM = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?goto L_([0-9A-F]{8});[^\n]*"
)
PAT_PUSH_RET = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*uint32_t _rt = MEM32\(esp\); esp \+= 4; RECOMP_FLAGS_OUT\(\); if \(_rt != RECOMP_RETADDR\) RECOMP_RET_JUMP\(_rt\); \{ RECOMP_REGS_OUT\(\); return; \} \}[^\n]*"
)
PAT_JMP_MEM = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*_itail_tgt\s*=\s*\(uint32_t\)\((MEM32\([^)]+\))\);\s*goto _ljump;\s*\}"
)
PAT_PUSH_RET_TAIL = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?RECOMP_FLAGS_OUT\(\);\s*esp\s*\+=\s*4;\s*\{\s*RECOMP_REGS_OUT\(\);\s*return;\s*\}[^\n]*"
)


def rewrite_src(src, known, missing_rets):
    c = [0, 0, 0, 0]

    def r_jmp_imm(m):
        ret_va, tgt_va = int(m.group(1), 16), int(m.group(2), 16)
        if not (DIA_LO <= ret_va < DIA_HI) or not (0x00401000 <= tgt_va < 0x01F687E2) or abs(tgt_va - ret_va) < 0x20:
            return m.group(0)
        c[0] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (0x00401000 <= int(tgt[:-1], 16) < 0x01F687E2):
            return m.group(0)
        c[1] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_jmp_mem(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        c[2] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret_tail(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (0x00401000 <= int(tgt[:-1], 16) < 0x01F687E2):
            return m.group(0)
        c[3] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    s = PAT_JMP_IMM.sub(r_jmp_imm, src)
    s = PAT_PUSH_RET.sub(r_push_ret, s)
    s = PAT_JMP_MEM.sub(r_jmp_mem, s)
    s = PAT_PUSH_RET_TAIL.sub(r_push_ret_tail, s)
    return s, c


def fix_dangling_labels_in_dir(d):
    fn_re = re.compile(r"^void sub_[0-9A-F]{8}\(void\)\s*\{", re.M)
    lbl_re = re.compile(r"^\s*(L_[0-9A-F]{8}):", re.M)
    case_re = re.compile(r"^\s*case 0x[0-9A-F]{8}u:\s*goto (L_[0-9A-F]{8});\s*$")
    goto_re = re.compile(r"goto (L_([0-9A-F]{8}));")
    tc = [0]
    tg = [0]
    for fn in sorted(os.listdir(d)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(d, fn)
        lines = open(p).readlines()
        chunks, cur, in_fn, depth = [], [], False, 0
        for line in lines:
            if not in_fn and fn_re.match(line):
                if cur:
                    chunks.append((False, cur))
                    cur = []
                in_fn = True
                depth = line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            elif in_fn:
                depth += line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            else:
                cur.append(line)
        if cur:
            chunks.append((in_fn, cur))
        out, changed = [], False
        for is_fn, flines in chunks:
            if not is_fn:
                out.extend(flines)
                continue
            defined = set(lbl_re.findall("".join(flines)))
            for line in flines:
                mc = case_re.match(line)
                if mc and mc.group(1) not in defined:
                    tc[0] += 1
                    changed = True
                    continue

                def rg(m):
                    if m.group(1) in defined:
                        return m.group(0)
                    tg[0] += 1
                    return f"{{ RECOMP_ITAIL(0x{m.group(2)}u); {{ RECOMP_REGS_OUT(); return; }} }}"

                nl = goto_re.sub(rg, line)
                if nl != line:
                    changed = True
                out.append(nl)
        if changed:
            open(p, "w", newline="\n").writelines(out)
    return tc[0], tg[0]


def main():
    t0 = time.time()
    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    sb = {int(x.strip(), 16) for x in open(SEEDS_BOOT) if x.strip() and not x.startswith("#")}
    roots = sorted(a for a in sb - existing if RANGE_LO <= a < RANGE_HI)
    print(f"[*] Missing seeds-boot.txt in 0x019F32D0..0x01A1B800: {len(roots)} (0x01A19100 in? {0x01A19100 in roots})", flush=True)

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    collected = set(roots)
    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = DIA_LO, DIA_HI
        return info

    drive32.analyze_pe = scoped
    try:
        for rnd in range(4):
            cat_path = r"C:\Project\nfsps-android\work\dia_rest_cat.json"
            json.dump(
                {
                    "exe": EXE_PATH,
                    "image_base": ib,
                    "code_start": DIA_LO,
                    "code_end": DIA_HI,
                    "count": len(collected),
                    "functions": [{"address": a, "entry_kind": "start"} for a in sorted(collected)],
                },
                open(cat_path, "w"),
            )
            stats, _ = drive32.lift_image(EXE_PATH, cat_path, OUT_DIR, seeds=sorted(collected), split=250, precise_carry=True)
            print(f"  round {rnd}: {stats}", flush=True)
            next_miss = set()
            tot_c = [0, 0, 0, 0]
            for fn in sorted(os.listdir(OUT_DIR)):
                if not fn.endswith(".c") or fn == "recomp_part.c":
                    continue
                p = os.path.join(OUT_DIR, fn)
                s = open(p).read()
                ns, c = rewrite_src(s, existing | collected, next_miss)
                if sum(c):
                    open(p, "w", newline="\n").write(ns)
                    for i in range(4):
                        tot_c[i] += c[i]
            print(f"  round {rnd}: rewrote obf calls {tot_c}, new_miss={len(next_miss)}", flush=True)
            new_dia = {a for a in next_miss if DIA_LO <= a < DIA_HI and a not in existing and a not in collected}
            if not new_dia:
                break
            collected |= new_dia
    finally:
        drive32.analyze_pe = orig_an

    # Emit recomp_funcs.h
    txt = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    # Single-pass O(N) dup strip against existing
    fn_re = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")
    removed = 0
    kept = 0
    for fn in sorted(os.listdir(OUT_DIR)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(OUT_DIR, fn)
        lines = open(p).readlines()
        out, skipping, depth, changed = [], False, 0, False
        for line in lines:
            if not skipping:
                m = fn_re.match(line)
                if m:
                    va = int(m.group(2), 16)
                    depth = line.count("{") - line.count("}")
                    if va in existing:
                        removed += 1
                        changed = True
                        if depth > 0:
                            skipping = True
                        continue
                    kept += 1
                out.append(line)
            else:
                depth += line.count("{") - line.count("}")
                if depth <= 0:
                    skipping = False
        if changed:
            open(p, "w", newline="\n").writelines(out)

    dc, dg = fix_dangling_labels_in_dir(OUT_DIR)
    print(f"[*] gen_dia_rest done in {time.time()-t0:.1f}s: kept={kept}, removed_dups={removed}, dangling_cases={dc}, dangling_gotos={dg}", flush=True)


if __name__ == "__main__":
    main()
