#!/usr/bin/env python3
"""Fix all self-calls `RECOMP_ICALL(X); RECOMP_FLAGS_IN(); RECOMP_ITAIL(X);` back to
`PUSH32(esp, X); RECOMP_FLAGS_OUT(); RECOMP_ITAIL(X); { RECOMP_REGS_OUT(); return; }`.

Also inspects every target `sub_X` for `add/sub dword ptr [esp + 4], K` and reports
any computed return address `X +/- K` missing from `gen_merged/recomp_dispatch_all.c`.
"""
import argparse
import glob
import os
import re
from collections import Counter

ROOT = r"C:\Project\nfsps-android"
DIRS = [
    "gen",
    "gen_cont",
    "gen_boot_text",
    "gen_miss_text",
    "gen_text_closure",
    "gen_dia2",
    "gen_dia_rest",
    "gen_dia_closure",
    "gen_securom",
    "gen_miss_dia",
    "gen_miss_dia2",
    "gen_miss_dia3",
]

PAT_SELF = re.compile(
    r"RECOMP_ICALL\((0x[0-9A-Fa-f]{7,8}u)\);\s*RECOMP_FLAGS_IN\(\);\s*RECOMP_ITAIL\(\1\);\s*\{\s*RECOMP_REGS_OUT\(\);\s*return;\s*\}"
)
PAT_ADJ4 = re.compile(
    r"MEM32\(esp \+ 0x4\) = MEM32\(esp \+ 0x4\) ([+-]) (0x[0-9A-Fa-f]+u|\d+u?);"
)


def index_func_adj4():
    """Map va -> (sign*kval or None, has_obf_adj4_ret) for all sub_XXXXXXXX defs."""
    info = {}
    for d in DIRS:
        dp = os.path.join(ROOT, d)
        if not os.path.isdir(dp):
            continue
        for fn in glob.glob(os.path.join(dp, "recomp_*.c")):
            bn = os.path.basename(fn)
            if "dispatch" in bn or "part" in bn:
                continue
            txt = open(fn, "r", errors="ignore").read()
            for m in re.finditer(r"^void sub_([0-9A-F]{8})\(void\)\s*\{", txt, re.M):
                va = int(m.group(1), 16)
                body_end = txt.find("\n}\n", m.end())
                body = txt[m.end() : body_end if body_end != -1 else m.end() + 4000]
                if len(body) > 4000:
                    body = body[:4000]
                adjs = []
                for am in PAT_ADJ4.finditer(body):
                    sign = 1 if am.group(1) == "+" else -1
                    kval = int(am.group(2).rstrip("u"), 0)
                    adjs.append(sign * kval)
                info[va] = (adjs, "obf-adj4-ret" in body, "obf-thunk-ret" in body, d + "/" + bn)
    return info


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()

    disp_txt = open(os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")).read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    finfo = index_func_adj4()

    by_dir = Counter()
    touched = []
    targets = set()
    missing_rets = {}
    resolved_rets = set()
    non_adj4_targets = []
    not_found_targets = []

    for d in DIRS:
        dp = os.path.join(ROOT, d)
        if not os.path.isdir(dp):
            continue
        for fn in sorted(glob.glob(os.path.join(dp, "recomp_*.c"))):
            bn = os.path.basename(fn)
            if "dispatch" in bn or "part" in bn:
                continue
            src = open(fn, "r", errors="ignore").read()

            def repl(m):
                lit = m.group(1)
                va = int(lit[:-1], 16)
                targets.add(va)
                by_dir[d] += 1
                return f"PUSH32(esp, {lit}); RECOMP_FLAGS_OUT(); RECOMP_ITAIL({lit}); {{ RECOMP_REGS_OUT(); return; }}"

            new_src, n = PAT_SELF.subn(repl, src)
            if n:
                if args.apply:
                    with open(fn, "w", newline="") as f:
                        f.write(new_src)
                touched.append((f"{d}/{bn}", n))

    for va in sorted(targets):
        fi = finfo.get(va)
        if not fi:
            not_found_targets.append(va)
            continue
        adjs, has_obf_adj4, has_thunk, loc = fi
        if not adjs:
            non_adj4_targets.append((va, loc, has_obf_adj4, has_thunk))
            continue
        for off in adjs:
            rva = (va + off) & 0xFFFFFFFF
            resolved_rets.add(rva)
            if rva not in existing:
                missing_rets.setdefault(rva, []).append(f"0x{va:08X} {off:+d} ({loc})")

    print(f"Total self-calls rewritten: {sum(by_dir.values())} (unique targets: {len(targets)})")
    for d in DIRS:
        if by_dir[d]:
            print(f"  {d:18s}: {by_dir[d]:4d}")

    print(f"\nTargets without adj4 in first 4KB: {len(non_adj4_targets)}")
    for va, loc, ha, ht in non_adj4_targets[:15]:
        print(f"  0x{va:08X}  ({loc})  obf_adj4={ha} thunk={ht}")

    if not_found_targets:
        print(f"\nTargets NOT found in lifted defs: {[f'0x{x:08X}' for x in not_found_targets]}")

    print(f"\nStatically computed <ret> VAs: {len(resolved_rets)}, MISSING from dispatch: {len(missing_rets)}")
    for rva in sorted(missing_rets):
        print(f"  MISSING 0x{rva:08X}  <- {missing_rets[rva][0]}")

    print(f"\nTouched files ({len(touched)}):")
    for t, n in touched:
        print(f"  {t} ({n})")

    if not args.apply:
        print("\nDRY RUN (pass --apply to write).")
    else:
        print("\nAPPLIED.")


if __name__ == "__main__":
    main()
