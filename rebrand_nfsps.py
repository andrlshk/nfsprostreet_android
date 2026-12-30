#!/usr/bin/env python3
"""Rebrand android_cpp cleanly from NFSMW/Most Wanted to NFSPS/ProStreet."""
import os

CPP_DIR = r"C:\Project\nfsps-android\android_cpp"
REPLACEMENTS = [
    ("Java_com_nfsmw_androidevolved_", "Java_com_nfsps_android_"),
    ("com.nfsmw.androidevolved", "com.nfsps.android"),
    ("nfsmw-android", "nfsps-android"),
    ("C:/nfsmw/", "C:/nfsps/"),
    ("C:\\\\nfsmw\\\\", "C:\\\\nfsps\\\\"),
    ("/sdcard/nfsmw", "/sdcard/nfsps"),
    ('"/nfsmw"', '"/nfsps"'),
    ("d3dx9_26.dll", "d3dx9_34.dll"),
    ("speed.exe", "nfs.exe"),
    ("Speed.exe", "nfs.exe"),
    ('"NFSMW"', '"NFSPS"'),
    ("NFSMW driver probe", "NFSPS driver probe"),
    ("NFSMW", "NFSPS"),
    ("nfsmw", "nfsps"),
]

changed = 0
for fn in sorted(os.listdir(CPP_DIR)):
    if not fn.endswith((".cpp", ".h", ".inc")):
        continue
    path = os.path.join(CPP_DIR, fn)
    orig = open(path, "r", encoding="utf-8", errors="replace").read()
    cur = orig
    for a, b in REPLACEMENTS:
        cur = cur.replace(a, b)
    if cur != orig:
        open(path, "w", encoding="utf-8", newline="\n").write(cur)
        changed += 1
        print(f"  rebranded {fn}")
print(f"Total files rebranded: {changed}")
