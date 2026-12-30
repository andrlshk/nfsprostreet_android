import sys
import struct
from collections import deque, Counter
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_IMM, CS_OP_MEM
from capstone.x86 import X86_INS_CALL, X86_INS_JMP, X86_INS_RET, X86_INS_RETF, X86_INS_INT3, X86_INS_UD2, X86_INS_HLT

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"

pe = pefile.PE(EXE_PATH, fast_load=False)
ib = pe.OPTIONAL_HEADER.ImageBase
ep = ib + pe.OPTIONAL_HEADER.AddressOfEntryPoint
print(f"ImageBase={ib:#010x} EP={ep:#010x} SizeOfImage={pe.OPTIONAL_HEADER.SizeOfImage:#x}")

secs = []
for s in pe.sections:
    name = s.Name.split(b"\x00", 1)[0].decode("latin1", "replace")
    va = ib + s.VirtualAddress
    vsz = max(s.Misc_VirtualSize, s.SizeOfRawData)
    secs.append((name, va, va + vsz, s.Characteristics, s.get_data()))
    print(f"  SEC {name:8s} VA={va:#010x}..{va+vsz:#010x} raw={s.SizeOfRawData:#010x} chars={s.Characteristics:#010x}")

def sec_of(va):
    for name, start, end, chars, data in secs:
        if start <= va < end:
            return name
    return None

def read_mem(va, n):
    for name, start, end, chars, data in secs:
        if start <= va < start + len(data):
            off = va - start
            return data[off:off+n]
    return b""

# Check TLS callbacks
tls_cbs = []
if hasattr(pe, "DIRECTORY_ENTRY_TLS"):
    cb_va = pe.DIRECTORY_ENTRY_TLS.struct.AddressOfCallBacks
    print(f"TLS AddressOfCallBacks={cb_va:#010x}")
    if cb_va:
        for i in range(16):
            raw = read_mem(cb_va + i*4, 4)
            if len(raw) < 4:
                break
            fn = struct.unpack("<I", raw)[0]
            if fn == 0:
                break
            tls_cbs.append(fn)
            print(f"  TLS callback[{i}] = {fn:#010x} ({sec_of(fn)})")

# Check Exports
exports = []
if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
    for exp in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        va = ib + exp.address
        exports.append(va)
        print(f"Export: {exp.name} -> {va:#010x} ({sec_of(va)})")

# Check Imports map (IAT VA -> "dll!func")
iat_map = {}
if hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        dll = entry.dll.decode("latin1", "replace")
        for imp in entry.imports:
            fn = imp.name.decode("latin1", "replace") if imp.name else f"ord#{imp.ordinal}"
            iat_map[imp.address] = f"{dll}!{fn}"
print(f"IAT entries mapped: {len(iat_map)}")

# Recursive descent from EP + TLS + Exports (stop following inside non-.text after logging boundary hits)
md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = True

def is_cond_jmp(ins):
    return ins.mnemonic.startswith("j") and ins.mnemonic != "jmp"

def is_uncond_term(ins):
    return ins.id in (X86_INS_RET, X86_INS_RETF, X86_INS_INT3, X86_INS_UD2, X86_INS_HLT)

text_start, text_end = secs[0][1], secs[0][2]
# Also collect .rdata/.data pointers into .text and ars as secondary code seeds
seeds = set([ep] + tls_cbs + exports)
print(f"Primary seeds: {sorted(hex(x) for x in seeds)}")

# Fast scan: collect aligned 4-byte pointers in .rdata pointing to .text prologue-ish bytes (e.g. vtables)
rdata_sec = [s for s in secs if s[0] == ".rdata"][0]
vtable_seeds = set()
rraw = rdata_sec[4]
for off in range(0, len(rraw) - 4, 4):
    val = struct.unpack_from("<I", rraw, off)[0]
    if text_start <= val < text_end:
        vtable_seeds.add(val)
print(f"Candidate .rdata->.text ptrs: {len(vtable_seeds)}")

