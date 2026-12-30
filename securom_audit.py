import capstone
import json
import os
import pefile
import re
import struct
import time
from collections import Counter

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
pe = pefile.PE(EXE_PATH, fast_load=True)
ib = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
img_end = ib + len(img)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def u32(va):
    return struct.unpack_from("<I", img, va - ib)[0]


def ror32(x, n):
    n &= 31
    return ((x >> n) | (x << (32 - n))) & 0xFFFFFFFF


TEXT_LO, TEXT_HI = 0x00401000, 0x00967000
DIA_LO, DIA_HI = 0x010EA000, 0x01F687E2

# 1. Existing gen dispatch
txt = open(r"C:\Project\nfsps-android\gen\recomp_dispatch.c").read()
existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", txt)}

# 2. All indirect slots from .text -> dia
slots = set()
for va in range(TEXT_LO, TEXT_HI - 6):
    if img[va - ib] == 0xFF and img[va - ib + 1] in (0x15, 0x25):
        s = u32(va + 2)
        if DIA_LO <= s < DIA_HI:
            slots.add(s)

slot_targets = sorted({u32(s) for s in slots if ib <= u32(s) < img_end})
print(f"slots={len(slots)} unique_targets={len(slot_targets)}")

# 3. VM handlers from 0x01ab0000 and 0x01ab1000
vm_handlers = set()
for tbl in (0x01AB0000, 0x01AB1000):
    for i in range(256):
        va = (ror32(u32(tbl + i * 4), 0xD8) + 0x01BA1000) & 0xFFFFFFFF
        if ib <= va < img_end:
            vm_handlers.add(va)
print(f"vm_handlers={len(vm_handlers)}")

# 4. push3 continuations + push2_ret continuations + weird push3 check
text_cont = set()
dia_cont = set()
weird_push3 = []
for t in slot_targets:
    b = img[t - ib : t - ib + 32]
    if b[0] == 0x68 and b[5] == 0x68 and b[10] == 0x68:
        ret_va = struct.unpack_from("<I", b, 6)[0]
        if TEXT_LO <= ret_va < TEXT_HI:
            text_cont.add(ret_va)
        elif DIA_LO <= ret_va < DIA_HI:
            dia_cont.add(ret_va)
        else:
            weird_push3.append((hex(t), hex(ret_va)))
        if b[15] != 0x9C:
            insns = list(md.disasm(b[:28], t))
            if len(weird_push3) < 10:
                weird_push3.append((hex(t), "non9c: " + " | ".join(f"{x.mnemonic} {x.op_str}" for x in insns[:8])))
    elif b[0] == 0x68 and b[5] == 0x68 and b[10] == 0xC3:
        r1 = struct.unpack_from("<I", b, 1)[0]
        r2 = struct.unpack_from("<I", b, 6)[0]
        for r in (r1, r2):
            if TEXT_LO <= r < TEXT_HI:
                text_cont.add(r)
            elif DIA_LO <= r < DIA_HI:
                dia_cont.add(r)

print(f"text_cont={len(text_cont)} (missing={len(text_cont - existing)}), dia_cont={len(dia_cont)}")
print(f"weird_push3 ({len(weird_push3)}):", weird_push3[:10])

# 5. Also check push ret; push target; ret and push ret; jmp target inside dia targets?
# Check 'other' 296 targets: are they plain x86, and do any jump/call into missing .text addresses?
missing_text_from_dia = set()
others = [t for t in slot_targets if not (img[t - ib] == 0x68 and img[t - ib + 5] in (0xE8, 0x68))]
dia_code_roots = set(slot_targets) | vm_handlers | dia_cont | {0x01BA1000, 0x01166690, 0x01166696, 0x01F68603, 0x016BA000}
seen_dia = set()
queue = list(dia_code_roots)
total_blocks = 0
weird_mn = Counter()
# Simple fast trace capped at 50k blocks to gauge size
while queue and total_blocks < 50000:
    va = queue.pop()
    if va in seen_dia or not (DIA_LO <= va < DIA_HI):
        continue
    seen_dia.add(va)
    total_blocks += 1
    for ins in md.disasm(img[va - ib : va - ib + 0x200], va):
        mn = ins.mnemonic
        op = ins.op_str
        if mn in ("int3", "int", "int1", "ud2", "hlt", "cli", "sti", "in", "out", "rdtsc", "cpuid", "sysenter"):
            weird_mn[mn] += 1
        if mn == "call" and op.startswith("0x"):
            t = int(op, 16)
            if TEXT_LO <= t < TEXT_HI and t not in existing:
                missing_text_from_dia.add(t)
            elif DIA_LO <= t < DIA_HI and t not in seen_dia:
                queue.append(t)
        elif mn == "jmp":
            if op.startswith("0x"):
                t = int(op, 16)
                if TEXT_LO <= t < TEXT_HI and t not in existing:
                    missing_text_from_dia.add(t)
                elif DIA_LO <= t < DIA_HI and t not in seen_dia:
                    queue.append(t)
            break
        elif mn.startswith("j") and op.startswith("0x"):
            t = int(op, 16)
            if TEXT_LO <= t < TEXT_HI and t not in existing:
                missing_text_from_dia.add(t)
            elif DIA_LO <= t < DIA_HI and t not in seen_dia:
                queue.append(t)
        elif mn in ("ret", "retn", "iretd"):
            break

print(f"dia trace: blocks={total_blocks}, remaining_q={len(queue)}")
print(f"missing .text targets from dia: {len(missing_text_from_dia)} (sample: {[hex(x) for x in sorted(missing_text_from_dia)[:10]]})")
print(f"weird mnemonics in dia trace: {weird_mn.most_common(15)}")

# Check push3/push_call descriptors count & 0x01166690 vs 0x01166696
pcalls = [t for t in slot_targets if img[t - ib] == 0x68 and img[t - ib + 5] == 0xE8]
pcall_callees = Counter((t + 10 + struct.unpack_from("<i", img, t - ib + 6)[0]) & 0xFFFFFFFF for t in pcalls)
print(f"push_call callees: {[(hex(k), v) for k, v in pcall_callees.most_common()]}")

out = {
    "slot_targets": sorted(slot_targets),
    "vm_handlers": sorted(vm_handlers),
    "dia_cont": sorted(dia_cont),
    "text_cont_missing": sorted((text_cont | missing_text_from_dia) - existing),
    "extra_dia": [0x01BA1000, 0x01166690, 0x01166696, 0x01F68603, 0x016BA000],
}
with open(r"C:\Project\nfsps-android\work\securom_seeds.json", "w") as f:
    json.dump(out, f)
print("Saved work/securom_seeds.json")
