#!/usr/bin/env python3
"""Rewrite unrewritten SecuROM obfuscated call/thunk `ret` idioms across all lifted gen* dirs:

Shape A (adj4 call — 256 sites: xchg, 3-xor swap, push reg/imm):
    ... (xchg [esp], reg  |  xor swap [esp], reg  |  push reg/imm)
    add/sub dword ptr [esp + 4], K
    [nop | sar eax, 0]
    RECOMP_FLAGS_OUT(); esp += 4; { RECOMP_REGS_OUT(); return; } /* 0x...: ret */
  (EXCLUDING `pushfd; sub [esp+4], K; popfd; ret` which is a 38-site VM/stub idiom!)
  Rewrites the `ret` line to:
    { uint32_t _rt = MEM32(esp); esp += 4; uint32_t _ret = MEM32(esp); esp += 4;
      RECOMP_FLAGS_OUT(); RECOMP_ICALL(_rt); RECOMP_FLAGS_IN();
      RECOMP_ITAIL(_ret); { RECOMP_REGS_OUT(); return; } }

Shape B (no-adj4 tail-jump thunk — `gen/recomp_0024.c` etc.):
    ... (xchg dword ptr [esp], reg  |  xor reg, [esp]; xor [esp], reg; xor reg, [esp])
    RECOMP_FLAGS_OUT(); esp += 4; { RECOMP_REGS_OUT(); return; } /* 0x...: ret */
  Rewrites the `ret` line to:
    { uint32_t _rt = MEM32(esp); esp += 4;
      RECOMP_FLAGS_OUT(); RECOMP_ITAIL(_rt); { RECOMP_REGS_OUT(); return; } }

Note: Replacing ONLY the `ret` line creates zero dangling labels or goto issues.
"""
import argparse
import glob
import os
import re
from collections import Counter

ROOT = r"C:\Project\nfsps-android"
DIRS = [
    "gen",
    "gen_cont",
    "gen_boot_text",
    "gen_miss_text",
    "gen_text_closure",
    "gen_dia2",
    "gen_dia_rest",
    "gen_dia_closure",
    "gen_securom",
    "gen_miss_dia",
    "gen_miss_dia2",
    "gen_miss_dia3",
]

PAT_RET_PLAIN = re.compile(
    r"^(\s*)RECOMP_FLAGS_OUT\(\); esp \+= 4; \{ RECOMP_REGS_OUT\(\); return; \} /\* (0x[0-9A-Fa-f]+): ret\s*\*/\s*$"
)
PAT_ESP4_ADJ = re.compile(
    r"MEM32\(esp \+ 0x4\) = MEM32\(esp \+ 0x4\) ([+-]) (0x[0-9A-Fa-f]+u|\d+u?); /\* 0x[0-9A-Fa-f]+: (add|sub) dword ptr \[esp \+ 4\],"
)
PAT_PUSH_IMM_GOTO = re.compile(
    r"PUSH32\(esp, (0x[0-9A-Fa-f]{7,8}u)\); /\* 0x[0-9A-Fa-f]+: push 0x[0-9a-f]+ \*/"
)
PAT_XCHG_ESP = re.compile(r"xchg dword ptr \[esp\], (\w+)")
PAT_XOR_SWAP_END = re.compile(r"xor (\w+), dword ptr \[esp\]")
PAT_XOR_SWAP_MID = re.compile(r"xor dword ptr \[esp\], (\w+)")


def has_3xor_swap(blk_lines):
    # Match xor r, [esp] / xor [esp], r / xor r, [esp] right at end of blk_lines
    ops = []
    for l in blk_lines:
        cm = re.search(r"/\* 0x[0-9A-Fa-f]+: ([^*]+?)\s*\*/", l)
        if cm:
            ops.append(cm.group(1).strip())
    if len(ops) < 3:
        return False
    m1 = PAT_XOR_SWAP_END.fullmatch(ops[-3])
    m2 = PAT_XOR_SWAP_MID.fullmatch(ops[-2])
    m3 = PAT_XOR_SWAP_END.fullmatch(ops[-1])
    return bool(m1 and m2 and m3 and m1.group(1) == m2.group(1) == m3.group(1))


