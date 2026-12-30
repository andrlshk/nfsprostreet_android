#!/usr/bin/env python3
"""Post-lift fixups for gen_securom/ so the SecuROM VM, handlers, push3, push_call, and push2_ret execute accurately."""
import json
import os
import pefile
import re
import struct

EXE_PATH = r"C:\Games\NFS ProStreet\nfs.exe"
GEN_DIR = r"C:\Project\nfsps-android\gen_securom"
SEEDS_JSON = r"C:\Project\nfsps-android\work\securom_seeds.json"


def replace_fn_body(src, name, new_code):
    m = re.search(rf"^void {name}\(void\)\s*\{{", src, re.M)
    if not m:
        return src, False
    depth = 0
    i = m.end() - 1
    n = len(src)
    while i < n:
        ch = src[i]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return src[: m.start()] + new_code.rstrip("\n") + src[i + 1 :], True
        i += 1
    return src, False


def main():
    pe = pefile.PE(EXE_PATH, fast_load=True)
    ib = pe.OPTIONAL_HEADER.ImageBase
    img = pe.get_memory_mapped_image()
    sdata = json.load(open(SEEDS_JSON))

    # Build exact replacements for all push_call, push3, and push2_ret stubs
    overrides = {}
    cnt = {"push_call": 0, "push3": 0, "push2_ret": 0, "special": 0}
    for t in sdata["slot_targets"]:
        b = img[t - ib : t - ib + 32]
        name = f"sub_{t:08X}"
        if b[0] == 0x68 and b[5] == 0xE8:
            callee = (t + 10 + struct.unpack_from("<i", b, 6)[0]) & 0xFFFFFFFF
            if callee == 0x01166690:
                desc = struct.unpack_from("<I", b, 1)[0]
                overrides[name] = (
                    f"void {name}(void) {{\n"
                    f"    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0, _cf = 0;\n"
                    f"    RECOMP_REGS_LOCALS\n"
                    f"    RECOMP_ENTER(0x{t:08X}u);\n"
                    f"    PUSH32(esp, 0x{desc:08X}u);\n"
                    f"    PUSH32(esp, RECOMP_RETADDR);\n"
                    f"    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT();\n"
                    f"    RECOMP_TAIL_CALL(sub_01166690);\n"
                    f"}}\n"
                )
                cnt["push_call"] += 1
        elif b[0] == 0x68 and b[5] == 0x68 and b[10] == 0x68:
            p1 = struct.unpack_from("<I", b, 1)[0]
            p2 = struct.unpack_from("<I", b, 6)[0]
            p3 = struct.unpack_from("<I", b, 11)[0]
            tgt = None
            if b[15] == 0x9C and b[16] == 0x81 and b[17] == 0x6C and b[18] == 0x24 and b[19] == 0x04:
                k = struct.unpack_from("<I", b, 20)[0]
                tgt = (p3 - k) & 0xFFFFFFFF
            elif b[15] == 0x9C and b[16] == 0x83 and b[17] == 0x6C and b[18] == 0x24 and b[19] == 0x04:
                k = b[20]
                tgt = (p3 - k) & 0xFFFFFFFF
            elif b[15] == 0xC3:
                tgt = p3
            if tgt == 0x01166690:
                overrides[name] = (
                    f"void {name}(void) {{\n"
                    f"    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0, _cf = 0;\n"
                    f"    RECOMP_REGS_LOCALS\n"
                    f"    RECOMP_ENTER(0x{t:08X}u);\n"
                    f"    PUSH32(esp, 0x{p1:08X}u);\n"
                    f"    PUSH32(esp, 0x{p2:08X}u);\n"
                    f"    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT();\n"
                    f"    RECOMP_TAIL_CALL(sub_01166690);\n"
                    f"}}\n"
                )
                cnt["push3"] += 1
        elif b[0] == 0x68 and b[5] == 0x68 and b[10] == 0xC3:
            p1 = struct.unpack_from("<I", b, 1)[0]
            p2 = struct.unpack_from("<I", b, 6)[0]
            overrides[name] = (
                f"void {name}(void) {{\n"
                f"    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0, _cf = 0;\n"
                f"    RECOMP_REGS_LOCALS\n"
                f"    RECOMP_ENTER(0x{t:08X}u);\n"
                f"    PUSH32(esp, 0x{p1:08X}u);\n"
                f"    RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT();\n"
                f"    RECOMP_ITAIL(0x{p2:08X}u);\n"
                f"}}\n"
            )
            cnt["push2_ret"] += 1

    # VM exit handlers: dispatch non-RECOMP_RETADDR returns via RECOMP_ITAIL
    overrides["sub_01AB234A"] = (
        "void sub_01AB234A(void) {\n"
        "    int _fpu_cmp = 0; uint32_t _cf = 0; int _df = 1;\n"
        "    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0;\n"
        "    RECOMP_REGS_LOCALS\n"
        "    RECOMP_ENTER(0x01AB234Au);\n"
        "    { uint32_t _fl = POP32_VAL(esp);\n"
        "      _flag_k = FK_EFLAGS; _flag_a = _fl; _flag_b = 0;\n"
        "      _cf = _fl & 1u; _df = (_fl & 0x400u) ? -1 : 1; }\n"
        "    MEM32(ebx + 0x24) = ebx;\n"
        "    POPAD();\n"
        "    { uint32_t _ra = MEM32(esp); esp += 8;\n"
        "      RECOMP_FLAGS_OUT();\n"
        "      if (_ra != RECOMP_RETADDR) { RECOMP_ITAIL(_ra); { RECOMP_REGS_OUT(); return; } }\n"
        "      RECOMP_REGS_OUT(); return; }\n"
        "}\n"
    )
    overrides["sub_01AB235A"] = (
        "void sub_01AB235A(void) {\n"
        "    int _fpu_cmp = 0; uint32_t _cf = 0; int _df = 1;\n"
        "    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0;\n"
        "    RECOMP_REGS_LOCALS\n"
        "    RECOMP_ENTER(0x01AB235Au);\n"
        "    { uint32_t _fl = POP32_VAL(esp);\n"
        "      _flag_k = FK_EFLAGS; _flag_a = _fl; _flag_b = 0;\n"
        "      _cf = _fl & 1u; _df = (_fl & 0x400u) ? -1 : 1; }\n"
        "    MEM32(ebx + 0x24) = ebx;\n"
        "    POPAD();\n"
        "    { uint32_t _ra = MEM32(esp); esp += 4;\n"
        "      RECOMP_FLAGS_OUT();\n"
        "      if (_ra != RECOMP_RETADDR) { RECOMP_ITAIL(_ra); { RECOMP_REGS_OUT(); return; } }\n"
        "      RECOMP_REGS_OUT(); return; }\n"
        "}\n"
    )
    # SecuROM 238-entry table dispatcher at 0x016BA000 (table at 0x016BA040)
    overrides["sub_016BA000"] = (
        "void sub_016BA000(void) {\n"
        "    int _fpu_cmp = 0; uint32_t _cf = 0; int _df = 1;\n"
        "    uint32_t _flag_k = FK_NONE, _flag_a = 0, _flag_b = 0;\n"
        "    RECOMP_REGS_LOCALS\n"
        "    RECOMP_ENTER(0x016BA000u);\n"
        "    uint32_t _key = MEM32(esp + 4u);\n"
        "    uint32_t _tgt = 0;\n"
        "    for (int _i = 0; _i < 238; _i++) {\n"
        "        if (MEM32(0x016BA040u + (uint32_t)_i * 8u) == _key) {\n"
        "            _tgt = MEM32(0x016BA040u + (uint32_t)_i * 8u + 4u);\n"
        "            break;\n"
        "        }\n"
        "    }\n"
        "    if (!_tgt) { fprintf(stderr, \"sub_016BA000: missing key 0x%08X\\n\", _key); RECOMP_REGS_OUT(); return; }\n"
        "    RECOMP_FLAGS_OUT(); RECOMP_ITAIL(_tgt); { RECOMP_REGS_OUT(); return; }\n"
        "}\n"
    )
    cnt["special"] = 3

    replaced = set()
    patched_inline = []
    for fn in sorted(os.listdir(GEN_DIR)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        path = os.path.join(GEN_DIR, fn)
        src = open(path).read()
        orig_src = src

        for name, code in overrides.items():
            if name in replaced:
                continue
            if f"void {name}(void)" in src:
                src, ok = replace_fn_body(src, name, code)
                if ok:
                    replaced.add(name)

        # Inline fixups for self-relative calls (push real guest return VA instead of RECOMP_RETADDR)
        inline_fixes = [
            (
                "RECOMP_CALL(sub_01BA101B); /* 0x01BA1016: call 0x1ba101b */",
                "PUSH32(esp, 0x01BA101Bu); RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); RECOMP_TAIL_CALL(sub_01BA101B);",
                "0x01BA1016 call $+5",
            ),
            (
                "RECOMP_CALL(sub_01BA1022); /* 0x01BA101B: call 0x1ba1022 */",
                "PUSH32(esp, 0x01BA1020u); goto L_01BA1022;",
                "0x01BA101B call $+2",
            ),
            (
                "RECOMP_CALL(sub_01AB20EB); /* 0x01AB20E2: call 0x1ab20eb */",
                "PUSH32(esp, 0x01AB20E7u); RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); RECOMP_TAIL_CALL(sub_01AB20EB);",
                "0x01AB20E2 call",
            ),
            (
                "RECOMP_CALL(sub_01AB210D); /* 0x01AB2100: call 0x1ab210d */",
                "PUSH32(esp, 0x01AB2105u); RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); RECOMP_TAIL_CALL(sub_01AB210D);",
                "0x01AB2100 call",
            ),
            (
                "RECOMP_CALL(sub_01AFD0B9); /* 0x01AFD093: call 0x1afd0b9 */",
                "PUSH32(esp, 0x01AFD098u); RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); RECOMP_TAIL_CALL(sub_01AFD0B9);",
                "0x01AFD093 call",
            ),
            (
                "RECOMP_CALL(sub_01F686E7); /* 0x01F686E2: call 0x1f686e7 */",
                "PUSH32(esp, 0x01F686E7u); RECOMP_FLAGS_OUT(); RECOMP_REGS_OUT(); RECOMP_TAIL_CALL(sub_01F686E7);",
                "0x01F686E2 call",
            ),
            (
                "/* int3 breakpoint */ { RECOMP_REGS_OUT(); return; } /* 0x01EB296D: int3  */",
                "eax = POP32_VAL(esp); RECOMP_FLAGS_OUT(); RECOMP_ITAIL(eax); { RECOMP_REGS_OUT(); return; }",
                "0x01EB296D int3",
            ),
        ]
        for old, new, label in inline_fixes:
            if old in src:
                src = src.replace(old, new)
                patched_inline.append(f"{fn}:{label}")

        # Fix `sub_01BA1016` fallthrough `RECOMP_ITAIL` right after `RECOMP_TAIL_CALL` (dead code ok, or harmless)
        if src != orig_src:
            open(path, "w", newline="\n").write(src)

    # Also ensure every push_call / push3 stub declared in overrides has its declaration
    missing = set(overrides) - replaced
    print(f"[*] Planned overrides: {cnt} (total={len(overrides)})")
    print(f"[*] Replaced in gen_securom: {len(replaced)}, missing={len(missing)}")
    if missing:
        print("    missing sample:", sorted(missing)[:10])
    print(f"[*] Inline patches applied: {patched_inline}")

    # Check gen_securom/recomp_0000.c needs sub_01166690 declaration in recomp_funcs.h (already included)
    # Check gen_securom/recomp_0006.c has sub_01AB20EB/01AB210D in recomp_funcs.h (already included)
    # Check gen_cont overlaps against gen
    gen_txt = open(r"C:\Project\nfsps-android\gen\recomp_dispatch.c").read()
    gen_vas = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", gen_txt)}
    cont_txt = open(r"C:\Project\nfsps-android\gen_cont\recomp_part.c").read()
    cont_vas = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", cont_txt)]
    dups = set(cont_vas) & gen_vas
    print(f"[*] gen_cont entries={len(cont_vas)}, overlaps with gen={len(dups)}")

    # Strip any duplicate function definitions from gen_cont so linker has zero multiple-definition errors
    if dups:
        removed = 0
        for fn in sorted(os.listdir(r"C:\Project\nfsps-android\gen_cont")):
            if not fn.endswith(".c") or fn == "recomp_part.c":
                continue
            p = os.path.join(r"C:\Project\nfsps-android\gen_cont", fn)
            s = open(p).read()
            orig_s = s
            for va in sorted(dups):
                name = f"sub_{va:08X}"
                pat = re.compile(rf"^void {name}\(void\)\s*\{{[^\n]*\}}[ \t]*\n|^void {name}\(void\)\s*\{{.*?^\}}[ \t]*\n", re.M | re.S)
                s, n = pat.subn("", s)
                removed += n
            if s != orig_s:
                open(p, "w", newline="\n").write(s)
        print(f"[*] Removed {removed} duplicate definitions from gen_cont/")


if __name__ == "__main__":
    main()
