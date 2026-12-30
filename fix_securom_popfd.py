#!/usr/bin/env python3
"""Rewrite ALL 41 `pushfd; sub/add dword ptr [esp + 4], K; popfd; ret` VM/stub sites
across all lifted gen* dirs to tail-jump via RECOMP_ITAIL(_rt) instead of dropping _rt."""
import argparse
import glob
import os
import re
from collections import Counter

ROOT = r"C:\Project\nfsps-android"
DIRS = [
    "gen", "gen_cont", "gen_boot_text", "gen_miss_text", "gen_text_closure",
    "gen_dia2", "gen_dia_rest", "gen_dia_closure", "gen_securom",
    "gen_miss_dia", "gen_miss_dia2", "gen_miss_dia3",
]
PAT_RET = re.compile(
    r"^(\s*)RECOMP_FLAGS_OUT\(\); esp \+= 4; \{ RECOMP_REGS_OUT\(\); return; \} /\* (0x[0-9A-Fa-f]+): ret\s*\*/\s*$"
)
PAT_ADJ4 = re.compile(
    r"MEM32\(esp \+ 0x4\) = MEM32\(esp \+ 0x4\) [+-] (?:0x[0-9A-Fa-f]+u|\d+u?); /\* 0x[0-9A-Fa-f]+: (?:add|sub) dword ptr \[esp \+ 4\],"
)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()

    stats = Counter()
    touched = []
    for d in DIRS:
        dp = os.path.join(ROOT, d)
        if not os.path.isdir(dp):
            continue
        for fn in sorted(glob.glob(os.path.join(dp, "recomp_*.c"))):
            bn = os.path.basename(fn)
            if "dispatch" in bn or "part" in bn:
                continue
            lines = open(fn, "r", errors="ignore").read().splitlines(keepends=True)
            changed = False
            for i, line in enumerate(lines):
                m = PAT_RET.match(line.rstrip("\r\n"))
                if not m:
                    continue
                indent, rva = m.group(1), m.group(2)
                eol = "\r\n" if line.endswith("\r\n") else "\n"
                # Walk backwards within current basic block (allowing labels) up to 16 lines
                lo = max(0, i - 16)
                for j in range(i - 1, lo - 1, -1):
                    s = lines[j].strip()
                    if s.startswith(("RECOMP_ENTER", "}", "RECOMP_CALL", "RECOMP_ICALL", "goto ")):
                        lo = j + 1
                        break
                blk = lines[lo:i]
                ai = next((k for k in range(len(blk) - 1, -1, -1) if PAT_ADJ4.search(blk[k])), -1)
                if ai < 0:
                    continue
                # Must be strictly: [nop...] popfd [nop...] ret
                after_ops = [
                    cm.group(1).strip()
                    for bl in blk[ai + 1 :]
                    for cm in [re.search(r"/\* 0x[0-9A-Fa-f]+: ([^*]+?)\s*\*/", bl)]
                    if cm
                ]
                if after_ops != ["popfd"]:
                    continue
                stats[d] += 1
                if args.apply:
                    lines[i] = (
                        f"{indent}{{ uint32_t _rt = MEM32(esp); esp += 4; "
                        f"RECOMP_FLAGS_OUT(); RECOMP_ITAIL(_rt); "
                        f"{{ RECOMP_REGS_OUT(); return; }} }} "
                        f"/* obf-popfd-ret {rva} */{eol}"
                    )
                    changed = True
            if changed:
                with open(fn, "w", newline="") as f:
                    f.writelines(lines)
                touched.append(f"{d}/{bn}")

    print(f"TOTAL pushfd/popfd adj4+ret rewritten: {sum(stats.values())}")
    for d in DIRS:
        if stats[d]:
            print(f"  {d:18s}: {stats[d]:4d}")
    if args.apply:
        print(f"APPLIED to {len(touched)} files: {touched}")
    else:
        print("DRY RUN (pass --apply to write).")


if __name__ == "__main__":
    main()
