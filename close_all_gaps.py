#!/usr/bin/env python3
"""Fixed-point closure: lift ALL remaining static missing RECOMP_ICALL/RECOMP_ITAIL targets
across ALL gen* directories into gen_gap_dia/ and gen_gap_text/, rewriting all 4 SecuROM obf call
shapes until 0 missing static targets remain (or cap at 5 rounds)."""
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

ROOT = r"C:\Project\nfsps-android"
EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
OUT_DIA = os.path.join(ROOT, "gen_gap_dia")
OUT_TEXT = os.path.join(ROOT, "gen_gap_text")
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

BASE_DIRS = [
    "gen", "gen_cont", "gen_boot_text", "gen_miss_text",
    "gen_securom", "gen_dia2", "gen_miss_dia", "gen_miss_dia2",
    "gen_miss_dia3", "gen_dia_rest",
]

PAT_JMP_IMM = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?goto L_([0-9A-F]{8});[^\n]*"
)
PAT_PUSH_RET = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*uint32_t _rt = MEM32\(esp\); esp \+= 4; RECOMP_FLAGS_OUT\(\); if \(_rt != RECOMP_RETADDR\) RECOMP_RET_JUMP\(_rt\); \{ RECOMP_REGS_OUT\(\); return; \} \}[^\n]*"
)
PAT_JMP_MEM = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*_itail_tgt\s*=\s*\(uint32_t\)\((MEM32\([^)]+\))\);\s*goto _ljump;\s*\}"
)
PAT_PUSH_RET_TAIL = re.compile(
    r"PUSH32\(esp,\s*0x(0[01][0-9A-F]{6})u\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?RECOMP_FLAGS_OUT\(\);\s*esp\s*\+=\s*4;\s*\{\s*RECOMP_REGS_OUT\(\);\s*return;\s*\}[^\n]*"
)


