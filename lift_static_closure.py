#!/usr/bin/env python3
"""Fixed-point closure lifter for ALL remaining static RECOMP_ICALL / RECOMP_ITAIL gaps
across all generated game C directories (dia + .text), with full SecuROM obfuscated-call
rewriting, O(N) duplicate stripping, dangling-label cleanup, and data-page size guarding."""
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
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

SCAN_DIRS = [
    "gen",
    "gen_cont",
    "gen_boot_text",
    "gen_miss_text",
    "gen_securom",
    "gen_dia2",
    "gen_miss_dia",
    "gen_miss_dia2",
    "gen_miss_dia3",
    "gen_dia_rest",
]
OUT_TEXT = os.path.join(ROOT, "gen_text_closure")
OUT_DIA = os.path.join(ROOT, "gen_dia_closure")

CALL_RE = re.compile(r"RECOMP_(?:ICALL|ITAIL)\(0x([0-9A-F]{8})u\)")
FN_RE = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")
FN_RE_M = re.compile(r"^void sub_[0-9A-F]{8}\(void\)\s*\{", re.M)
LBL_RE = re.compile(r"^\s*(L_[0-9A-F]{8}):", re.M)
CASE_RE = re.compile(r"^\s*case 0x[0-9A-F]{8}u:\s*goto (L_[0-9A-F]{8});\s*$")
GOTO_RE = re.compile(r"goto (L_([0-9A-F]{8}));")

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


def rewrite_obf_in_src(src, known, missing_rets):
    c = [0, 0, 0, 0]

    def r_jmp_imm(m):
        ret_va, tgt_va = int(m.group(1), 16), int(m.group(2), 16)
        if not (DIA_LO <= ret_va < DIA_HI) or not (TEXT_LO <= tgt_va < DIA_HI) or abs(tgt_va - ret_va) < 0x20:
            return m.group(0)
        c[0] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (TEXT_LO <= int(tgt[:-1], 16) < DIA_HI):
            return m.group(0)
        c[1] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_jmp_mem(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        c[2] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    def r_push_ret_tail(m):
        ret_va, tgt = int(m.group(1), 16), m.group(2)
        if not (DIA_LO <= ret_va < DIA_HI):
            return m.group(0)
        if tgt.startswith("0x") and not (TEXT_LO <= int(tgt[:-1], 16) < DIA_HI):
            return m.group(0)
        c[3] += 1
        if ret_va not in known:
            missing_rets.add(ret_va)
        return f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }}"

    s = PAT_JMP_IMM.sub(r_jmp_imm, src)
    s = PAT_PUSH_RET.sub(r_push_ret, s)
    s = PAT_JMP_MEM.sub(r_jmp_mem, s)
    s = PAT_PUSH_RET_TAIL.sub(r_push_ret_tail, s)
    return s, c


def scan_missing(dirs, existing):
    mt, md = set(), set()
    for d in dirs:
        if not os.path.isdir(d):
            continue
        for fn in os.listdir(d):
            if not fn.endswith(".c") or fn in ("recomp_part.c", "recomp_dispatch.c", "recomp_dispatch_all.c"):
                continue
            s = open(os.path.join(d, fn), errors="replace").read()
            for m in CALL_RE.finditer(s):
                va = int(m.group(1), 16)
                if va not in existing:
                    if TEXT_LO <= va < TEXT_HI:
                        mt.add(va)
                    elif DIA_LO <= va < DIA_HI:
                        md.add(va)
    return mt, md


def lift_scoped(cat_path, out_dir, ib, cs, ce, func_list, split=300):
    os.makedirs(out_dir, exist_ok=True)
    # Remove stale recomp_*.c so old rounds don't linger
    for fn in os.listdir(out_dir):
        if fn.startswith("recomp_") and fn.endswith(".c"):
            os.remove(os.path.join(out_dir, fn))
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