def trace_cfg(seed_list, follow_secs, max_blocks=250000):
    visited = set()
    q = deque(seed_list)
    sec_hits = Counter()
    ext_edges = {}  # (src_sec, dst_sec) -> list of (src, mnem, dst)
    iat_calls = Counter()
    ind_jumps = 0
    ind_calls = 0
    bad_decode = 0
    blocks = 0

    while q and blocks < max_blocks:
        addr = q.popleft()
        if addr in visited:
            continue
        s_name = sec_of(addr)
        if s_name not in follow_secs:
            continue
        visited.add(addr)
        blocks += 1
        sec_hits[s_name] += 1

        code = read_mem(addr, 128)
        if not code:
            continue
        pos = addr
        idx = 0
        while idx < len(code):
            chunk = code[idx:idx+16]
            insns = list(md.disasm(chunk, pos, count=1))
            if not insns:
                bad_decode += 1
                break
            ins = insns[0]
            if ins.address != addr and ins.address in visited:
                break
            idx += ins.size
            pos += ins.size

            if ins.id == X86_INS_CALL:
                op0 = ins.operands[0]
                if op0.type == CS_OP_IMM:
                    tgt = op0.imm & 0xffffffff
                    ts = sec_of(tgt)
                    if ts != s_name:
                        ext_edges.setdefault((s_name, ts or "OUT"), []).append((ins.address, ins.mnemonic, tgt))
                    if ts in follow_secs and tgt not in visited:
                        q.append(tgt)
                elif op0.type == CS_OP_MEM and op0.mem.base == 0 and op0.mem.index == 0:
                    disp = op0.mem.disp & 0xffffffff
                    if disp in iat_map:
                        iat_calls[iat_map[disp]] += 1
                    else:
                        ind_calls += 1
                else:
                    ind_calls += 1
            elif ins.id == X86_INS_JMP:
                op0 = ins.operands[0]
                if op0.type == CS_OP_IMM:
                    tgt = op0.imm & 0xffffffff
                    ts = sec_of(tgt)
                    if ts != s_name:
                        ext_edges.setdefault((s_name, ts or "OUT"), []).append((ins.address, ins.mnemonic, tgt))
                    if ts in follow_secs and tgt not in visited:
                        q.append(tgt)
                elif op0.type == CS_OP_MEM and op0.mem.base == 0 and op0.mem.index == 0:
                    disp = op0.mem.disp & 0xffffffff
                    if disp in iat_map:
                        iat_calls[iat_map[disp]] += 1
                    else:
                        ind_jumps += 1
                else:
                    ind_jumps += 1
                break
            elif is_cond_jmp(ins):
                op0 = ins.operands[0]
                if op0.type == CS_OP_IMM:
                    tgt = op0.imm & 0xffffffff
                    ts = sec_of(tgt)
                    if ts != s_name:
                        ext_edges.setdefault((s_name, ts or "OUT"), []).append((ins.address, ins.mnemonic, tgt))
                    if ts in follow_secs and tgt not in visited:
                        q.append(tgt)
                if pos not in visited:
                    q.append(pos)
                break
            elif is_uncond_term(ins):
                break
            if idx >= len(code) - 16:
                code = read_mem(pos, 128)
                idx = 0
                if not code:
                    break

    return blocks, sec_hits, ext_edges, iat_calls, ind_calls, ind_jumps, bad_decode

print("\n=== PASS 1: Reachable from EP+TLS+Exports (.text only) ===")
b, sh, ee, ic, indc, indj, bad = trace_cfg(seeds, {".text"})
print(f"Blocks={b}, sec_hits={dict(sh)}, ind_calls={indc}, ind_jumps={indj}, bad_decode={bad}")
for k, v in sorted(ee.items(), key=lambda x: str(x[0])):
    uniq = sorted(set(t for _, _, t in v))
    print(f"  Edge {k}: {len(v)} refs, {len(uniq)} unique targets -> {[hex(x) for x in uniq[:10]]}")

# Also seed with .rdata pointers that start with common MSVC prologues
good_vtable = []
for ptr in sorted(vtable_seeds):
    b0 = read_mem(ptr, 4)
    if b0[:3] == b"\x55\x8b\xec" or b0[:2] in (b"\x83\xec", b"\x81\xec", b"\x6a\xff", b"\x8b\xff") or b0[:1] in (b"\x53", b"\x56", b"\x57", b"\x51", b"\xb8", b"\xa1", b"\x8b", b"\x33", b"\xc3"):
        good_vtable.append(ptr)

print(f"\n=== PASS 2: Seeded with EP+TLS+Exports+{len(good_vtable)} .rdata prologue ptrs (.text only) ===")
b, sh, ee, ic, indc, indj, bad = trace_cfg(list(seeds) + good_vtable, {".text"}, max_blocks=400000)
print(f"Blocks={b}, sec_hits={dict(sh)}, ind_calls={indc}, ind_jumps={indj}, bad_decode={bad}")
for k, v in sorted(ee.items(), key=lambda x: str(x[0])):
    uniq = sorted(set(t for _, _, t in v))
    print(f"  Edge {k}: {len(v)} refs, {len(uniq)} unique targets -> {[hex(x) for x in uniq[:12]]}")
print(f"Unique IAT imports directly referenced in Pass 2: {len(ic)}")

# Inspect first 8 unique targets into `ars` from Pass 2
ars_edges = ee.get((".text", "ars"), [])
ars_targets = sorted(set(t for _, _, t in ars_edges))
print(f"\n=== INSPECTING `ars` TARGETS ({len(ars_targets)} unique from .text) ===")
for tgt in ars_targets[:6]:
    print(f"--- ars target {tgt:#010x} ---")
    code = read_mem(tgt, 64)
    for ins in list(md.disasm(code, tgt))[:12]:
        print(f"  {ins.address:#010x}: {ins.mnemonic:8s} {ins.op_str}")

sec_edges = ee.get((".text", ".securom"), [])
sec_targets = sorted(set(t for _, _, t in sec_edges))
print(f"\n=== INSPECTING `.securom` TARGETS ({len(sec_targets)} unique from .text) ===")
for tgt in sec_targets[:6]:
    print(f"--- .securom target {tgt:#010x} ---")
    code = read_mem(tgt, 48)
    for ins in list(md.disasm(code, tgt))[:8]:
        print(f"  {ins.address:#010x}: {ins.mnemonic:8s} {ins.op_str}")

# Check PASS 3: Follow into `ars` too from those ars_targets!
if ars_targets:
    print(f"\n=== PASS 3: Tracing inside `ars` from {len(ars_targets)} entry targets ===")
    b3, sh3, ee3, ic3, indc3, indj3, bad3 = trace_cfg(ars_targets, {"ars"}, max_blocks=50000)
    print(f"ars Blocks={b3}, ind_calls={indc3}, ind_jumps={indj3}, bad_decode={bad3}")
    for k, v in sorted(ee3.items(), key=lambda x: str(x[0])):
        uniq = sorted(set(t for _, _, t in v))
        print(f"  Edge {k}: {len(v)} refs, {len(uniq)} unique targets -> {[hex(x) for x in uniq[:10]]}")
    print(f"Unique IAT calls from ars: {len(ic3)} -> {ic3.most_common(10)}")
