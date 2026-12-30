#!/usr/bin/env python3
"""Lift SecuROM VM + handlers + diabolus stubs (gen_securom) and missing .text continuations (gen_cont)."""
import json
import os
import re
import struct
import sys
import time
from collections import deque

import pefile
from capstone import CS_ARCH_X86, CS_MODE_32, CS_OP_IMM, Cs
from capstone.x86 import X86_INS_CALL, X86_INS_INT3, X86_INS_JMP, X86_INS_RET, X86_INS_RETF

PCRECOMP = r"C:\Project\nfsps-android\pcrecomp"
for sub in ("pe", "disasm", "lift"):
    sys.path.insert(0, os.path.join(PCRECOMP, "tools", sub))

import drive32

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
SEEDS_JSON = r"C:\Project\nfsps-android\work\securom_seeds.json"
GEN_SECUROM = r"C:\Project\nfsps-android\gen_securom"
GEN_CONT = r"C:\Project\nfsps-android\gen_cont"
CAT_SECUROM = r"C:\Project\nfsps-android\work\securom_catalog.json"
CAT_CONT = r"C:\Project\nfsps-android\work\cont_catalog.json"

TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2


def make_funcs_h(out_dir, extra_includes=()):
    txt = open(os.path.join(out_dir, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for inc in extra_includes:
            fh.write(f'#include "{inc}"\n')
        for s in syms:
            fh.write(f"void {s}(void);\n")


def lift_scoped(cat_path, out_dir, cs, ce, func_list, split=250):
    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = cs, ce
        return info

    drive32.analyze_pe = scoped
    try:
        stats, entries = drive32.lift_image(
            EXE_PATH, cat_path, out_dir, seeds=func_list, split=split, precise_carry=True
        )
    finally:
        drive32.analyze_pe = orig_an
    return stats, entries


def trace_dia_functions(img, ib, roots):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    funcs = set(roots)
    visited = set()
    q = deque(roots)
    while q:
        a = q.popleft()
        if a in visited or not (DIA_LO <= a < DIA_HI):
            continue
        visited.add(a)
        off = a - ib
        pos = a
        idx = 0
        buf = img[off : off + 256]
        while idx < len(buf):
            ins = next(md.disasm(buf[idx : idx + 16], pos, count=1), None)
            if not ins:
                break
            if ins.address != a and ins.address in visited:
                break
            idx += ins.size
            pos += ins.size
            if ins.id == X86_INS_CALL:
                op = ins.operands[0]
                if op.type == CS_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if DIA_LO <= t < DIA_HI:
                        # Handle self-relative call $+5 / $+N inside SecuROM VM
                        if t == pos or (0 < t - pos <= 0x20):
                            funcs.add(t)
                            if t not in visited:
                                q.append(t)
                        else:
                            funcs.add(t)
                            if t not in visited:
                                q.append(t)
            elif ins.id == X86_INS_JMP:
                op = ins.operands[0]
                if op.type == CS_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if DIA_LO <= t < DIA_HI and t not in visited:
                        q.append(t)
                break
            elif ins.mnemonic.startswith("j") and ins.mnemonic != "jmp":
                op = ins.operands[0]
                if op.type == CS_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if DIA_LO <= t < DIA_HI and t not in visited:
                        q.append(t)
                if pos not in visited:
                    q.append(pos)
                break
            elif ins.id in (X86_INS_RET, X86_INS_RETF, X86_INS_INT3):
                break
            if idx >= len(buf) - 16:
                buf = img[pos - ib : pos - ib + 256]
                idx = 0
    return sorted(funcs), len(visited)


def main():
    t0 = time.time()
    sdata = json.load(open(SEEDS_JSON))
    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()

    dia_roots = (
        set(sdata["slot_targets"])
        | set(sdata["vm_handlers"])
        | set(sdata["dia_cont"])
        | set(sdata["extra_dia"])
    )
    # Remove any non-dia roots
    dia_roots = {a for a in dia_roots if DIA_LO <= a < DIA_HI}
    dia_funcs, dia_blocks = trace_dia_functions(img, ib, dia_roots)
    print(f"[*] SecuROM/diabolus traced: {len(dia_funcs)} funcs ({dia_blocks} blocks) from {len(dia_roots)} roots", flush=True)

    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": DIA_LO,
            "code_end": DIA_HI,
            "count": len(dia_funcs),
            "functions": [{"address": a, "entry_kind": "start"} for a in dia_funcs],
        },
        open(CAT_SECUROM, "w"),
    )

    stats, entries = lift_scoped(CAT_SECUROM, GEN_SECUROM, DIA_LO, DIA_HI, dia_funcs, split=300)
    make_funcs_h(GEN_SECUROM)
    print(f"[*] gen_securom lifted: {stats} | entries={len(entries)} | t={time.time()-t0:.1f}s", flush=True)

    # Check if any function in gen_securom emitted UNIMPLEMENTED or unsupported insns
    unimpl = {}
    for fn in sorted(os.listdir(GEN_SECUROM)):
        if fn.endswith(".c") and fn != "recomp_part.c":
            src = open(os.path.join(GEN_SECUROM, fn)).read()
            for m in re.finditer(r"UNIMPLEMENTED|__asm|int3|__debugbreak|abort\(\)", src):
                unimpl[m.group(0)] = unimpl.get(m.group(0), 0) + 1
    print(f"[*] gen_securom scan markers: {unimpl}", flush=True)

    # Lift missing .text continuation entry points (gen_cont)
    if "--only-securom" in sys.argv:
        return
    existing_txt = open(r"C:\Project\nfsps-android\gen\recomp_dispatch.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", existing_txt)}
    cont_list = sorted(a for a in set(sdata["text_cont_missing"]) if TEXT_LO <= a < TEXT_HI and a not in existing)
    print(f"[*] Missing .text continuations to lift: {len(cont_list)}", flush=True)

    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": TEXT_LO,
            "code_end": TEXT_HI,
            "count": len(cont_list),
            "functions": [{"address": a, "entry_kind": "start"} for a in cont_list],
        },
        open(CAT_CONT, "w"),
    )
    stats_c, entries_c = lift_scoped(CAT_CONT, GEN_CONT, TEXT_LO, TEXT_HI, cont_list, split=250)
    make_funcs_h(GEN_CONT)
    print(f"[*] gen_cont lifted: {stats_c} | entries={len(entries_c)} | total_t={time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
