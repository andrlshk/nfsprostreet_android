#!/usr/bin/env python3
"""O(N) single-pass duplicate stripper for gen_boot_text/ against existing dispatch table."""
import os
import re
import time

t0 = time.time()
disp_txt = open(r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c").read()
existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}
d = r"C:\Project\nfsps-android\gen_boot_text"
FN_RE = re.compile(r"^void (sub_([0-9A-F]{8}))\(void\)\s*\{")

removed = 0
kept = 0
huge = []
for fn in sorted(os.listdir(d)):
    if not fn.endswith(".c") or fn in ("recomp_part.c",):
        continue
    p = os.path.join(d, fn)
    lines = open(p).readlines()
    out = []
    skipping = False
    depth = 0
    fn_start_len = 0
    fn_name = None
    file_changed = False
    for line in lines:
        if not skipping:
            m = FN_RE.match(line)
            if m:
                va = int(m.group(2), 16)
                depth = line.count("{") - line.count("}")
                if va in existing:
                    removed += 1
                    file_changed = True
                    if depth > 0:
                        skipping = True
                    continue
                else:
                    kept += 1
                    fn_name = m.group(1)
                    fn_start_len = sum(len(x) for x in out)
            out.append(line)
        else:
            depth += line.count("{") - line.count("}")
            if depth <= 0:
                skipping = False
    if file_changed:
        open(p, "w", newline="\n").writelines(out)
    sz = os.path.getsize(p)
    if sz > 3_000_000:
        huge.append((fn, sz))

print(f"Done in {time.time()-t0:.2f}s: kept={kept}, removed_dups={removed}, huge_files={huge}")
