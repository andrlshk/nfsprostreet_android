#!/usr/bin/env python3
"""Trace reachable functions from nfs.exe's 14 d3dx9_34 imports (+ DllMain + vtables), lift via drive32."""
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

NFS_EXE = r"C:\Games\NFS ProStreet\nfs.exe"
D3DX_DLL = r"C:\Project\nfsps-android\work\d3dx\d3dx9_34-reloc.dll"
CAT_PATH = r"C:\Project\nfsps-android\work\d3dx\catalog_reachable.json"
EXP_PATH = r"C:\Project\nfsps-android\work\d3dx\exports.json"
OUT_DIR = r"C:\Project\nfsps-android\gen_d3dx"
CS, CE = 0x02201000, 0x02526F84


def main():
    t0 = time.time()
    ps = pefile.PE(NFS_EXE, fast_load=False)
    needed = set()
    for e in ps.DIRECTORY_ENTRY_IMPORT:
        if e.dll.decode().lower() == "d3dx9_34.dll":
            for imp in e.imports:
                needed.add(imp.name.decode())

    pe = pefile.PE(D3DX_DLL, fast_load=False)
    ib = pe.OPTIONAL_HEADER.ImageBase
    mapped = pe.get_memory_mapped_image()
    dllmain = ib + pe.OPTIONAL_HEADER.AddressOfEntryPoint
    roots = {dllmain}
    # Include all 91 DllMain _initterm static constructor entries (0x02201320..0x022014a4)
    for ptr_va in range(0x02201320, 0x022014A4, 4):
        fn = struct.unpack_from("<I", mapped, ptr_va - ib)[0]
        if CS <= fn < CE:
            roots.add(fn)
    exp_map = {"__DllMain": f"0x{dllmain:08X}"}
    for s in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        name = s.name.decode() if s.name else f"ord#{s.ordinal}"
        if name in needed:
            va = ib + s.address
            roots.add(va)
            exp_map[name] = f"0x{va:08X}"

    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    visited = set()
    funcs = set(roots)
    q = deque(roots)
    while q:
        a = q.popleft()
        if a in visited or not (CS <= a < CE):
            continue
        visited.add(a)
        off = a - ib
        pos = a
        idx = 0
        buf = mapped[off : off + 256]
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
                    if CS <= t < CE:
                        funcs.add(t)
                        if t not in visited:
                            q.append(t)
            elif ins.id == X86_INS_JMP:
                op = ins.operands[0]
                if op.type == CS_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if CS <= t < CE and t not in visited:
                        q.append(t)
                break
            elif ins.mnemonic.startswith("j") and ins.mnemonic != "jmp":
                op = ins.operands[0]
                if op.type == CS_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    if CS <= t < CE and t not in visited:
                        q.append(t)
                if pos not in visited:
                    q.append(pos)
                break
            elif ins.id in (X86_INS_RET, X86_INS_RETF, X86_INS_INT3):
                break
            for op in ins.operands:
                if op.type == CS_OP_IMM:
                    v = op.imm & 0xFFFFFFFF
                    if CS <= v < CE and (
                        v in funcs
                        or mapped[v - ib : v - ib + 3] == b"\x55\x8b\xec"
                        or mapped[v - ib : v - ib + 2] == b"\x8b\xff"
                    ):
                        if v not in funcs:
                            funcs.add(v)
                            q.append(v)
                    elif 0x02200000 <= v < 0x02558000 and (v & 3) == 0:
                        p0 = v - ib
                        if p0 + 16 <= len(mapped):
                            w0, w1, w2, _ = struct.unpack_from("<4I", mapped, p0)
                            if all(CS <= w < CE for w in (w0, w1, w2)):
                                for k in range(64):
                                    if p0 + k * 4 + 4 > len(mapped):
                                        break
                                    w = struct.unpack_from("<I", mapped, p0 + k * 4)[0]
                                    if not (CS <= w < CE):
                                        break
                                    if w not in funcs:
                                        funcs.add(w)
                                        q.append(w)
            if idx >= len(buf) - 16:
                buf = mapped[pos - ib : pos - ib + 256]
                idx = 0

    func_list = sorted(funcs)
    json.dump(
        {
            "exe": D3DX_DLL,
            "image_base": ib,
            "code_start": CS,
            "code_end": CE,
            "count": len(func_list),
            "functions": [{"address": a, "entry_kind": "start"} for a in func_list],
        },
        open(CAT_PATH, "w"),
    )
    json.dump(exp_map, open(EXP_PATH, "w"), indent=2)
    print(f"[*] Catalogued {len(func_list)} reachable d3dx9_34 funcs ({len(visited)} blocks) in {time.time()-t0:.1f}s", flush=True)

    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = CS, CE
        return info

    drive32.analyze_pe = scoped
    stats, entries = drive32.lift_image(D3DX_DLL, CAT_PATH, OUT_DIR, seeds=func_list, split=400, precise_carry=True)

    txt = open(os.path.join(OUT_DIR, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(OUT_DIR, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")
    print(f"[*] d3dx9_34 lifted: {stats} | total_entries={len(entries)} | total_time={time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
