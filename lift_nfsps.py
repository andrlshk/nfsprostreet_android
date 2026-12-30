import argparse
import json
import os
import re
import sys
import time
from collections import Counter

import pefile

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
TOOLS = os.path.join(PCRECOMP, "tools")
for sub in ("pe", "disasm", "lift"):
    p = os.path.join(TOOLS, sub)
    if p not in sys.path:
        sys.path.insert(0, p)

from pe_analyze import analyze_pe, build_iat_map
from disasm32 import Disassembler
import drive32

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
WORK_DIR = r"C:\Project\nfsps-android\work"
GEN_DIR = r"C:\Project\nfsps-android\gen"
SHADER_DIR = os.path.join(WORK_DIR, "shaders")

TEXT_START = 0x00401000
TEXT_END = 0x00967000


def extract_fx_shaders():
    os.makedirs(SHADER_DIR, exist_ok=True)
    pe = pefile.PE(EXE_PATH, fast_load=False)
    count = 0
    total_bytes = 0
    manifest = []
    if hasattr(pe, "DIRECTORY_ENTRY_RESOURCE"):
        for res_type in pe.DIRECTORY_ENTRY_RESOURCE.entries:
            if res_type.id != 10:  # RT_RCDATA
                continue
            for entry in res_type.directory.entries:
                name = str(entry.name) if entry.name else f"ID_{entry.id}"
                for lang in entry.directory.entries:
                    rva = lang.data.struct.OffsetToData
                    size = lang.data.struct.Size
                    blob = pe.get_data(rva, size)
                    out_path = os.path.join(SHADER_DIR, f"{name}.fxo")
                    with open(out_path, "wb") as f:
                        f.write(blob)
                    manifest.append({"name": name, "rva": hex(rva), "size": size, "file": out_path})
                    count += 1
                    total_bytes += size
    with open(os.path.join(SHADER_DIR, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=2)
    print(f"[*] Extracted {count} RT_RCDATA shader effects ({total_bytes:,} B) -> {SHADER_DIR}", flush=True)


def load_merged_seeds(info):
    seeds = set()
    seeds.add(info.image_base + info.entry_point_rva)
    for exp in getattr(info, "exports", []):
        if exp.rva:
            seeds.add(info.image_base + exp.rva)

    for fname in ("rtti_seeds.txt", "vtable_seeds.json"):
        path = os.path.join(WORK_DIR, fname)
        if os.path.exists(path):
            doc = json.load(open(path, "r"))
            added = 0
            for item in doc:
                addr = item["address"] if isinstance(item, dict) else int(item)
                if TEXT_START <= addr < TEXT_END:
                    seeds.add(addr)
                    added += 1
            print(f"[*] Loaded {added} .text seeds from {fname}", flush=True)

    seeds_list = sorted(seeds)
    out = os.path.join(WORK_DIR, "all_seeds.json")
    with open(out, "w") as f:
        json.dump([{"address": a, "address_hex": f"0x{a:08X}"} for a in seeds_list], f, indent=1)
    print(f"[*] Total unique .text seeds: {len(seeds_list)} -> {out}", flush=True)
    return seeds_list


def run_disasm():
    t0 = time.time()
    info = analyze_pe(EXE_PATH)
    iat_map = build_iat_map(info)
    seeds = load_merged_seeds(info)
    with open(EXE_PATH, "rb") as f:
        pe_data = f.read()

    dis = Disassembler(pe_data, info.image_base, info.sections)
    dis.is_code_address = lambda addr: TEXT_START <= addr < TEXT_END
    funcs = dis.find_functions(TEXT_START, TEXT_END, iat_map, seeds=seeds, release_operands=True)

    out_funcs = []
    for addr in sorted(funcs):
        fn = funcs[addr]
        entry = {
            "address": fn.address,
            "address_hex": f"0x{fn.address:08X}",
            "size": getattr(fn, "size", 0),
            "name": getattr(fn, "name", f"sub_{fn.address:08X}"),
            "num_instructions": len(getattr(fn, "instructions", [])),
            "entry_kind": getattr(fn, "entry_kind", "start"),
        }
        out_funcs.append(entry)

    cat_path = os.path.join(WORK_DIR, "nfs_functions.json")
    with open(cat_path, "w") as f:
        json.dump({
            "exe": EXE_PATH,
            "image_base": info.image_base,
            "code_start": TEXT_START,
            "code_end": TEXT_END,
            "count": len(out_funcs),
            "functions": out_funcs,
        }, f)
    print(f"[*] Disasm complete: {len(out_funcs)} functions in {time.time() - t0:.1f}s -> {cat_path}", flush=True)
    return seeds


def run_lift():
    t0 = time.time()
    cat_path = os.path.join(WORK_DIR, "nfs_functions.json")
    seeds_path = os.path.join(WORK_DIR, "all_seeds.json")
    seeds = [item["address"] for item in json.load(open(seeds_path, "r"))]

    # Scope drive32's analyze_pe strictly to .text so it doesn't sweep .rdata/.data/.rsrc/.securom
    orig_analyze = drive32.analyze_pe

    def scoped_analyze(path):
        info = orig_analyze(path)
        info.code_start = TEXT_START
        info.code_end = TEXT_END
        return info

    drive32.analyze_pe = scoped_analyze

    stats, entries = drive32.lift_image(
        EXE_PATH, cat_path, GEN_DIR, seeds=seeds, split=500, precise_carry=True
    )

    # Emit recomp_funcs.h and recomp_dispatch.c
    funcs_h = os.path.join(GEN_DIR, "recomp_funcs.h")
    with open(funcs_h, "w", newline="\n") as f:
        f.write("#pragma once\n#include <stdint.h>\n\n")
        f.write(f"/* {len(entries)} recompiled functions from NFS ProStreet v1.1 (.text) */\n\n")
        for a in sorted(entries):
            f.write(f"void sub_{a:08X}(void);  /* 0x{a:08X} */\n")

    disp_c = os.path.join(GEN_DIR, "recomp_dispatch.c")
    with open(disp_c, "w", newline="\n") as f:
        f.write('#include "recomp_types.h"\n#include "recomp_funcs.h"\n\n')
        f.write("const recomp_dispatch_entry_t recomp_dispatch_table[] = {\n")
        for a in sorted(entries):
            f.write(f"    {{ 0x{a:08X}u, sub_{a:08X} }},\n")
        f.write("};\n\n")
        f.write(f"const uint32_t recomp_dispatch_count = {len(entries)};\n")

    # Scan generated C files for size, lines, TODOs, and calls/jumps targeting ars/.securom (0x010EA000..0x01F687E2)
    total_files = 0
    total_bytes = 0
    total_lines = 0
    todo_hits = 0
    ext_sec_calls = Counter()
    ext_re = re.compile(r"(?:RECOMP_CALL_IND|RECOMP_TAIL|sub_|0x)(0?1[0-9A-Fa-f]{6})")

    for fn in sorted(os.listdir(GEN_DIR)):
        if not fn.endswith((".c", ".h")):
            continue
        fp = os.path.join(GEN_DIR, fn)
        sz = os.path.getsize(fp)
        total_files += 1
        total_bytes += sz
        if fn.startswith("recomp_") and fn.endswith(".c") and fn not in ("recomp_dispatch.c", "recomp_part.c"):
            with open(fp, "r", errors="replace") as f:
                for line in f:
                    total_lines += 1
                    if "RECOMP_TODO" in line or "UNIMPLEMENTED" in line or "/* ERROR" in line:
                        todo_hits += 1
                    for m in ext_re.finditer(line):
                        val = int(m.group(1), 16)
                        if 0x010EA000 <= val < 0x01F687E2:
                            ext_sec_calls[val] += 1

    sec_summary = {
        "stats": stats,
        "entries_count": len(entries),
        "total_files": total_files,
        "total_bytes": total_bytes,
        "total_lines": total_lines,
        "todo_or_error_lines": todo_hits,
        "ext_sec_unique_targets": len(ext_sec_calls),
        "ext_sec_total_refs": sum(ext_sec_calls.values()),
        "ext_sec_top20": [(f"0x{a:08X}", c) for a, c in ext_sec_calls.most_common(20)],
        "elapsed_sec": round(time.time() - t0, 1),
    }
    with open(os.path.join(WORK_DIR, "lift_report.json"), "w") as f:
        json.dump(sec_summary, f, indent=2)

    print("\n=== LIFT REPORT ===", flush=True)
    print(f"Elapsed: {sec_summary['elapsed_sec']}s", flush=True)
    print(f"Entries: {len(entries)}", flush=True)
    print(f"Stats: {json.dumps(stats, indent=2)}", flush=True)
    print(f"Files: {total_files}, Size: {total_bytes / 1048576:.2f} MB, Lines (chunks): {total_lines:,}", flush=True)
    print(f"TODO/UNIMPLEMENTED/ERROR lines: {todo_hits}", flush=True)
    print(f"Refs to ars/.securom (0x010EA000..0x01F687E2): {sec_summary['ext_sec_total_refs']} refs, {sec_summary['ext_sec_unique_targets']} unique targets", flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--phase", choices=["fx", "disasm", "lift", "all"], default="all")
    args = ap.parse_args()
    os.makedirs(WORK_DIR, exist_ok=True)
    if args.phase in ("fx", "all"):
        extract_fx_shaders()
    if args.phase in ("disasm", "all"):
        run_disasm()
    if args.phase in ("lift", "all"):
        run_lift()


if __name__ == "__main__":
    main()
