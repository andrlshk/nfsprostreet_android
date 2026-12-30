#!/usr/bin/env python3
"""Generate ps_online/android/securom_parity.c overriding all SecuROM VM-entry stubs.

Classes covered (single pass, zero shard rebuilds needed):
  1. push <va+10>; call 0x01166690 (934 stubs in fntab):
     Lifted shards fall straight through CALLCHK into raw VM bytecode bytes.
     Override calls vm_enter1(c, va+10) and returns cleanly.
  2. push <va+26>; push <fake_ret>; push <enc>; pushfd; sub/add [esp+4], K; popfd; ret
     (915 stubs in fntab, all targeting 0x01166690):
     Lifted shards return c->eip = 0x01166690 and bounce through callchk_slow.
     Override calls vm_enter2(c, va+26, fake_ret) directly with EFLAGS intact.
  3. push <a1>; push <a2>; push 0x01166690; ret (any in image, e.g. 0x01df5000).
"""
import glob
import os
import re
import struct
import pefile

ROOT = r"C:\Project\nfsps-android"
EXE = r"C:\Games\NFS ProStreet\nfs.exe"
LIFT = os.path.join(ROOT, "out_ps_online", "lift")
OUT_C = os.path.join(ROOT, "ps_online", "android", "securom_parity.c")

VM_TRAMP = 0x01166690
VM_SLOT = 0x017C21F4
DIAB_LO = 0x010EA000
DIAB_HI = 0x01F68850


