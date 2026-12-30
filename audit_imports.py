#!/usr/bin/env python3
"""Exact import gap audit across nfs.exe, d3dx9_34.dll, and server.dll against android_cpp maps."""
import os
import re
import pefile

cpp_dir = r"C:\Project\nfsps-android\android_cpp"
maps = {}
for fn in sorted(os.listdir(cpp_dir)):
    if not fn.endswith((".cpp", ".inc")):
        continue
    txt = open(os.path.join(cpp_dir, fn), "r", errors="replace").read()
    for m in re.finditer(
        r"(?:const\s+)?std::map<std::string\s*,\s*recomp_func_t>\s+(\w+)\s*(?:=|)\s*\{([^;]+)\};",
        txt,
        re.S,
    ):
        mname = m.group(1)
        keys = set(re.findall(r'"([^"]+)"', m.group(2)))
        maps.setdefault(mname, set()).update(keys)
    # Also handle unordered_map or vector/initializer entries with {"name", fn}
    for m in re.finditer(r'name\s*==\s*"([^"]+)"', txt):
        maps.setdefault("_direct", set()).add(m.group(1))
    # Also grab networkFunctions/windowFunctions/fileFunctions assignments like map["foo"]=...
    for m in re.finditer(r'(\w+)\["([^"]+)"\]\s*=', txt):
        maps.setdefault(m.group(1), set()).add(m.group(2))

for k, v in sorted(maps.items()):
    print(f"Map {k:24s}: {len(v):3d} entries")

def avail(dll, sym):
    if dll in ("msvcrt.dll", "msvcr80.dll"):
        return sym in maps.get("msvcrtFunctions", set()) or sym in maps.get("msvcr80Extra", set()) or sym in ("_adjust_fdiv", "__initenv")
    if dll == "msvcp80.dll":
        return sym in maps.get("msvcp80Functions", set())
    if dll in ("ws2_32.dll", "wsock32.dll"):
        return sym in maps.get("networkFunctions", set()) or sym in maps.get("ws2Extra", set())
    if dll == "user32.dll":
        return any(sym in maps.get(k, set()) for k in ("windowFunctions", "windowModuleFunctions", "user32Extra"))
    if dll == "advapi32.dll":
        return sym in maps.get("_direct", set()) or sym in maps.get("advapi32Extra", set())
    if dll == "gdi32.dll":
        return sym in maps.get("_direct", set()) or sym in maps.get("gdi32Extra", set())
    if dll == "winmm.dll":
        return sym in maps.get("timerFunctions", set())
    if dll == "kernel32.dll":
        return any(
            sym in maps.get(k, set())
            for k in ("resourceFunctions", "fileFunctions", "kernelFunctions", "kernelModuleFunctions", "kernel32Extra", "_direct")
        )
    if dll == "d3dx9_34.dll":
        return True  # lifted module
    return sym in maps.get("_direct", set())

MODULES = [
    ("nfs.exe", r"C:\Games\NFS ProStreet\nfs.exe"),
    ("d3dx9_34.dll", r"C:\Windows\SysWOW64\d3dx9_34.dll"),
    ("server.dll", r"C:\Games\NFS ProStreet\server.dll"),
]

lines = []
for mname, path in MODULES:
    pe = pefile.PE(path, fast_load=False)
    lines.append(f"\n=== REAL GAP: {mname} ===")
    for e in pe.DIRECTORY_ENTRY_IMPORT:
        dll = e.dll.decode("latin1").lower()
        miss = []
        tot = 0
        for imp in e.imports:
            tot += 1
            sym = imp.name.decode("latin1") if imp.name else f"#{imp.ordinal}"
            if not avail(dll, sym):
                miss.append(sym)
        if miss:
            lines.append(f"  {dll:14s}: {tot-len(miss):3d}/{tot:3d} OK, {len(miss):3d} MISSING")
            for s in miss:
                lines.append(f"      - {s}")
        else:
            lines.append(f"  {dll:14s}: {tot:3d}/{tot:3d} OK")

out = r"C:\Project\nfsps-android\work\real_missing_imports.txt"
open(out, "w", encoding="utf-8").write("\n".join(lines) + "\n")
for ln in lines:
    if not ln.startswith("      -"):
        print(ln)
print(f"\nFull list saved to {out}")
