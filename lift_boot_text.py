#!/usr/bin/env python3
"""Lift the 6,159 missing .text seeds from NFSProStreet_online's seeds-boot.txt (exact .text SHA-256 match!)."""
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
OUT_DIR = r"C:\Project\nfsps-android\gen_boot_text"
CAT_PATH = r"C:\Project\nfsps-android\work\boot_text_cat.json"
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000


def strip_dups_and_check(gen_dir, existing_vas):
    pt = os.path.join(gen_dir, "recomp_part.c")
    vas = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(pt).read())}
    dups = vas & existing_vas
    removed = 0
    huge = []
    for fn in sorted(os.listdir(gen_dir)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(gen_dir, fn)
        src = open(p).read()
        orig = src
        for va in sorted(dups):
            name = f"sub_{va:08X}"
            m = re.search(rf"^void {name}\(void\)\s*\{{", src, re.M)
            if not m:
                continue
            depth = 0
            i = m.end() - 1
            while i < len(src):
                if src[i] == "{":
                    depth += 1
                elif src[i] == "}":
                    depth -= 1
                    if depth == 0:
                        src = src[: m.start()] + src[i + 1 :]
                        removed += 1
                        break
                i += 1
        if src != orig:
            open(p, "w", newline="\n").write(src)
        if len(src) > 2_000_000:
            huge.append((fn, len(src)))
    return removed, huge


def main():
    t0 = time.time()
    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    seeds = {int(x.strip(), 16) for x in open(SEEDS_BOOT) if x.strip() and not x.startswith("#")}
    missing_text = sorted(a for a in seeds - existing if TEXT_LO <= a < TEXT_HI)
    print(f"[*] Missing .text seeds from seeds-boot.txt: {len(missing_text)} (0x0052EA80 in? {0x0052EA80 in missing_text})", flush=True)

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": TEXT_LO,
            "code_end": TEXT_HI,
            "count": len(missing_text),
            "functions": [{"address": a, "entry_kind": "start"} for a in missing_text],
        },
        open(CAT_PATH, "w"),
    )

    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = TEXT_LO, TEXT_HI
        return info

    drive32.analyze_pe = scoped
    try:
        stats, entries = drive32.lift_image(EXE_PATH, CAT_PATH, OUT_DIR, seeds=missing_text, split=400, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an

    txt = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    rm, huge = strip_dups_and_check(OUT_DIR, existing)
    print(f"[*] gen_boot_text: {stats} | stripped_dups={rm} | huge={huge} | t={time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
