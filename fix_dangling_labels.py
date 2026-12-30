#!/usr/bin/env python3
"""Remove dangling `case 0x...: goto L_...;` lines and turn dangling `goto L_...;` into RECOMP_ITAIL."""
import os
import re

DIRS = [
    r"C:\Project\nfsps-android\gen",
    r"C:\Project\nfsps-android\gen_cont",
    r"C:\Project\nfsps-android\gen_boot_text",
    r"C:\Project\nfsps-android\gen_text_closure",
    r"C:\Project\nfsps-android\gen_dia2",
    r"C:\Project\nfsps-android\gen_securom",
    r"C:\Project\nfsps-android\gen_miss_dia",
    r"C:\Project\nfsps-android\gen_miss_dia2",
    r"C:\Project\nfsps-android\gen_miss_dia3",
]
FN_RE = re.compile(r"^void sub_[0-9A-F]{8}\(void\)\s*\{", re.M)
LBL_RE = re.compile(r"^\s*(L_[0-9A-F]{8}):", re.M)
CASE_RE = re.compile(r"^\s*case 0x[0-9A-F]{8}u:\s*goto (L_[0-9A-F]{8});\s*$")
GOTO_RE = re.compile(r"goto (L_([0-9A-F]{8}));")

tot_cases = tot_gotos = 0
for d in DIRS:
    for fn in sorted(os.listdir(d)):
        if not fn.endswith(".c") or fn == "recomp_part.c":
            continue
        p = os.path.join(d, fn)
        txt = open(p).read()
        # Split into functions
        hits = list(FN_RE.finditer(txt))
        if not hits:
            continue
        # Quick scan using line-based function chunks
        lines = txt.splitlines(keepends=True)
        chunks = []
        cur = []
        in_fn = False
        depth = 0
        for line in lines:
            if not in_fn and FN_RE.match(line):
                if cur:
                    chunks.append((False, cur))
                    cur = []
                in_fn = True
                depth = line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            elif in_fn:
                depth += line.count("{") - line.count("}")
                cur.append(line)
                if depth <= 0:
                    chunks.append((True, cur))
                    cur = []
                    in_fn = False
            else:
                cur.append(line)
        if cur:
            chunks.append((in_fn, cur))

        out_lines = []
        changed = False
        for is_fn, flines in chunks:
            if not is_fn:
                out_lines.extend(flines)
                continue
            body = "".join(flines)
            defined = set(LBL_RE.findall(body))
            new_flines = []
            for line in flines:
                mc = CASE_RE.match(line)
                if mc and mc.group(1) not in defined:
                    tot_cases += 1
                    changed = True
                    continue
                def repl_g(m):
                    global tot_gotos, changed
                    if m.group(1) in defined:
                        return m.group(0)
                    tot_gotos += 1
                    changed = True
                    return f"{{ RECOMP_ITAIL(0x{m.group(2)}u); {{ RECOMP_REGS_OUT(); return; }} }}"
                nl = GOTO_RE.sub(repl_g, line)
                new_flines.append(nl)
            out_lines.extend(new_flines)
        if changed:
            open(p, "w", newline="\n").writelines(out_lines)

print(f"Removed {tot_cases} dangling switch cases, rewrote {tot_gotos} dangling gotos")
