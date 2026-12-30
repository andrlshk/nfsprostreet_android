#!/usr/bin/env python3
"""Lift all remaining static missing ICALL/ITAIL targets from gen_securom + gen_dia2,
plus add exact C implementation of SecuROM helper 0x01F68600 (with computed ret dispatch)."""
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
GEN_MISS_TEXT = r"C:\Project\nfsps-android\gen_miss_text"
GEN_MISS_DIA = r"C:\Project\nfsps-android\gen_miss_dia"
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2


def make_funcs_h(out_dir):
    txt = open(os.path.join(out_dir, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")


def strip_dups(gen_dir, existing_vas):
    pt = os.path.join(gen_dir, "recomp_part.c")
    vas = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(pt).read())}
    dups = vas & existing_vas
    if not dups:
        return 0
    removed = 0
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
    return removed


def lift_scoped(cat_path, out_dir, cs, ce, func_list, split=300):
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
        return drive32.lift_image(EXE_PATH, cat_path, out_dir, seeds=func_list, split=split, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an


def write_01f68600():
    """Exact C implementation of 0x01F68600 (BAT key-patch helper) with computed ret dispatch."""
    code = r'''#define RECOMP_GENERATED_CODE
#include "recomp_types.h"

#define RET_DISP(_ra_) do { \
    uint32_t _t = (_ra_); \
    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); \
    if (_t != RECOMP_RETADDR) { RECOMP_ITAIL(_t); } \
    return; \
} while (0)

void sub_01F68600(void) {
    int _fpu_cmp = 0; uint32_t _cf = 0; int _df = 1;
    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0;
    RECOMP_REGS_LOCALS
    RECOMP_ENTER(0x01F68600u);

    MEM32(edi) = MEM32(edi) + 4u;

again:
    eax = MEM32(esp);
    if (MEM32(eax + 0x6u) == 0xDF25A20Fu) {
        eax = POP32_VAL(esp);
        eax = 0x6D8u;
        MEM32(ebx + 0x50u) = eax;
        edx = 0xDEADC0DEu;
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax + 0xAu) == 0xF281128Bu) {
        eax = POP32_VAL(esp);
        edx = MEM32(MEM32(ebx + 0x28u) + 0xCu) ^ 0xFF27E3A5u;
        eax = 0x19Cu;
        MEM32(ebx + 0x58u) = eax;
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax + 0x13u) == 0x43895BD2u) {
        eax = POP32_VAL(esp);
        eax = 0x19Cu;
        MEM32(ebx + 0x54u) = eax;
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax + 0x10u) == 0xDF25A20Fu) {
        eax = POP32_VAL(esp);
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax) == 0xB8909090u) {
        edi = MEM32(eax) + MEM32(ebx + 0xCu);
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM8(eax) == 0xE9u) {
        uint32_t _saved_ecx = ecx;
        ecx = MEM32(eax + 1u);
        uint32_t _scan = eax;
        int _found = 0;
        while (ecx) {
            if (MEM8(_scan) == 0x89u && MEM8(_scan + 1u) == 0x43u && MEM8(_scan + 3u) == 0xEBu) {
                _found = 1;
                break;
            }
            _scan++;
            ecx--;
        }
        if (_found) {
            uint32_t _off = MEM8(_scan + 2u);
            MEM32(_off + ebx) = 0x6D8u;
            ecx = _saved_ecx;
            edx = 0xC0DEDEADu;
            (void)POP32_VAL(esp);
            eax = 0x6D8u;
            uint32_t _ra = POP32_VAL(esp);
            RET_DISP(_ra);
        }
        ecx = _saved_ecx;
    }
    if (MEM32(eax) == 0x8B909090u) {
        (void)POP32_VAL(esp);
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax) == 0x0425580Eu) {
        (void)POP32_VAL(esp);
        eax = 0x19Cu;
        MEM32(ebx + 0x58u) = eax;
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
    if (MEM32(eax) == 0x0424448Bu) {
        fprintf(stderr, "sub_01F68600: hit 0x0424448B xor decryptor path at eax=0x%08X\n", eax);
        (void)POP32_VAL(esp);
        uint32_t _buf = MEM32(esp + 8u);
        uint32_t _len = MEM32(esp + 12u) * 4u;
        for (uint32_t _i = 0; _i < _len; _i++) MEM8(_buf + _i) ^= 0x5Eu;
        esp += 4u;
        eax = POP32_VAL(esp);
        ecx = POP32_VAL(esp);
        edx = POP32_VAL(esp);
        PUSH32(esp, eax);
        PUSH32(esp, ecx);
        goto again;
    }
    fprintf(stderr, "sub_01F68600: fallback path eax=0x%08X dword=0x%08X\n", eax, MEM32(eax));
    {
        uint32_t _ra = POP32_VAL(esp);
        RET_DISP(_ra);
    }
}
'''
    p = os.path.join(GEN_MISS_DIA, "patch_01f68600.c")
    open(p, "w", newline="\n").write(code)
    print(f"[*] Wrote {p}", flush=True)


def main():
    t0 = time.time()
    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    miss_text, miss_dia = set(), set()
    for d in (r"C:\Project\nfsps-android\gen_securom", r"C:\Project\nfsps-android\gen_dia2"):
        for fn in os.listdir(d):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            s = open(os.path.join(d, fn)).read()
            for m in re.finditer(r"RECOMP_(?:ICALL|ITAIL)\(0x([0-9A-F]{8})u\)", s):
                va = int(m.group(1), 16)
                if va not in existing:
                    if TEXT_LO <= va < TEXT_HI:
                        miss_text.add(va)
                    elif DIA_LO <= va < DIA_HI and va != 0x01F68600:
                        miss_dia.add(va)

    print(f"[*] Lifting miss_text={len(miss_text)}, miss_dia={len(miss_dia)} (+ sub_01F68600)", flush=True)
    st_t, _ = lift_scoped(r"C:\Project\nfsps-android\work\miss_text_cat.json", GEN_MISS_TEXT, TEXT_LO, TEXT_HI, sorted(miss_text), split=300)
    make_funcs_h(GEN_MISS_TEXT)
    rm_t = strip_dups(GEN_MISS_TEXT, existing)
    print(f"[*] gen_miss_text: {st_t}, stripped_dups={rm_t}", flush=True)

    st_d, _ = lift_scoped(r"C:\Project\nfsps-android\work\miss_dia_cat.json", GEN_MISS_DIA, DIA_LO, DIA_HI, sorted(miss_dia), split=200)
    make_funcs_h(GEN_MISS_DIA)
    rm_d = strip_dups(GEN_MISS_DIA, existing | {0x01F68600})
    print(f"[*] gen_miss_dia: {st_d}, stripped_dups={rm_d}", flush=True)

    write_01f68600()
    # Register sub_01F68600 in gen_miss_dia/recomp_part.c
    rp = os.path.join(GEN_MISS_DIA, "recomp_part.c")
    rt = open(rp).read()
    if "0x01F68600u" not in rt:
        rt = rt.replace(
            "const recomp_dispatch_entry_t",
            "extern void sub_01F68600(void);\nconst recomp_dispatch_entry_t",
            1,
        )
        rt = rt.replace(
            "{\n",
            "{\n    { 0x01F68600u, sub_01F68600 },\n",
            1,
        )
        open(rp, "w", newline="\n").write(rt)
    print(f"[*] Done in {time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
