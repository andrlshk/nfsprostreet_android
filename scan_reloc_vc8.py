#!/usr/bin/env python3
"""Scan the 3 plaintext relocated VC8 code islands inside nfs.exe's SecuROM sections."""
import capstone
import json
import pefile
import struct

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
pe = pefile.PE(EXE_PATH, fast_load=True)
ib = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def u32(va):
    return struct.unpack_from("<I", img, va - ib)[0]


# 1. Search image for direct pointer to 0x01a19c10
pat = struct.pack("<I", 0x01A19C10)
hits = []
i = 0
while True:
    i = img.find(pat, i)
    if i == -1:
        break
    hits.append(hex(ib + i))
    i += 1
print(f"Direct pointer refs to 0x01A19C10: {hits}")

# 2. Check the exact boundaries of the 0x019f..0x01a2 relocated region
# Look for contiguous code using push -1; push 0x0088..96xxxx AND push <next>; jmp <.text|dia>
TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

# Check 0x019f0000..0x01a35c20 start/end
def is_vc8_prolog(b):
    return (
        b[:2] == b"\x6a\xff"
        or b[:3] == b"\x55\x8b\xec"
        or b[:2] in (b"\x83\xec", b"\x81\xec", b"\x8b\x44", b"\x8b\x54", b"\x8b\x41", b"\x8b\x51", b"\x8b\xf1", b"\x8b\xd9", b"\x33\xc0", b"\x32\xc0", b"\x8b\x0d", b"\x8b\x15", b"\x8b\x01", b"\x0f\xb6", b"\x0f\xbf")
        or b[0] in (0x51, 0x53, 0x55, 0x56, 0x57, 0xA1, 0xB8, 0xB9, 0xBA, 0xD9)
    )


prologs_9f = []
for va in range(0x019F0000, 0x01A35C20, 0x10):
    b = img[va - ib : va - ib + 16]
    if is_vc8_prolog(b):
        prologs_9f.append(va)
print(f"16B-aligned VC8-like starts in 0x019F0000..0x01A35C20: {len(prologs_9f)}")
if prologs_9f:
    print(f"  first={prologs_9f[0]:#010x} last={prologs_9f[-1]:#010x}")

# Check distribution per 64KB inside 0x019F0000..0x01A35C20
for p in range(0x019F0000, 0x01A40000, 0x10000):
    c = sum(1 for x in prologs_9f if p <= x < p + 0x10000)
    print(f"  {p:#010x}: {c}")

# 3. Check 0x1000-aligned pages in 0x01bc..0x01c6 and 0x01dc..0x01e7
pages = []
for lo, hi in ((0x01BC0000, 0x01C60000), (0x01DC0000, 0x01E70000)):
    for va in range(lo, hi, 0x1000):
        b = img[va - ib : va - ib + 8]
        if b[:4] not in (b"\x00\x00\x00\x00", b"\xcc\xcc\xcc\xcc"):
            pages.append(va)
print(f"0x1000-aligned code pages in 0x01BC..C6 & 0x01DC..E7: {len(pages)}")

# 4. Also check `push <next>; push <tgt>; ret` and `push <next>; jmp <tgt>` in all 3 islands
obf_jmp = []
obf_ret = []
for lo, hi in ((0x019F0000, 0x01A35C20), (0x01BC0000, 0x01C60000), (0x01DC0000, 0x01E70000)):
    for va in range(lo, hi - 12):
        b = img[va - ib : va - ib + 12]
        if b[0] == 0x68 and b[5] == 0xE9:
            ret = struct.unpack_from("<I", b, 1)[0]
            tgt = (va + 10 + struct.unpack_from("<i", b, 6)[0]) & 0xFFFFFFFF
            if va + 10 <= ret < va + 0x20 and (TEXT_LO <= tgt < TEXT_HI or DIA_LO <= tgt < DIA_HI):
                obf_jmp.append((va, ret, tgt))
        elif b[0] == 0x68 and b[5] == 0x68 and b[10] == 0xC3:
            ret = struct.unpack_from("<I", b, 1)[0]
            tgt = struct.unpack_from("<I", b, 6)[0]
            if va + 11 <= ret < va + 0x20 and (TEXT_LO <= tgt < TEXT_HI or DIA_LO <= tgt < DIA_HI):
                obf_ret.append((va, ret, tgt))
print(f"push<ret>; jmp<tgt>: {len(obf_jmp)}, push<ret>; push<tgt>; ret: {len(obf_ret)}")

# 5. Check direct `0x019F..0x01A35C20` real function boundaries by checking SEH + `push <ret>` + `jmp <0x004xxxxx>`
# Note: in `NFSProStreet_online`, `0x019F32D8..0x01A1XXXX` has plain VC8 functions separated by junk.
# Wait: inspect 0x01A19C7C..0x01A19C90 and 0x01A19C00..0x01A19C10 and 0x01A19950..0x01A19A00!
for va in (0x019F0000, 0x019F32D8, 0x01A19C78, 0x01A1FFF0):
    print(f"bytes @ {va:#010x}:", img[va - ib : va - ib + 24].hex())
