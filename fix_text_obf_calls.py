#!/usr/bin/env python3
"""Rewrite unrewritten SecuROM obfuscated call idioms across .text gen* (and missed dia*):
  1. push <ret>; jmp <imm>          (where 0 < ret - jva <= 0x100 and abs(tgt - ret) >= 0x10)
  2. push <ret>; push <tgt|mem>; ret (where 0 < ret - pva <= 0x100)
  3. push <ret>; jmp [mem]          (where 0 < ret - pva <= 0x100)
Notice in push+jmp, we ALSO check whether the target label in that file is an external
RECOMP_ITAIL stub (vs internal basic block) to guarantee zero false positives!
Wait: if --apply is passed, rewrites files in-place, prints the list of touched .c files,
and checks missing <ret> VAs against gen_merged/recomp_dispatch_all.c.
"""
import argparse
import os
import re

TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
CODE_LO, CODE_HI = 0x00401000, 0x01F687E2

DIRS = [
    r"C:\Project\nfsps-android\gen",
    r"C:\Project\nfsps-android\gen_cont",
    r"C:\Project\nfsps-android\gen_boot_text",
    r"C:\Project\nfsps-android\gen_miss_text",
    r"C:\Project\nfsps-android\gen_text_closure",
    r"C:\Project\nfsps-android\gen_dia2",
    r"C:\Project\nfsps-android\gen_dia_rest",
    r"C:\Project\nfsps-android\gen_dia_closure",
    r"C:\Project\nfsps-android\gen_securom",
    r"C:\Project\nfsps-android\gen_miss_dia",
    r"C:\Project\nfsps-android\gen_miss_dia2",
    r"C:\Project\nfsps-android\gen_miss_dia3",
]

# Shape 1: push <ret>; jmp <imm>
PAT_JMP_IMM = re.compile(
    r"PUSH32\(esp,\s*0x([0-9A-Fa-f]{7,8})u\);\s*/\*\s*0x([0-9A-Fa-f]+):\s*push\s+0x[0-9a-f]+\s*\*/\s*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?goto L_([0-9A-F]{8});\s*/\*\s*0x([0-9A-Fa-f]+):\s*jmp\s+0x[0-9a-f]+\s*\*/",
    re.M,
)

# Shape 2: push <ret>; push <imm|MEM32>; ret
PAT_PUSH_RET = re.compile(
    r"PUSH32\(esp,\s*0x([0-9A-Fa-f]{7,8})u\);\s*/\*\s*0x([0-9A-Fa-f]+):\s*push\s+0x[0-9a-f]+\s*\*/\s*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{7,8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*uint32_t _rt = MEM32\(esp\); esp \+= 4; RECOMP_FLAGS_OUT\(\); if \(_rt != RECOMP_RETADDR\) RECOMP_RET_JUMP\(_rt\); \{ RECOMP_REGS_OUT\(\); return; \} \}[^\n]*",
    re.M,
)

# Shape 3: push <ret>; jmp [mem]
PAT_JMP_MEM = re.compile(
    r"PUSH32\(esp,\s*0x([0-9A-Fa-f]{7,8})u\);\s*/\*\s*0x([0-9A-Fa-f]+):\s*push\s+0x[0-9a-f]+\s*\*/\s*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?\{\s*_itail_tgt\s*=\s*\(uint32_t\)\((MEM32\([^)]+\))\);\s*goto _ljump;\s*\}",
    re.M,
)

# Also catch plain `esp += 4; return;` ret shape just in case
PAT_PUSH_RET2 = re.compile(
    r"PUSH32\(esp,\s*0x([0-9A-Fa-f]{7,8})u\);\s*/\*\s*0x([0-9A-Fa-f]+):\s*push\s+0x[0-9a-f]+\s*\*/\s*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?PUSH32\(esp,\s*(0x[0-9A-F]{7,8}u|MEM32\([^)]+\))\);[^\n]*\n"
    r"\s*(?:L_[0-9A-F]{8}:\s*\n\s*)?RECOMP_FLAGS_OUT\(\);\s*esp \+= 4;\s*\{\s*RECOMP_REGS_OUT\(\);\s*return;\s*\}[^\n]*",
    re.M,
)