def finalize_dir(out_dir, existing):
    # Emit recomp_funcs.h
    rp = os.path.join(out_dir, "recomp_part.c")
    if not os.path.exists(rp):
        return 0, 0, 0, 0, []
    txt = open(rp).read()
    syms = sorted(set(re.findall(r"\b(sub_[0-9A-F]{8})\b", txt)))
    with open(os.path.join(out_dir, "recomp_funcs.h"), "w", newline="\n") as fh:
        fh.write("#pragma once\n#include <stdint.h>\n\n")
        for s in syms:
            fh.write(f"void {s}(void);\n")

    # Single-pass O(N) dup strip + dangling label fix + huge-function audit
    removed = kept = tc = tg = 0
    huge = []
    for fn in sorted(os.listdir(out_dir)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(out_dir, fn)
        lines = open(p).readlines()
        out_lines = []
        skipping = False
        depth = 0
        changed = False
        # First pass: split into non-fn / fn chunks and drop dups
        chunks = []
        cur = []
        in_fn = False
        for line in lines:
            if not skipping:
                m = FN_RE.match(line)
                if m:
                    va = int(m.group(2), 16)
                    d = line.count("{") - line.count("}")
                    if va in existing:
                        removed += 1
                        changed = True
                        if d > 0:
                            skipping = True
                            depth = d
                        continue
                    kept += 1
                    if cur:
                        chunks.append((in_fn, cur))
                        cur = []
                    in_fn = True
                    depth = d
                    cur.append(line)
                    if depth <= 0:
                        chunks.append((True, cur))
                        cur = []
                        in_fn = False
                    continue
                if in_fn:
                    depth += line.count("{") - line.count("}")
                    cur.append(line)
                    if depth <= 0:
                        chunks.append((True, cur))
                        cur = []
                        in_fn = False
                else:
                    cur.append(line)
            else:
                depth += line.count("{") - line.count("}")
                if depth <= 0:
                    skipping = False
        if cur:
            chunks.append((in_fn, cur))

        for is_fn, flines in chunks:
            if not is_fn:
                out_lines.extend(flines)
                continue
            body = "".join(flines)
            if len(body) > 2_000_000:
                m0 = FN_RE.match(flines[0])
                huge.append((fn, m0.group(1) if m0 else "?", len(body)))
            defined = set(LBL_RE.findall(body))
            for line in flines:
                mc = CASE_RE.match(line)
                if mc and mc.group(1) not in defined:
                    tc += 1
                    changed = True
                    continue

                def rg(m):
                    nonlocal tg, changed
                    if m.group(1) in defined:
                        return m.group(0)
                    tg += 1
                    changed = True
                    return f"{{ RECOMP_ITAIL(0x{m.group(2)}u); {{ RECOMP_REGS_OUT(); return; }} }}"

                out_lines.append(GOTO_RE.sub(rg, line))

        if changed:
            open(p, "w", newline="\n").writelines(out_lines)
    return kept, removed, tc, tg, huge


def main():
    t0 = time.time()
    disp_txt = open(os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")).read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}
    print(f"[*] Existing merged dispatch entries: {len(existing)}", flush=True)

    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase

    seed_dirs = [os.path.join(ROOT, d) for d in SCAN_DIRS]
    text_roots, dia_roots = scan_missing(seed_dirs, existing)
    print(f"[*] Initial static gaps: .text={len(text_roots)}, dia={len(dia_roots)}", flush=True)

    for rnd in range(5):
        print(f"=== Round {rnd}: text_roots={len(text_roots)}, dia_roots={len(dia_roots)} ===", flush=True)
        if text_roots:
            st_t, _ = lift_scoped(
                os.path.join(ROOT, "work", "text_closure_cat.json"),
                OUT_TEXT, ib, TEXT_LO, TEXT_HI, sorted(text_roots), split=300,
            )
            print(f"  OUT_TEXT: {st_t}", flush=True)
        if dia_roots:
            st_d, _ = lift_scoped(
                os.path.join(ROOT, "work", "dia_closure_cat.json"),
                OUT_DIA, ib, DIA_LO, DIA_HI, sorted(dia_roots), split=250,
            )
            print(f"  OUT_DIA:  {st_d}", flush=True)

        # Rewrite obfuscated calls in OUT_DIA (and check for new return targets)
        known = existing | text_roots | dia_roots
        obf_tot = [0, 0, 0, 0]
        new_rets = set()
        if os.path.isdir(OUT_DIA):
            for fn in sorted(os.listdir(OUT_DIA)):
                if not fn.endswith(".c") or fn == "recomp_part.c":
                    continue
                p = os.path.join(OUT_DIA, fn)
                s = open(p).read()
                ns, c = rewrite_obf_in_src(s, known, new_rets)
                if sum(c):
                    open(p, "w", newline="\n").write(ns)
                    for i in range(4):
                        obf_tot[i] += c[i]
        print(f"  rewrote obf in OUT_DIA: {obf_tot}, new_rets={len(new_rets)}", flush=True)

        # Also check OUT_TEXT + OUT_DIA for any newly emitted missing ICALL/ITAIL targets
        new_mt, new_md = scan_missing([OUT_TEXT, OUT_DIA], known)
        add_t = new_mt - text_roots
        add_d = (new_md | new_rets) - dia_roots
        # Only keep DIA_LO..DIA_HI in add_d
        add_d = {a for a in add_d if DIA_LO <= a < DIA_HI and a not in existing}
        add_t = {a for a in add_t if TEXT_LO <= a < TEXT_HI and a not in existing}
        print(f"  round {rnd} delta: +text={len(add_t)}, +dia={len(add_d)}", flush=True)
        if not add_t and not add_d:
            break
        text_roots |= add_t
        dia_roots |= add_d

    # Finalize both output directories (O(N) dup strip + dangling label fix + huge check)
    kt, rt, tct, tgt, ht = finalize_dir(OUT_TEXT, existing)
    print(f"[*] Finalized OUT_TEXT: kept={kt}, dups_removed={rt}, dang_cases={tct}, dang_gotos={tgt}, huge={ht}", flush=True)
    kd, rd, tcd, tgd, hd = finalize_dir(OUT_DIA, existing | text_roots)
    print(f"[*] Finalized OUT_DIA:  kept={kd}, dups_removed={rd}, dang_cases={tcd}, dang_gotos={tgd}, huge={hd}", flush=True)

    # Final verification audit across ALL dirs + OUT_TEXT + OUT_DIA
    final_known = set(existing)
    for d in (OUT_TEXT, OUT_DIA):
        rp = os.path.join(d, "recomp_part.c")
        if os.path.exists(rp):
            final_known |= {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", open(rp).read())}
    rem_t, rem_d = scan_missing(seed_dirs + [OUT_TEXT, OUT_DIA], final_known)
    print(f"[*] FINAL static gap audit: .text={len(rem_t)}, dia={len(rem_d)} | total_time={time.time()-t0:.1f}s", flush=True)
    if rem_t:
        print("  rem_t sample:", [hex(x) for x in sorted(rem_t)[:15]])
    if rem_d:
        print("  rem_d sample:", [hex(x) for x in sorted(rem_d)[:15]])


if __name__ == "__main__":
    main()
