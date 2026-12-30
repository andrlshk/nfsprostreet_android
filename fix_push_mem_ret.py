#!/usr/bin/env python3
"""Rewrite push<ret>; push dword ptr [mem]; ret obfuscated IAT calls in dia2/securom/miss_dia,
and lift their missing continuation targets (e.g. 0x01BEC074) into gen_miss_dia2/."""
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
OUT_DIR = r"C:\Project\nfsps-android\gen_miss_dia2"
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

PAT_MEM = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*PUSH32\(esp,\s*MEM32\(([^)]+)\)\);[^\n]*\n"
    r"\s*\{\s*uint32_t _rt = MEM32\(esp\); esp \+= 4; RECOMP_FLAGS_OUT\(\); if \(_rt != RECOMP_RETADDR\) RECOMP_RET_JUMP\(_rt\); \{ RECOMP_REGS_OUT\(\); return; \} \}[^\n]*"
)

PAT_ANY_RET = re.compile(
    r"PUSH32\(esp,\s*0x(01[0-9A-F]{6})u\);[^\n]*\n"
    r"\s*\{[^\n]*_itail_tgt =[^\n]*"
)


def rewrite_file(src, missing_rets, existing):
    cnt = [0]

    def repl(m):
        ret_va = int(m.group(1), 16)
        expr = m.group(2)
        if ret_va not in existing:
            missing_rets.add(ret_va)
        cnt[0] += 1
        return f"RECOMP_ICALL(MEM32({expr})); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    ns = PAT_MEM.sub(repl, src)
    return ns, cnt[0]


def main():
    t0 = time.time()
    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    missing_rets = set()
    total = 0
    for d in (r"C:\Project\nfsps-android\gen_dia2", r"C:\Project\nfsps-android\gen_securom", r"C:\Project\nfsps-android\gen_miss_dia"):
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(d, fn)
            s = open(p).read()
            ns, c = rewrite_file(s, missing_rets, existing)
            if c:
                open(p, "w", newline="\n").write(ns)
                total += c
                print(f"  patched {c:2d} in {os.path.basename(d)}/{fn}", flush=True)
            other = PAT_ANY_RET.findall(ns)
            if other:
                print(f"  NOTE other push;_itail_tgt in {os.path.basename(d)}/{fn}: {other}", flush=True)

    print(f"[*] Total rewritten push;push[mem];ret = {total}, missing_rets = {[hex(x) for x in sorted(missing_rets)]}", flush=True)
    if not missing_rets:
        return

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    cat_path = r"C:\Project\nfsps-android\work\miss_dia2_cat.json"
    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": DIA_LO,
            "code_end": DIA_HI,
            "count": len(missing_rets),
            "functions": [{"address": a, "entry_kind": "start"} for a in sorted(missing_rets)],
        },
        open(cat_path, "w"),
    )
    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = DIA_LO, DIA_HI
        return info

    drive32.analyze_pe = scoped
    try:
        stats, _ = drive32.lift_image(EXE_PATH, cat_path, OUT_DIR, seeds=sorted(missing_rets), split=200, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an
    print(f"[*] gen_miss_dia2 lifted: {stats}", flush=True)

    # Also rewrite any nested push;push[mem];ret inside gen_miss_dia2 itself! (loop once if needed)
    for _pass in range(3):
        new_miss = set()
        pass_tot = 0
        for fn in sorted(os.listdir(OUT_DIR)):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(OUT_DIR, fn)
            s = open(p).read()
            # rewrite push;push[mem];ret AND push;push;ret AND push;jmp
            ns, c = rewrite_file(s, new_miss, existing)
            if c:
                open(p, "w", newline="\n").write(ns)
                pass_tot += c
        if pass_tot:
            print(f"  nested pass {_pass}: rewrote {pass_tot}, new_miss={[hex(x) for x in sorted(new_miss)]}", flush=True)
        if not new_miss:
            break

    # Emit recomp_funcs.h and strip dups against existing
    txt = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    # Single-pass O(N) dup strip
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