def main():
    pe = pefile.PE(EXE, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    img = bytearray(pe.OPTIONAL_HEADER.SizeOfImage)
    for s in pe.sections:
        raw = s.get_data()
        n = min(len(raw), len(img) - s.VirtualAddress)
        if n > 0:
            img[s.VirtualAddress:s.VirtualAddress + n] = raw[:n]
    b = bytes(img)

    fntab_txt = open(os.path.join(LIFT, "fntab.c"), errors="replace").read()
    disp = set(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]+)u", fntab_txt))

    # Class 1: push imm32; call 0x01166690
    cls1 = {}
    for m in re.finditer(rb"\x68(....)\xe8(....)", b, re.S):
        va = ib + m.start()
        rel = struct.unpack_from("<i", m.group(2))[0]
        if ((va + 10 + rel) & 0xFFFFFFFF) != VM_TRAMP:
            continue
        imm = struct.unpack_from("<I", m.group(1))[0]
        if va in disp and DIAB_LO <= va < DIAB_HI:
            assert imm == va + 10, f"Unexpected imm {imm:#x} at {va:#x}"
            cls1[va] = imm

    # Class 2: push a1; push a2; push enc; pushfd; sub/add [esp+4], K; popfd; ret -> 0x01166690
    cls2 = {}
    pat2 = re.compile(rb"\x68(....)\x68(....)\x68(....)\x9c\x81([\x6c\x44])\x24\x04(....)\x9d\xc3", re.S)
    for m in pat2.finditer(b):
        va = ib + m.start()
        a1, a2, enc = struct.unpack_from("<III", m.group(1) + m.group(2) + m.group(3))
        op = m.group(4)
        k = struct.unpack_from("<I", m.group(5))[0]
        tgt = ((enc - k) if op == b"\x6c" else (enc + k)) & 0xFFFFFFFF
        if tgt == VM_TRAMP and va in disp and DIAB_LO <= va < DIAB_HI:
            assert a1 == va + 26, f"Unexpected a1 {a1:#x} at {va:#x}"
            cls2[va] = (a1, a2)

    # Class 2b: push a1; push a2; push enc; pushfd; sub/add [esp+4], imm8; popfd; ret -> 0x01166690
    pat2b = re.compile(rb"\x68(....)\x68(....)\x68(....)\x9c\x83([\x6c\x44])\x24\x04(.)\x9d\xc3", re.S)
    for m in pat2b.finditer(b):
        va = ib + m.start()
        a1, a2, enc = struct.unpack_from("<III", m.group(1) + m.group(2) + m.group(3))
        op = m.group(4)
        k = struct.unpack_from("<b", m.group(5))[0]
        tgt = ((enc - k) if op == b"\x6c" else (enc + k)) & 0xFFFFFFFF
        if tgt == VM_TRAMP and va in disp and DIAB_LO <= va < DIAB_HI:
            assert a1 == va + 23, f"Unexpected a1 {a1:#x} at {va:#x}"
            cls2[va] = (a1, a2)

    # Class 3: push a1; push a2; push 0x01166690; ret
    cls3 = {}
    pat3 = re.compile(rb"\x68(....)\x68(....)\x68\x90\x66\x16\x01\xc3", re.S)
    for m in pat3.finditer(b):
        va = ib + m.start()
        a1, a2 = struct.unpack_from("<II", m.group(1) + m.group(2))
        if DIAB_LO <= va < DIAB_HI:
            cls3[va] = (a1, a2)

    all_vas = set(cls1) | set(cls2) | set(cls3)
    # Verify overlap == 0
    assert not (set(cls1) & set(cls2)), "cls1/cls2 overlap!"
    assert not (set(cls1) & set(cls3)), "cls1/cls3 overlap!"
    assert not (set(cls2) & set(cls3)), "cls2/cls3 overlap!"

    # Verify zero direct C calls in shard_*.c to any overridden stub
    pat_call = re.compile(r"\bsub_([0-9a-f]{8})\(c\);")
    direct_hits = {}
    for p in sorted(glob.glob(os.path.join(LIFT, "shard_*.c"))):
        txt = open(p, errors="replace").read()
        for m in pat_call.finditer(txt):
            va = int(m.group(1), 16)
            if va in all_vas:
                direct_hits[va] = direct_hits.get(va, 0) + 1
    assert not direct_hits, f"Direct calls found to overridden stubs: {direct_hits}"

    print(f"Class 1 (push; call 0x01166690): {len(cls1)}")
    print(f"Class 2 (push3+pushfd+adj4+popfd+ret -> 0x01166690): {len(cls2)}")
    print(f"Class 3 (push; push; push 0x01166690; ret): {len(cls3)} {[hex(x) for x in sorted(cls3)]} (in_disp={[v in disp for v in sorted(cls3)]})")
    print(f"Total unique parity overrides: {len(all_vas)}, direct C callers: {len(direct_hits)}")

    entries = []
    os.makedirs(os.path.dirname(OUT_C), exist_ok=True)
    with open(OUT_C, "w", newline="\n") as f:
        f.write("/* Auto-generated by ps_online/scripts/gen_securom_parity.py — DO NOT EDIT */\n")
        f.write(f"/* {len(cls1)} push;call + {len(cls2)} push3+popfd + {len(cls3)} push2+push+ret = {len(all_vas)} VM-entry stubs */\n")
        f.write('#include "rt.h"\n\n')
        f.write("static inline void vm_enter_pair(CPU *restrict c, uint32_t a1, uint32_t a2) {\n")
        f.write("    PUSH32(a1);\n")
        f.write("    PUSH32(a2);\n")
        f.write(f"    dispatch_indirect(c, MR32(0x{VM_SLOT:08x}u));\n")
        f.write("}\n\n")

        for va in sorted(cls1):
            a = cls1[va]
            f.write(f"static void vm_stub_{va:08x}(CPU *restrict c) {{ vm_enter_pair(c, 0x{a:08x}u, 0x{a:08x}u); }}\n")
            entries.append((va, f"vm_stub_{va:08x}"))
        for va in sorted(cls2):
            a1, a2 = cls2[va]
            f.write(f"static void vm_stub_{va:08x}(CPU *restrict c) {{ vm_enter_pair(c, 0x{a1:08x}u, 0x{a2:08x}u); }}\n")
            entries.append((va, f"vm_stub_{va:08x}"))
        for va in sorted(cls3):
            a1, a2 = cls3[va]
            f.write(f"static void vm_stub_{va:08x}(CPU *restrict c) {{ vm_enter_pair(c, 0x{a1:08x}u, 0x{a2:08x}u); }}\n")
            entries.append((va, f"vm_stub_{va:08x}"))

        entries.sort()
        f.write(f"\nconst uint32_t g_parity_fn_count = {len(entries)}u;\n")
        f.write("const uint32_t g_parity_fn_addr[] = {\n")
        for i in range(0, len(entries), 6):
            chunk = ", ".join(f"0x{va:08x}u" for va, _ in entries[i:i + 6])
            f.write(f"    {chunk},\n")
        f.write("};\n")
        f.write("const guest_fn_t g_parity_fn_ptr[] = {\n")
        for i in range(0, len(entries), 4):
            chunk = ", ".join(fn for _, fn in entries[i:i + 4])
            f.write(f"    {chunk},\n")
        f.write("};\n")

    print(f"Wrote {OUT_C} ({os.path.getsize(OUT_C)} bytes)")


if __name__ == "__main__":
    main()
