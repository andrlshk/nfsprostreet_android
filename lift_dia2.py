#!/usr/bin/env python3
"""Lift the 3 plaintext relocated VC8 islands (0x019F32D8..0x01A1B7F0, 0x01BC..C6, 0x01DC..E7)
into gen_dia2/, and rewrite SecuROM obfuscated calls (push ret; jmp tgt / push ret; push tgt; ret)
into RECOMP_ICALL(tgt) + continue at ret in both gen_dia2/ and gen_securom/."""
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
GEN_SECUROM = r"C:\Project\nfsps-android\gen_securom"
GEN_DIA2 = r"C:\Project\nfsps-android\gen_dia2"
CAT_DIA2 = r"C:\Project\nfsps-android\work\dia2_catalog.json"

TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2
ISLAND_9F = (0x019F32D0, 0x01A1B800)
ISLANDS_PG = ((0x01BC0000, 0x01C60000), (0x01DC0000, 0x01E70000))


def is_vc8_prolog(b):
    return (
        b[:2] == b"\x6a\xff"
        or b[:3] == b"\x55\x8b\xec"
        or b[:2] in (
            b"\x83\xec", b"\x81\xec", b"\x8b\x44", b"\x8b\x54", b"\x8b\x41",
            b"\x8b\x51", b"\x8b\xf1", b"\x8b\xd9", b"\x33\xc0", b"\x32\xc0",
            b"\x8b\x0d", b"\x8b\x15", b"\x8b\x01", b"\x0f\xb6", b"\x0f\xbf",
            b"\x85\xc9", b"\x8b\x4c", b"\x8b\x5c", b"\x8d\x41", b"\x8d\x44",
        )
        or b[0] in (0x51, 0x53, 0x55, 0x56, 0x57, 0xA1, 0xB8, 0xB9, 0xBA, 0xD9, 0xC2, 0xC3)
    )