def rewrite_src(src):
    c = [0, 0, 0, 0]

    def r_jmp_imm(m):
        ret_va, tgt_va = int(m.group(1), 16), int(m.group(2), 16)
        if not (DIA_LO <= ret_va < DIA_HI) or not (TEXT_LO <= tgt_va < DIA_HI) or abs(tgt_va - ret_va) < 0x20:
            return m.group(0)
        c[0] += 1
        return f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (TEXT_LO <= int(tgt[:-1], 16) < DIA_HI):
            return m.group(0)
        c[1] += 1
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_jmp_mem(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        c[2] += 1
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret_tail(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (TEXT_LO <= int(tgt[:-1], 16) < DIA_HI):
            return m.group(0)
        c[3] += 1
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    s = PAT_JMP_IMM.sub(r_jmp_imm, src)
    s = PAT_PUSH_RET.sub(r_push_ret, s)
    s = PAT_JMP_MEM.sub(r_jmp_mem, s)
    s = PAT_PUSH_RET_TAIL.sub(r_push_ret_tail, s)
    return s, c


def scan_missing_in_dirs(dir_list, known):
    miss_dia, miss_text = set(), set()
    icall_re = re.compile(r"RECOMP_(?:ICALL|ITAIL)\(0x([0-9A-F]{8})u\)")
    for pdir in dir_list:
        if not os.path.isdir(pdir):
            continue
        for fn in os.listdir(pdir):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            s = open(os.path.join(pdir, fn)).read()
            for m in icall_re.finditer(s):
                va = int(m.group(1), 16)
                if va not in known:
                    if DIA_LO <= va < DIA_HI:
                        miss_dia.add(va)
                    elif TEXT_LO <= va < TEXT_HI:
                        miss_text.add(va)
    return miss_dia, miss_text


def lift_set(out_dir, cat_path, cs, ce, va_set, ib, split=300):
    os.makedirs(out_dir, exist_ok=True)
    # Remove stale chunk files so lift_image starts clean
    for fn in os.listdir(out_dir):
        if fn.endswith(".c") or fn.endswith(".h"):
            os.remove(os.path.join(out_dir, fn))
    vas = sorted(va_set)
    json.dump(
        {
            "exe": EXE_PATH,
            "image_base": ib,
            "code_start": cs,
            "code_end": ce,
            "count": len(vas),
            "functions": [{"address": a, "entry_kind": "start"} for a in vas],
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
        return drive32.lift_image(EXE_PATH, cat_path, out_dir, seeds=vas, split=split, precise_carry=True)
    finally:
        drive32.analyze_pe = orig_an


def finalize_dir(out_dir, existing):
    txt = open(os.path.join(out_dir, "recomp_part.c")).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    fn_re = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")
    lbl_re = re.compile(r"^\s*(L_[0-9A-F]{8}):", re.M)
    case_re = re.compile(r"^\s*case 0x[0-9A-F]{8}u:\s*goto (L_[0-9A-F]{8});\s*$")
    goto_re = re.compile(r"goto (L_([0-9A-F]{8}));")
    kept = rem = dc = dg = 0
    for fn in sorted(os.listdir(out_dir)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(out_dir, fn)
        lines = open(p).readlines()
        chunks, cur, in_fn, depth = [], [], False, 0
        for line in lines:
            if not in_fn and fn_re.match(line):
                if cur:
                    chunks.append((False, cur))
                    cur = []
                in_fn = True
                depth = line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            elif in_fn:
                depth += line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            else:
                cur.append(line)
        if cur:
            chunks.append((in_fn, cur))

        out, changed = [], False
        for is_fn, flines in chunks:
            if not is_fn:
                out.extend(flines)
                continue
            m = fn_re.match(flines[0])
            va = int(m.group(2), 16)
            if va in existing:
                rem += 1
                changed = True
                continue
            kept += 1
            defined = set(lbl_re.findall("".join(flines)))
            for line in flines:
                mc = case_re.match(line)
                if mc and mc.group(1) not in defined:
                    dc += 1
                    changed = True
                    continue

                def rg(gm):
                    nonlocal dg
                    if gm.group(1) in defined:
                        return gm.group(0)
                    dg += 1
                    return f"{{ RECOMP_ITAIL(0x{gm.group(2)}u); {{ RECOMP_REGS_OUT(); return; }} }}"

                nl = goto_re.sub(rg, line)
                if nl != line:
                    changed = True
                out.append(nl)
        if changed:
            open(p, "w", newline="\n").writelines(out)
    return kept, rem, dc, dg


def main():
    t0 = time.time()
    disp_txt = open(os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")).read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}
    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase

    all_base_paths = [os.path.join(ROOT, d) for d in BASE_DIRS]
    miss_dia, miss_text = scan_missing_in_dirs(all_base_paths, existing)
    print(f"[*] Round 0 initial gaps: dia={len(miss_dia)}, text={len(miss_text)}", flush=True)

    col_dia = set(miss_dia)
    col_text = set(miss_text)
    for rnd in range(5):
        if col_dia and (rnd == 0 or new_d):
            st_d, _ = lift_set(OUT_DIA, os.path.join(ROOT, "work", "gap_dia_cat.json"), DIA_LO, DIA_HI, col_dia, ib, split=250)
            tot_c = [0, 0, 0, 0]
            for fn in sorted(os.listdir(OUT_DIA)):
                if fn.endswith(".c") and fn != "recomp_part.c":
                    p = os.path.join(OUT_DIA, fn)
                    s = open(p).read()
                    ns, c = rewrite_src(s)
                    if sum(c):
                        open(p, "w", newline="\n").write(ns)
                        for i in range(4):
                            tot_c[i] += c[i]
            print(f"  [rnd {rnd}] gen_gap_dia: {st_d} | rewrote obf={tot_c}", flush=True)
        if col_text and (rnd == 0 or new_t):
            st_t, _ = lift_set(OUT_TEXT, os.path.join(ROOT, "work", "gap_text_cat.json"), TEXT_LO, TEXT_HI, col_text, ib, split=300)
            print(f"  [rnd {rnd}] gen_gap_text: {st_t}", flush=True)

        known = existing | col_dia | col_text
        # Also include any outside-catalog entries lifted inside OUT_DIA / OUT_TEXT
        for od in (OUT_DIA, OUT_TEXT):
            rp = os.path.join(od, "recomp_part.c")
            if os.path.exists(rp):
                known |= {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(rp).read())}
        nd, nt = scan_missing_in_dirs([OUT_DIA, OUT_TEXT], known)
        new_d = nd - col_dia
        new_t = nt - col_text
        print(f"  [rnd {rnd}] new nested gaps: dia={len(new_d)}, text={len(new_t)}", flush=True)
        if not new_d and not new_t:
            break
        col_dia |= new_d
        col_text |= new_t

    kd, rd, dcd, dgd = finalize_dir(OUT_DIA, existing)
    kt, rt, dct, dgt = finalize_dir(OUT_TEXT, existing)
    print(f"[*] Finalize gen_gap_dia : kept={kd}, dups_rm={rd}, dang_case={dcd}, dang_goto={dgd}", flush=True)
    print(f"[*] Finalize gen_gap_text: kept={kt}, dups_rm={rt}, dang_case={dct}, dang_goto={dgt}", flush=True)
    print(f"[*] Done in {time.time()-t0:.1f}s", flush=True)


if __name__ == "__main__":
    main()
