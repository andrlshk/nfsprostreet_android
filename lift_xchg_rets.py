#!/usr/bin/env python3
"""Lift the 12 statically resolved <ret> VAs missing from recomp_dispatch_all.c."""
import json
import os
import re
import shutil
import sys

import pefile

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
for sub in ("pe", "disasm", "lift"):
    sys.path.insert(0, os.path.join(PCRECOMP, "tools", sub))

import drive32

ROOT = r"C:\Project\nfsps-android"
EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

MISS_TEXT = [0x00453A2C]
MISS_DIA = [
    0x01BD4160,
    0x01BD5079,
    0x01BEA058,
    0x01C220D3,
    0x01C2606B,
    0x01C3305E,
    0x01C4F0E0,
    0x01DD108C,
    0x01E0B152,
    0x01E1A080,
    0x01E47044,
]


def load_existing():
    txt = open(os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")).read()
    return {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", txt)}


def lift_scoped(cat_path, out_dir, cs, ce, func_list, split=300):
    os.makedirs(out_dir, exist_ok=True)
    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    json.dump(
        {
            "exe": EXE_PATH,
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
        return drive32.lift_image(
            EXE_PATH, cat_path, out_dir, seeds=func_list, split=split, precise_carry=True
        )
    finally:
        drive32.analyze_pe = orig_an


def integrate(tmp_dir, dst_dir, prefix, existing, cs, ce):
    # Read lifted dispatch entries from tmp_dir/recomp_part.c
    pt = os.path.join(tmp_dir, "recomp_part.c")
    entries = re.findall(r"\{\s*0x([0-9A-Fa-f]{8})u,\s*(sub_[0-9A-F]{8})\s*\}", open(pt).read())
    keep = [(int(hx, 16), sym) for hx, sym in entries if int(hx, 16) not in existing and cs <= int(hx, 16) < ce]
    dups = {int(hx, 16) for hx, _ in entries if int(hx, 16) in existing}
    print(f"  {prefix}: lifted={len(entries)}, keep={len(keep)}, dups_stripped={len(dups)}")
    if not keep:
        return 0

    keep_syms = {sym for _, sym in keep}
    # Gather kept function bodies from tmp_dir/recomp_0000.c (or all chunks)
    # Strip dups from each chunk and copy as {prefix}_XXXX.c
    out_idx = 0
    for fn in sorted(os.listdir(tmp_dir)):
        if not fn.endswith(".c") or fn in ("recomp_part.c", "recomp_dispatch.c"):
            continue
        src = open(os.path.join(tmp_dir, fn)).read()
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
                        break
                i += 1
        # Check if any function remains
        if not re.search(r"^void sub_[0-9A-F]{8}\(void\)", src, re.M):
            continue
        out_name = f"{prefix}_{out_idx:04d}.c"
        out_idx += 1
        out_path = os.path.join(dst_dir, out_name)
        open(out_path, "w", newline="\n").write(src)
        print(f"    wrote {out_path} ({os.path.getsize(out_path)} B)")

    # Append kept entries to dst_dir/recomp_part.c
    dst_part = os.path.join(dst_dir, "recomp_part.c")
    ptxt = open(dst_part).read()
    dst_existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", ptxt)}
    to_add = [(va, sym) for va, sym in keep if va not in dst_existing]
    if to_add:
        ext_block = "".join(f"extern void {sym}(void);\n" for _, sym in to_add)
        ent_block = "".join(f"    {{ 0x{va:08X}u, {sym} }},\n" for va, sym in to_add)
        # Insert externs before table declaration
        ptxt = re.sub(
            r"(const recomp_dispatch_entry_t\b)",
            ext_block + r"\1",
            ptxt,
            count=1,
        )
        # Insert entries before closing };
        idx = ptxt.rfind("};")
        ptxt = ptxt[:idx] + ent_block + ptxt[idx:]
        open(dst_part, "w", newline="\n").write(ptxt)
        print(f"    updated {dst_part} (+{len(to_add)} entries)")

    # Rebuild dst_dir/recomp_funcs.h to declare all kept syms
    dst_h = os.path.join(dst_dir, "recomp_funcs.h")
    htxt = open(dst_h).read()
    hsyms = set(re.findall(r"\b(sub_[0-9A-F]{8})\b", htxt))
    # Also declare any external sub_XXXXXXXX called inside the new file (from other dirs)
    needed = set(keep_syms)
    for va, sym in to_add:
        existing.add(va)
    new_decls = sorted(needed - hsyms)
    if new_decls:
        htxt += "".join(f"void {s}(void);\n" for s in new_decls)
        open(dst_h, "w", newline="\n").write(htxt)
        print(f"    updated {dst_h} (+{len(new_decls)} decls)")

    return len(to_add)


def main():
    existing = load_existing()
    tmp_t = os.path.join(ROOT, "build", "tmp_xchg_t")
    tmp_d = os.path.join(ROOT, "build", "tmp_xchg_d")
    for p in (tmp_t, tmp_d):
        if os.path.exists(p):
            shutil.rmtree(p)

    print("Lifting MISS_TEXT:", [f"0x{x:08X}" for x in MISS_TEXT])
    lift_scoped(os.path.join(ROOT, "build", "cat_xchg_t.json"), tmp_t, TEXT_LO, TEXT_HI, MISS_TEXT)
    nt = integrate(tmp_t, os.path.join(ROOT, "gen_miss_text"), "recomp_xchg", existing, TEXT_LO, TEXT_HI)

    print("Lifting MISS_DIA:", [f"0x{x:08X}" for x in MISS_DIA])
    lift_scoped(os.path.join(ROOT, "build", "cat_xchg_d.json"), tmp_d, DIA_LO, DIA_HI, MISS_DIA)
    nd = integrate(tmp_d, os.path.join(ROOT, "gen_miss_dia3"), "recomp_xchg", existing, DIA_LO, DIA_HI)

    print(f"DONE: added text={nt}, dia={nd}")


if __name__ == "__main__":
    main()