def make_funcs_h(out_dir):
    txt = open(os.path.join(out_dir, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")


def patch_obf_calls_in_dir(gen_dir, obf_map):
    """Rewrite `PUSH32(esp, <ret>); ... goto L_<tgt>;` or `PUSH32(esp, <ret>); PUSH32(esp, <tgt>); ... ret`
    into exact `RECOMP_ICALL(<tgt>); RECOMP_ITAIL(<ret>); return;` (or `goto L_<ret>;` if label exists)."""
    patched_jmp = 0
    patched_ret = 0
    for fn in sorted(os.listdir(gen_dir)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(gen_dir, fn)
        src = open(p).read()
        orig = src

        # Pattern A: push <ret>; jmp <tgt> emitted as:
        #   PUSH32(esp, 0x01XXXXXXu); /* ... */
        #   goto L_YYYYYYYY; /* ... */
        def repl_jmp(m):
            nonlocal patched_jmp
            ret_va = int(m.group(1), 16)
            tgt_va = int(m.group(2), 16)
            # Only rewrite if this matches a known push<ret>; jmp<tgt> instruction pair in nfs.exe
            if (ret_va, tgt_va) not in obf_map:
                return m.group(0)
            patched_jmp += 1
            return (
                f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); "
                f"RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"
            )

        src = re.sub(
            r"PUSH32\(esp,\s*0x(01[0-9A-F]{6})u\);[^\n]*\n\s*goto L_([0-9A-F]{8});[^\n]*",
            repl_jmp,
            src,
        )

        # Pattern B: push <ret>; push <tgt>; ret emitted as:
        #   PUSH32(esp, 0x01XXXXXXu); /* ... */
        #   PUSH32(esp, 0xYYYYYYYYu); /* ... */
        #   RECOMP_FLAGS_OUT(); esp += 4; { RECOMP_REGS_OUT(); return; } /* ... ret */
        def repl_ret(m):
            nonlocal patched_ret
            ret_va = int(m.group(1), 16)
            tgt_va = int(m.group(2), 16)
            if (ret_va, tgt_va) not in obf_map:
                return m.group(0)
            patched_ret += 1
            return (
                f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); "
                f"RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"
            )

        src = re.sub(
            r"PUSH32\(esp,\s*0x(01[0-9A-F]{6})u\);[^\n]*\n"
            r"\s*PUSH32\(esp,\s*0x([0-9A-F]{8})u\);[^\n]*\n"
            r"\s*RECOMP_FLAGS_OUT\(\);\s*esp\s*\+=\s*4;\s*\{\s*RECOMP_REGS_OUT\(\);\s*return;\s*\}[^\n]*",
            repl_ret,
            src,
        )

        if src != orig:
            open(p, "w", newline="\n").write(src)
    return patched_jmp, patched_ret


def main():
    t0 = time.time()
    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()

    # Load existing gen_securom entries to avoid duplicate defs
    sec_txt = open(os.path.join(GEN_SECUROM, "recomp_part.c")).read()
    existing_dia = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", sec_txt)}
    print(f"[*] Existing gen_securom entries: {len(existing_dia)}", flush=True)

    # 1. Collect all seeds across the 3 relocated VC8 islands
    roots = {0x019F32D8, 0x01A19C10, 0x01A19C62}
    # SEH prologs anywhere in the 3 islands
    for lo, hi in (ISLAND_9F, *ISLANDS_PG):
        for va in range(lo, hi - 8):
            b = img[va - ib : va - ib + 8]
            if b[0] == 0x6A and b[1] == 0xFF and b[2] == 0x68:
                tbl = struct.unpack_from("<I", b, 3)[0]
                if 0x00880000 <= tbl < 0x00967000:
                    roots.add(va)

    # 16B-aligned VC8 starts in 0x019F32D0..0x01A1B800
    for va in range(ISLAND_9F[0], ISLAND_9F[1], 0x10):
        if is_vc8_prolog(img[va - ib : va - ib + 16]):
            roots.add(va)

    # 0x1000-aligned pages in 0x01BC..C6 and 0x01DC..E7
    for lo, hi in ISLANDS_PG:
        for va in range(lo, hi, 0x1000):
            b = img[va - ib : va - ib + 8]
            if b[:4] not in (b"\x00\x00\x00\x00", b"\xcc\xcc\xcc\xcc"):
                roots.add(va)

    # Find ALL obfuscated calls `push <ret>; jmp <tgt>` and `push <ret>; push <tgt>; ret`
    obf_map = set()
    obf_rets = set()
    obf_dia_tgts = set()
    for lo, hi in (ISLAND_9F, *ISLANDS_PG):
        for va in range(lo, hi - 12):
            b = img[va - ib : va - ib + 12]
            if b[0] == 0x68 and b[5] == 0xE9:
                ret = struct.unpack_from("<I", b, 1)[0]
                tgt = (va + 10 + struct.unpack_from("<i", b, 6)[0]) & 0xFFFFFFFF
                if va + 10 <= ret < va + 0x20 and (TEXT_LO <= tgt < TEXT_HI or DIA_LO <= tgt < DIA_HI):
                    obf_map.add((ret, tgt))
                    obf_rets.add(ret)
                    if DIA_LO <= tgt < DIA_HI:
                        obf_dia_tgts.add(tgt)
            elif b[0] == 0x68 and b[5] == 0x68 and b[10] == 0xC3:
                ret = struct.unpack_from("<I", b, 1)[0]
                tgt = struct.unpack_from("<I", b, 6)[0]
                if va + 11 <= ret < va + 0x20 and (TEXT_LO <= tgt < TEXT_HI or DIA_LO <= tgt < DIA_HI):
                    obf_map.add((ret, tgt))
                    obf_rets.add(ret)
                    if DIA_LO <= tgt < DIA_HI:
                        obf_dia_tgts.add(tgt)
    print(f"[*] Found {len(obf_map)} obfuscated call pairs, {len(obf_rets)} continuations, {len(obf_dia_tgts)} dia targets", flush=True)

    # Also seed any `push <ret>; jmp <tgt>` continuations in gen_securom's ranges (e.g. 0x01A3..0x01A6)
    for va in range(0x01A20000, 0x01AB0000):
        b = img[va - ib : va - ib + 12]
        if b[0] == 0x68 and b[5] == 0xE9:
            ret = struct.unpack_from("<I", b, 1)[0]
            tgt = (va + 10 + struct.unpack_from("<i", b, 6)[0]) & 0xFFFFFFFF
            if va + 10 <= ret < va + 0x20 and (TEXT_LO <= tgt < TEXT_HI or DIA_LO <= tgt < DIA_HI):
                obf_map.add((ret, tgt))

    roots |= obf_rets | obf_dia_tgts
    # Filter to only VAs NOT already defined in gen_securom
    new_roots = sorted(a for a in roots if DIA_LO <= a < DIA_HI and a not in existing_dia)
    print(f"[*] New dia2 roots to lift: {len(new_roots)} (total roots={len(roots)})", flush=True)

    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": DIA_LO,
            "code_end": DIA_HI,
            "count": len(new_roots),
            "functions": [{"address": a, "entry_kind": "start"} for a in new_roots],
        },
        open(CAT_DIA2, "w"),
    )

    orig_an = drive32.analyze_pe

    def scoped(path):
        info = orig_an(path)
        info.code_start, info.code_end = DIA_LO, DIA_HI
        return info

    drive32.analyze_pe = scoped
    try:
        stats, entries = drive32.lift_image(
            EXE_PATH, CAT_DIA2, GEN_DIA2, seeds=new_roots, split=350, precise_carry=True
        )
    finally:
        drive32.analyze_pe = orig_an
    make_funcs_h(GEN_DIA2)
    print(f"[*] gen_dia2 lifted: {stats} | entries={len(entries)} | t={time.time()-t0:.1f}s", flush=True)

    # Strip any duplicate function definitions already in gen_securom
    dia2_txt = open(os.path.join(GEN_DIA2, "recomp_part.c")).read()
    dia2_vas = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", dia2_txt)}
    dups = dia2_vas & existing_dia
    print(f"[*] gen_dia2 overlaps with gen_securom: {len(dups)}", flush=True)
    if dups:
        removed = 0
        for fn in sorted(os.listdir(GEN_DIA2)):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(GEN_DIA2, fn)
            src = open(p).read()
            orig_s = src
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
            if src != orig_s:
                open(p, "w", newline="\n").write(src)
        print(f"[*] Removed {removed} duplicate definitions from gen_dia2/", flush=True)

    # Rewrite obfuscated calls in BOTH gen_dia2 and gen_securom!
    j2, r2 = patch_obf_calls_in_dir(GEN_DIA2, obf_map)
    print(f"[*] Rewrote obf calls in gen_dia2: jmp={j2}, ret={r2}", flush=True)
    js, rs = patch_obf_calls_in_dir(GEN_SECUROM, obf_map)
    print(f"[*] Rewrote obf calls in gen_securom: jmp={js}, ret={rs}", flush=True)

    # Also check sub_01A19C10 specifically
    for fn in sorted(os.listdir(GEN_DIA2)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        s = open(os.path.join(GEN_DIA2, fn)).read()
        m = re.search(r"void sub_01A19C10\(void\)\s*\{", s)
        if m:
            print(f"=== sub_01A19C10 ({fn}) ===")
            print(s[m.start() : s.find("\n}", m.start()) + 2][:2200])


if __name__ == "__main__":
    main()
