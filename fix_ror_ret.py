#!/usr/bin/env python3
"""Rewrite all 10 `ror dword ptr [esp], cl; add dword ptr [esp], eax; ret` VM exits
across all 12 lifted gen* dirs to tail-jump via RECOMP_ITAIL(_rt)."""
import glob, os, re

ROOT = r"C:\Project\nfsps-android"
DIRS = [
    "gen", "gen_cont", "gen_boot_text", "gen_miss_text", "gen_text_closure",
    "gen_dia2", "gen_dia_rest", "gen_dia_closure", "gen_securom",
    "gen_miss_dia", "gen_miss_dia2", "gen_miss_dia3",
]
PAT_RET = re.compile(
    r"^(\s*)RECOMP_FLAGS_OUT\(\); esp \+= 4; \{ RECOMP_REGS_OUT\(\); return; \} /\* (0x[0-9A-Fa-f]+): ret\s*\*/\s*$"
)

total = 0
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
            win = "".join(lines[max(0, i - 10) : i])
            if "add dword ptr [esp]," in win and "ror dword ptr [esp]" in win:
                lines[i] = (
                    f"{indent}{{ uint32_t _rt = MEM32(esp); esp += 4; "
                    f"RECOMP_FLAGS_OUT(); RECOMP_ITAIL(_rt); "
                    f"{{ RECOMP_REGS_OUT(); return; }} }} "
                    f"/* obf-ror-add-ret {rva} */{eol}"
                )
                changed = True
                total += 1
        if changed:
            with open(fn, "w", newline="") as f:
                f.writelines(lines)
            touched.append(f"{d}/{bn}")

print(f"Rewrote {total} ror+add+ret sites in {len(touched)} files: {touched}")
