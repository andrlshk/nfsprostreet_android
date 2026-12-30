#!/usr/bin/env python3
"""Merge dispatch tables from all 4 lifted guest modules into one sorted table."""
import os
import re

TABLES = [
    ("cont", r"C:\Project\nfsps-android\gen_cont\recomp_part.c"),
    ("game", r"C:\Project\nfsps-android\gen\recomp_dispatch.c"),
    ("server", r"C:\Project\nfsps-android\gen_server\recomp_part.c"),
    ("d3dx", r"C:\Project\nfsps-android\gen_d3dx\recomp_part.c"),
    ("abk", r"C:\Project\nfsps-android\gen_abk\recomp_part.c"),
    ("securom", r"C:\Project\nfsps-android\gen_securom\recomp_part.c"),
    ("dia2", r"C:\Project\nfsps-android\gen_dia2\recomp_part.c"),
    ("miss_t", r"C:\Project\nfsps-android\gen_miss_text\recomp_part.c"),
    ("miss_d", r"C:\Project\nfsps-android\gen_miss_dia\recomp_part.c"),
    ("boot_t", r"C:\Project\nfsps-android\gen_boot_text\recomp_part.c"),
    ("miss_d2", r"C:\Project\nfsps-android\gen_miss_dia2\recomp_part.c"),
    ("miss_d3", r"C:\Project\nfsps-android\gen_miss_dia3\recomp_part.c"),
    ("dia_rest", r"C:\Project\nfsps-android\gen_dia_rest\recomp_part.c"),
    ("txt_cls", r"C:\Project\nfsps-android\gen_text_closure\recomp_part.c"),
    ("dia_cls", r"C:\Project\nfsps-android\gen_dia_closure\recomp_part.c"),
    ("ast", r"C:\Project\nfsps-android\gen_ast\recomp_part.c"),
    ("d3dx_x", r"C:\Project\nfsps-android\gen_d3dx_extra\recomp_part.c"),
    ("srv_x", r"C:\Project\nfsps-android\gen_server_extra\recomp_part.c"),
]

all_entries = {}
dups = 0
for name, path in TABLES:
    txt = open(path, "r").read()
    found = re.findall(r"\{\s*0x([0-9A-Fa-f]{8})u,\s*(sub_[0-9A-F]{8})\s*\}", txt)
    print(f"  {name:8s}: {len(found):6d} entries")
    for hx, sym in found:
        va = int(hx, 16)
        if va in all_entries:
            dups += 1
        all_entries[va] = sym

print(f"TOTAL unique={len(all_entries)}, overlaps={dups}")
os.makedirs(r"C:\Project\nfsps-android\gen_merged", exist_ok=True)
out = r"C:\Project\nfsps-android\gen_merged\recomp_dispatch_all.c"
with open(out, "w", newline="\n") as f:
    f.write('#include "recomp_types.h"\n\n')
    for va in sorted(all_entries):
        f.write(f"extern void {all_entries[va]}(void);\n")
    f.write("\nconst recomp_dispatch_entry_t recomp_dispatch_table[] = {\n")
    for va in sorted(all_entries):
        f.write(f"    {{ 0x{va:08X}u, {all_entries[va]} }},\n")
    f.write("};\n\n")
    f.write(f"const uint32_t recomp_dispatch_count = {len(all_entries)};\n")
print(f"Wrote {out}")
