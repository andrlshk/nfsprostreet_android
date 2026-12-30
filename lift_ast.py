#!/usr/bin/env python3
"""Lift SecuROM's AST evaluator sub_014B8AB8 into gen_ast/, with clean pure-C sub_014B89AC
(identity^key, free of hardcoded XP SP2 kernel32/0x7c8xxxxx calls and 0x01f687de stubs)."""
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
OUT_DIR = r"C:\Project\nfsps-android\gen_ast"
CAT_PATH = r"C:\Project\nfsps-android\work\ast_cat.json"
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2


def main():
    t0 = time.time()
    os.makedirs(OUT_DIR, exist_ok=True)
    for fn in os.listdir(OUT_DIR):
        if fn.endswith(".c") or fn.endswith(".h"):
            os.remove(os.path.join(OUT_DIR, fn))

    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    seeds = [0x014B8AB8]
    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": DIA_LO,
            "code_end": DIA_HI,
            "count": len(seeds),
            "functions": [{"address": a, "entry_kind": "start"} for a in seeds],
        },
        open(CAT_PATH, "w"),
    )

    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = DIA_LO, DIA_HI
        return info

    drive32.analyze_pe = scoped
    try:
        stats, entries = drive32.lift_image(EXE_PATH, CAT_PATH, OUT_DIR, seeds=seeds, split=200, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an
    print(f"[*] gen_ast lifted: {stats} | entries={len(entries)}", flush=True)

    # Replace sub_014B89AC with pure C (eax = arg0 ^ arg1, matching 0x014B8A93 without XP anti-debug stubs)
    clean_89ac = (
        "void sub_014B89AC(void) {\n"
        "    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0, _cf = 0;\n"
        "    RECOMP_REGS_LOCALS\n"
        "    RECOMP_ENTER(0x014B89ACu);\n"
        "    eax = MEM32(esp + 4u) ^ MEM32(esp + 8u);\n"
        "    esp += 4u;\n"
        "    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT();\n"
        "}\n"
    )
    replaced_89ac = False
    for fn in sorted(os.listdir(OUT_DIR)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(OUT_DIR, fn)
        src = open(p).read()
        m = re.search(r"^void sub_014B89AC\(void\)\s*\{", src, re.M)
        if m:
            depth = 0
            i = m.end() - 1
            while i < len(src):
                if src[i] == "{":
                    depth += 1
                elif src[i] == "}":
                    depth -= 1
                    if depth == 0:
                        src = src[: m.start()] + clean_89ac.rstrip("\n") + src[i + 1 :]
                        open(p, "w", newline="\n").write(src)
                        replaced_89ac = True
                        print(f"[*] Replaced sub_014B89AC in {fn}", flush=True)
                        break
                i += 1
    if not replaced_89ac:
        print("[!] WARNING: sub_014B89AC not found in gen_ast; writing ast_helpers.c", flush=True)
        with open(os.path.join(OUT_DIR, "ast_helpers.c"), "w", newline="\n") as fh:
            fh.write('#define RECOMP_GENERATED_CODE\n#include "recomp_types.h"\n\n')
            fh.write(clean_89ac)
        rp = os.path.join(OUT_DIR, "recomp_part.c")
        rt = open(rp).read()
        rt = rt.replace("const recomp_dispatch_entry_t", "extern void sub_014B89AC(void);\nconst recomp_dispatch_entry_t", 1)
        rt = rt.replace("{\n", "{\n    { 0x014B89ACu, sub_014B89AC },\n", 1)
        open(rp, "w", newline="\n").write(rt)

    # Check if any external VAs are called by gen_ast
    txt_part = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    ast_vas = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", txt_part)}
    dups = ast_vas & existing
    print(f"[*] gen_ast overlaps with existing: {[hex(x) for x in sorted(dups)]}", flush=True)
    # Strip any dups (O(N))
    if dups:
        fn_re = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")
        for fn in sorted(os.listdir(OUT_DIR)):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(OUT_DIR, fn)
            lines = open(p).readlines()
            out, skipping, depth, changed = [], False, 0, False
            for line in lines:
                if not skipping:
                    m = fn_re.match(line)
                    if m and int(m.group(2), 16) in dups:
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

    # Emit recomp_funcs.h
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt_part)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    # Audit calls/unimpl inside gen_ast
    miss = set()
    for fn in sorted(os.listdir(OUT_DIR)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        s = open(os.path.join(OUT_DIR, fn)).read()
        for m in re.finditer(r"RECOMP_(?:ICALL|ITAIL)\(0x([0-9A-F]{8})u\)", s):
            va = int(m.group(1), 16)
            if va not in existing and va not in ast_vas:
                miss.add(hex(va))
    print(f"[*] gen_ast missing static targets: {sorted(miss)} | t={time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