def rewrite_file(src, existing, missing_rets, missing_tgts, stats):
    # Pre-find external tail labels L_XXXXXXXX: RECOMP_ITAIL(...)
    ext_tails = set(re.findall(r"\bL_([0-9A-F]{8}):\s*RECOMP_ITAIL\(", src))
    internal_skip = 0

    def r_jmp_imm(m):
        nonlocal internal_skip
        ret_va = int(m.group(1), 16)
        pva = int(m.group(2), 16)
        tgt_hex = m.group(3).upper()
        tgt_va = int(tgt_hex, 16)
        jva = int(m.group(4), 16)
        if not (CODE_LO <= ret_va < CODE_HI and CODE_LO <= tgt_va < CODE_HI):
            return m.group(0)
        if not (0 < ret_va - jva <= 0x100):
            return m.group(0)
        if tgt_va == ret_va or abs(tgt_va - ret_va) < 0x10:
            return m.group(0)
        # Rewrite if target is an external tail stub OR a known function in dispatch table
        if tgt_hex not in ext_tails and tgt_va not in existing:
            internal_skip += 1
            return m.group(0)
        stats[0] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        if tgt_va not in existing:
            missing_tgts.add(tgt_va)
        return (
            f"RECOMP_ICALL(0x{tgt_va:08X}u); RECOMP_FLAGS_IN(); "
            f"RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }} "
            f"/* obf push+jmp 0x{pva:08X}->0x{tgt_va:08X} ret=0x{ret_va:08X} */"
        )

    def r_push_ret(m):
        ret_va = int(m.group(1), 16)
        pva = int(m.group(2), 16)
        tgt = m.group(3)
        if not (CODE_LO <= ret_va < CODE_HI):
            return m.group(0)
        if not (0 < ret_va - pva <= 0x100):
            return m.group(0)
        if tgt.startswith("0x"):
            tva = int(tgt[:-1], 16)
            if not (CODE_LO <= tva < CODE_HI) or abs(tva - ret_va) < 0x10:
                return m.group(0)
            if tva not in existing:
                missing_tgts.add(tva)
        stats[1] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        return (
            f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); "
            f"RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }} "
            f"/* obf push+push+ret 0x{pva:08X} ret=0x{ret_va:08X} */"
        )

    def r_jmp_mem(m):
        ret_va = int(m.group(1), 16)
        pva = int(m.group(2), 16)
        tgt = m.group(3)
        if not (CODE_LO <= ret_va < CODE_HI):
            return m.group(0)
        if not (0 < ret_va - pva <= 0x100):
            return m.group(0)
        stats[2] += 1
        if ret_va not in existing:
            missing_rets.add(ret_va)
        return (
            f"RECOMP_ICALL({tgt}); RECOMP_FLAGS_IN(); "
            f"RECOMP_ITAIL(0x{ret_va:08X}u); {{ RECOMP_REGS_OUT(); return; }} "
            f"/* obf push+jmp[mem] 0x{pva:08X} ret=0x{ret_va:08X} */"
        )

    s = PAT_JMP_IMM.sub(r_jmp_imm, src)
    s = PAT_PUSH_RET.sub(r_push_ret, s)
    s = PAT_PUSH_RET2.sub(r_push_ret, s)
    s = PAT_JMP_MEM.sub(r_jmp_mem, s)
    stats[3] += internal_skip
    return s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()

    disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    missing_rets = set()
    missing_tgts = set()
    touched = []
    tot = [0, 0, 0, 0]
    for d in DIRS:
        if not os.path.isdir(d):
            continue
        dtot = [0, 0, 0, 0]
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".c") or "dispatch" in fn or fn == "recomp_part.c":
                continue
            p = os.path.join(d, fn)
            s = open(p, encoding="utf-8", errors="replace").read()
            c = [0, 0, 0, 0]
            ns = rewrite_file(s, existing, missing_rets, missing_tgts, c)
            if c[0] + c[1] + c[2]:
                touched.append((os.path.basename(d), fn, c[:3]))
                if args.apply:
                    open(p, "w", encoding="utf-8", newline="\n").write(ns)
            for i in range(4):
                dtot[i] += c[i]
                tot[i] += c[i]
        if sum(dtot):
            print(f"{os.path.basename(d):18s}: jmp_imm={dtot[0]:4d} push_ret={dtot[1]:4d} jmp_mem={dtot[2]:4d} internal_skip={dtot[3]:4d}")

    miss_text = sorted(a for a in missing_rets if TEXT_LO <= a < TEXT_HI)
    miss_dia = sorted(a for a in missing_rets if 0x010EA000 <= a < CODE_HI)
    print(f"TOTAL: jmp_imm={tot[0]} push_ret={tot[1]} jmp_mem={tot[2]} internal_skip={tot[3]} touched_files={len(touched)}")
    print(f"Missing rets: text={len(miss_text)} (has 0x00465331={0x00465331 in miss_text}), dia={len(miss_dia)}")
    print(f"Missing tgts: {len(missing_tgts)} ({[hex(x) for x in sorted(missing_tgts)[:12]]})")
    if miss_text:
        print("  sample miss_text:", [hex(x) for x in miss_text[:12]])
    if miss_dia:
        print("  sample miss_dia:", [hex(x) for x in miss_dia[:12]])
    if args.apply:
        import json
        json.dump(
            {"touched": touched, "miss_text": miss_text, "miss_dia": miss_dia, "miss_tgts": sorted(missing_tgts)},
            open(r"C:\Project\nfsps-android\work\v20_obf_report.json", "w"),
            indent=2,
        )
        print("Wrote work/v20_obf_report.json")


if __name__ == "__main__":
    main()
