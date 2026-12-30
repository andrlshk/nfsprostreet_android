#!/usr/bin/env python3
"""Catch and rewrite ALL remaining SecuROM obfuscated call idioms across dia2/securom/miss_dia/miss_dia2:
  1. push <ret>; jmp <imm>
  2. push <ret>; push <imm|MEM32(...)>; ret
  3. push <ret>; jmp [mem]   (emitted as _itail_tgt = (uint32_t)(MEM32(...)); goto _ljump;)
Then lift any missing continuation VAs (incl. 0x01BEC0A6) into gen_miss_dia3/ in a fixed-point loop!"""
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
OUT_DIR = r"C:\Project\nfsps-android\gen_miss_dia3"
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2
DIRS = [
    r"C:\Project\nfsps-android\gen_dia2",
    r"C:\Project\nfsps-android\gen_securom",
    r"C:\Project\nfsps-android\gen_miss_dia",
    r"C:\Project\nfsps-android\gen_miss_dia2",
]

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


def rewrite_src(src, existing, missing_rets):
    counts = [0, 0, 0]

    def r_jmp_imm(m):
        ret_va = int(m.group(1), 16)
        tgt_va = int(m.group(2), 16)
        # Only rewrite real obfuscated calls where ret is in dia section
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if not (0x00401000 <= tgt_va < 0x01F687E2):
            return m.group(0)
        if abs(tgt_va - ret_va) < 0x20:
            return m.group(0)
        counts[0] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret(m):
        ret_va = int(m.group(1), 16)
        tgt = m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x"):
            tva = int(tgt[:-1], 16)
            if not (0x00401000 <= tva < 0x01F687E2):
                return m.group(0)
        counts[1] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_jmp_mem(m):
        ret_va = int(m.group(1), 16)
        tgt = m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        counts[2] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    s = PAT_JMP_IMM.sub(r_jmp_imm, src)
    s = PAT_PUSH_RET.sub(r_push_ret, s)
    s = PAT_JMP_MEM.sub(r_jmp_mem, s)
    return s, counts


def main():
    t0 = time.time()
    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    missing_rets = set()
    tot = [0, 0, 0]
    for d in DIRS:
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(d, fn)
            s = open(p).read()
            ns, c = rewrite_src(s, existing, missing_rets)
            if sum(c):
                open(p, "w", newline="\n").write(ns)
                for i in range(3):
                    tot[i] += c[i]
                print(f"  {os.path.basename(d)}/{fn}: jmp_imm={c[0]} push_ret={c[1]} jmp_mem={c[2]}", flush=True)

    print(f"[*] Rewritten totals: jmp_imm={tot[0]} push_ret={tot[1]} jmp_mem={tot[2]}", flush=True)
    # Only lift missing dia rets (keep fixed-point up to 3 rounds)
    to_lift = sorted(a for a in missing_rets if DIA_LO <= a < DIA_HI and a not in existing)
    print(f"[*] Missing dia continuations to lift: {len(to_lift)} ({[hex(x) for x in to_lift[:20]]})", flush=True)
    if not to_lift:
        return

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    collected = set(to_lift)
    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = DIA_LO, DIA_HI
        return info

    drive32.analyze_pe = scoped
    try:
        for rnd in range(4):
            cat_path = r"C:\Project\nfsps-android\work\miss_dia3_cat.json"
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
            stats, _ = drive32.lift_image(EXE_PATH, cat_path, OUT_DIR, seeds=sorted(collected), split=200, precise_carry=True)
            print(f"  round {rnd}: lifted {stats}", flush=True)
            next_miss = set()
            for fn in sorted(os.listdir(OUT_DIR)):
                if not fn.endswith(".c") or fn == "recomp_part.c":
                    continue
                p = os.path.join(OUT_DIR, fn)
                s = open(p).read()
                ns, c = rewrite_src(s, existing | collected, next_miss)
                if sum(c):
                    open(p, "w", newline="\n").write(ns)
            new_dia = {a for a in next_miss if DIA_LO <= a < DIA_HI and a not in existing and a not in collected}
            if not new_dia:
                break
            print(f"  round {rnd}: found {len(new_dia)} nested continuations: {[hex(x) for x in sorted(new_dia)[:10]]}", flush=True)
            collected |= new_dia
    finally:
        drive32.analyze_pe = orig_an

    # Emit recomp_funcs.h and strip dups against existing
    txt = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    FN_RE = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")
    for fn in sorted(os.listdir(OUT_DIR)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(OUT_DIR, fn)
        lines = open(p).readlines()
        out = []
        skipping = False
        depth = 0
        changed = False
        for line in lines:
            if not skipping:
                m = FN_RE.match(line)
                if m and int(m.group(2), 16) in existing:
                    depth = line.count("{") - line.count("}")
                    changed = True
                    if depth > 0:
                        skipping = True
                    continue
                out.append(line)
            else:
                depth += line.count("{") - line.count("}")
                if depth <= 0:
                    skipping = False
        if changed:
            open(p, "w", newline="\n").writelines(out)

    print(f"[*] Done in {time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
