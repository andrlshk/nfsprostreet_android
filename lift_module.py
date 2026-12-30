#!/usr/bin/env python3
"""Lift a module catalog.json (server.dll, d3dx9_34.dll, abk.dll) with pcrecomp lift32 + x87 flag fix."""
import argparse
import collections
import json
import os
import sys
import time

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, Cs

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
for sub in ("pe", "disasm", "lift"):
    p = os.path.join(PCRECOMP, "tools", sub)
    if p not in sys.path:
        sys.path.insert(0, p)

from disasm32 import BasicBlock, Function, Instruction
from lift32 import Lifter as BaseLifter
from pe_analyze import analyze_pe, build_iat_map


class PSLifter(BaseLifter):
    """Includes the nfsmwpc x87 fix: FCOM/FUCOM/FTST do not clobber integer lazy flags."""
    def _lift_instruction(self, insn):
        if insn.mnemonic not in {
            "fcom", "fcomp", "fcompp", "fucom", "fucomp", "fucompp", "ftst"
        }:
            return super()._lift_instruction(insn)
        state, seq = self._flag_state, self._flag_seq
        lines = super()._lift_instruction(insn)
        self._flag_state, self._flag_seq = state, seq
        return [ln for ln in lines if ln != "_flag_a = (uint32_t)_fpu_cmp; _flag_b = 0;"]


def load_func(fd, md, img, base):
    f = Function(
        address=fd["address"],
        name=f"sub_{fd['address']:08X}",
        is_thunk=fd.get("is_thunk", False),
        entry_kind=fd.get("entry_kind", "start"),
    )
    f.jump_targets = set(fd.get("jump_targets", ()))
    f.calls_to = set(fd.get("calls_to", ()))
    for s, e, succ, ex in fd["blocks"]:
        b = BasicBlock(start=s, end=e, successors=list(succ), is_exit=bool(ex))
        for ins in md.disasm(img[s - base : e - base], s):
            b.instructions.append(
                Instruction(
                    ins.address, ins.size, ins.mnemonic, ins.op_str,
                    bytes(ins.bytes), list(ins.operands),
                )
            )
        f.blocks[s] = b
    return f


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("exe")
    ap.add_argument("catalog")
    ap.add_argument("outdir")
    ap.add_argument("--prefix", default="")
    ap.add_argument("--split", type=int, default=400)
    args = ap.parse_args()

    t0 = time.time()
    info = analyze_pe(args.exe)
    iat = build_iat_map(info)
    module = os.path.basename(args.exe)
    pe = pefile.PE(args.exe, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()
    cat = json.load(open(args.catalog, "r"))
    fds = cat["functions"]
    lifted = {fd["address"] for fd in fds}

    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    lifter = PSLifter(iat_map=iat, func_names={}, lifted=lifted, precise_carry=True)

    os.makedirs(args.outdir, exist_ok=True)
    for fn in os.listdir(args.outdir):
        if fn.startswith(args.prefix + "recomp_") and fn.endswith((".c", ".h")):
            os.remove(os.path.join(args.outdir, fn))

    stats = collections.Counter()
    unimpl = collections.Counter()
    failed = []
    entries = []
    chunk, idx, total_lines = [], 0, 0

    def flush():
        nonlocal chunk, idx, total_lines
        if not chunk:
            return
        p = os.path.join(args.outdir, f"{args.prefix}recomp_{idx:04d}.c")
        with open(p, "w", newline="\n") as fh:
            fh.write(f"/* AUTO-GENERATED from {module} by lift_module.py. DO NOT EDIT. */\n")
            fh.write(
                '#define RECOMP_GENERATED_CODE\n#include "recomp_types.h"\n'
                f'#include "{args.prefix}recomp_funcs.h"\n#include <math.h>\n#include <string.h>\n\n'
            )
            body = "\n\n".join(chunk)
            fh.write(body + "\n")
            total_lines += body.count("\n")
        idx += 1
        chunk = []

    for fd in fds:
        a = fd["address"]
        try:
            f = load_func(fd, md, img, base)
            code = lifter.lift_function(f)
            if isinstance(code, (list, tuple)):
                code = "\n".join(code)
            for line in code.splitlines():
                if "RECOMP_UNIMPL" in line or "UNIMPLEMENTED" in line or "/* TODO" in line:
                    unimpl[line.split("/*", 1)[-1].split("*/", 1)[0].strip()[:32]] += 1
            chunk.append(code)
            entries.append(a)
            stats["lifted"] += 1
        except Exception as e:
            chunk.append(f"/* ERROR 0x{a:08X}: {e} */\nvoid sub_{a:08X}(void) {{ RECOMP_UNIMPL(0x{a:08X}u, \"lift error\"); }}")
            entries.append(a)
            failed.append((hex(a), str(e)))
            stats["errors"] += 1
        if len(chunk) >= args.split:
            flush()
    flush()

    entries = sorted(set(entries))
    with open(os.path.join(args.outdir, f"{args.prefix}recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for a in entries:
            fh.write(f"void sub_{a:08X}(void);\n")

    sym = f"{args.prefix}recomp_dispatch_table"
    cnt = f"{args.prefix}recomp_dispatch_count"
    with open(os.path.join(args.outdir, f"{args.prefix}recomp_dispatch.c"), "w", newline="\n") as fh:
        fh.write(f'#include "recomp_types.h"\n#include "{args.prefix}recomp_funcs.h"\n\n')
        fh.write(f"const recomp_dispatch_entry_t {sym}[] = {{\n")
        for a in entries:
            fh.write(f"    {{ 0x{a:08X}u, sub_{a:08X} }},\n")
        fh.write("};\n\n")
        fh.write(f"const uint32_t {cnt} = {len(entries)};\n")

    isym = f"{args.prefix}recomp_import_names"
    with open(os.path.join(args.outdir, f"{args.prefix}recomp_imports.c"), "w", newline="\n") as fh:
        fh.write('#include "recomp_types.h"\n#include <stddef.h>\n\n')
        fh.write(f"const struct {{ uint32_t va; const char *name; }} {isym}[] = {{\n")
        for va in sorted(iat):
            dll, name = iat[va]
            fh.write(f'    {{ 0x{va:08X}u, "{dll}!{name}" }},\n')
        fh.write("    { 0, NULL }\n};\n")

    stats_out = {
        "module": module,
        "base": hex(base),
        "entries": len(entries),
        "files": idx,
        "lines": total_lines,
        "lifted": stats["lifted"],
        "errors": stats["errors"],
        "failed_sample": failed[:10],
        "iat_count": len(iat),
        "elapsed_sec": round(time.time() - t0, 1),
    }
    json.dump(stats_out, open(os.path.join(args.outdir, f"{args.prefix}lift_stats.json"), "w"), indent=2)
    print(f"[*] {module}: {len(entries)} entries, {idx} files, {total_lines:,} lines, {stats['errors']} errors, {len(iat)} IAT, {stats_out['elapsed_sec']}s", flush=True)


if __name__ == "__main__":
    main()