def has_xchg_at_end(blk_lines):
    for l in reversed(blk_lines):
        if "xchg dword ptr [esp]," in l:
            return True
        cm = re.search(r"/\* 0x[0-9A-Fa-f]+: ([^*]+?)\s*\*/", l)
        if cm:
            return False
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()

    disp_path = os.path.join(ROOT, "gen_merged", "recomp_dispatch_all.c")
    disp_txt = open(disp_path, "r").read()
    existing = {int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u", disp_txt)}

    stats_a = Counter()
    stats_b = Counter()
    skipped_popfd = Counter()
    subshapes_a = Counter()
    touched_files = []
    missing_rets = {}  # ret_va -> list of info
    resolved_rets = set()

    for d in DIRS:
        dp = os.path.join(ROOT, d)
        if not os.path.isdir(dp):
            continue
        for fn in sorted(glob.glob(os.path.join(dp, "recomp_*.c"))):
            bn = os.path.basename(fn)
            if "dispatch" in bn or "part" in bn:
                continue
            raw = open(fn, "r", errors="ignore").read()
            lines = raw.splitlines(keepends=True)

            # Map label -> pushed immediate VAs in same file
            push_to_label = {}
            for i in range(len(lines) - 1):
                mp = PAT_PUSH_IMM_GOTO.search(lines[i])
                if mp:
                    m2 = re.search(r"goto (L_[0-9A-F]{8});", lines[i + 1])
                    if m2:
                        push_to_label.setdefault(m2.group(1), []).append(
                            int(mp.group(1)[:-1], 16)
                        )

            changed = False
            for i, line in enumerate(lines):
                m = PAT_RET_PLAIN.match(line.rstrip("\r\n"))
                if not m:
                    continue
                indent, rva_str = m.group(1), m.group(2)
                eol = "\r\n" if line.endswith("\r\n") else "\n"

                lo = max(0, i - 20)
                for j in range(i - 1, lo - 1, -1):
                    s = lines[j].strip()
                    if (
                        s.startswith("RECOMP_ENTER")
                        or s.startswith("}")
                        or s.startswith("RECOMP_CALL")
                        or s.startswith("RECOMP_ICALL")
                        or s.startswith("goto ")
                    ):
                        lo = j + 1
                        break

                blk_lines = lines[lo:i]
                madj = None
                adj_idx = -1
                for idx, bl in enumerate(blk_lines):
                    mm = PAT_ESP4_ADJ.search(bl)
                    if mm:
                        madj = mm
                        adj_idx = idx

                if madj is not None:
                    # Only allow empty or pure no-op instructions between adj4 and ret.
                    # This cleanly excludes both pushfd/popfd VM stubs (38) and any normal
                    # epilogue that pops/adjusts esp after an earlier [esp+4] arithmetic (2).
                    after_ops = [
                        cm.group(1).strip()
                        for bl in blk_lines[adj_idx + 1 :]
                        for cm in [re.search(r"/\* 0x[0-9A-Fa-f]+: ([^*]+?)\s*\*/", bl)]
                        if cm
                    ]
                    if any(
                        not (
                            op == "nop"
                            or re.fullmatch(r"(?:sar|shr|shl) \w+, 0", op)
                        )
                        for op in after_ops
                    ):
                        skipped_popfd[d] += 1
                        continue

                    # Classify sub-shape before adj4
                    blk_txt = "".join(blk_lines[:adj_idx])
                    if "xchg dword ptr [esp]" in blk_txt:
                        subshapes_a["xchg"] += 1
                    elif has_3xor_swap(blk_lines[:adj_idx]):
                        subshapes_a["xor_swap"] += 1
                    elif "PUSH32(esp," in blk_txt:
                        subshapes_a["push"] += 1
                    else:
                        subshapes_a["other"] += 1

                    # Resolve static <ret> VA if visible in same file
                    sign = 1 if madj.group(1) == "+" else -1
                    kval = int(madj.group(2).rstrip("u"), 0)
                    for j in range(i - 1, max(0, i - 45), -1):
                        s = lines[j].strip()
                        if s.startswith("L_"):
                            lbl = s.rstrip(":")
                            if lbl in push_to_label:
                                for base in push_to_label[lbl]:
                                    t = (base + sign * kval) & 0xFFFFFFFF
                                    resolved_rets.add(t)
                                    if t not in existing:
                                        missing_rets.setdefault(t, []).append(
                                            f"{d}/{bn}:{i+1} (base=0x{base:08X} {sign*kval:+d})"
                                        )
                        if s.startswith("RECOMP_ENTER"):
                            break

                    stats_a[d] += 1
                    if args.apply:
                        lines[i] = (
                            f"{indent}{{ uint32_t _rt = MEM32(esp); esp += 4; "
                            f"uint32_t _ret = MEM32(esp); esp += 4; "
                            f"RECOMP_FLAGS_OUT(); RECOMP_ICALL(_rt); RECOMP_FLAGS_IN(); "
                            f"RECOMP_ITAIL(_ret); {{ RECOMP_REGS_OUT(); return; }} }} "
                            f"/* obf-adj4-ret {rva_str} */{eol}"
                        )
                        changed = True
                else:
                    # Shape B: xchg [esp], reg; ret  OR  3-xor swap; ret (tail-jump thunks)
                    if has_xchg_at_end(blk_lines) or has_3xor_swap(blk_lines):
                        stats_b[d] += 1
                        if args.apply:
                            lines[i] = (
                                f"{indent}{{ uint32_t _rt = MEM32(esp); esp += 4; "
                                f"RECOMP_FLAGS_OUT(); RECOMP_ITAIL(_rt); "
                                f"{{ RECOMP_REGS_OUT(); return; }} }} "
                                f"/* obf-thunk-ret {rva_str} */{eol}"
                            )
                            changed = True

            if changed:
                with open(fn, "w", newline="") as f:
                    f.writelines(lines)
                touched_files.append(f"{d}/{bn}")

    print(f"Shape A (adj4 call) total: {sum(stats_a.values())}  subshapes={dict(subshapes_a)}")
    for d in DIRS:
        if stats_a[d]:
            print(f"  {d:18s}: {stats_a[d]:4d}")

    print(f"\nShape B (no-adj4 tail-jump thunk) total: {sum(stats_b.values())}")
    for d in DIRS:
        if stats_b[d]:
            print(f"  {d:18s}: {stats_b[d]:4d}")

    print(f"\nSkipped (pushfd/popfd VM stubs): {sum(skipped_popfd.values())}")
    for d in DIRS:
        if skipped_popfd[d]:
            print(f"  {d:18s}: {skipped_popfd[d]:4d}")

    print(f"\nStatically resolved <ret> VAs: {len(resolved_rets)}, missing from dispatch: {len(missing_rets)}")
    for va in sorted(missing_rets):
        print(f"  MISSING 0x{va:08X}  <- {missing_rets[va][0]}")

    if args.apply:
        print(f"\nAPPLIED to {len(touched_files)} files:")
        for t in touched_files:
            print(f"  {t}")
    else:
        print("\nDRY RUN (pass --apply to write).")


if __name__ == "__main__":
    main()
