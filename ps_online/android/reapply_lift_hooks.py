#!/usr/bin/env python3
"""Reapply all functional hooks onto freshly generated lift shards.

Data-driven by function name (sub_xxxxxxxx) so it works even if genall.py
reshuffles functions across shards.

Hooks handled:
  1. Header-only hooks applied in-place:
     - sub_004b0b50: #07 linear-depth prepass skip (ps_vk_router_prepass_opt_enabled)
     - sub_004bcae0: FusionFix base 16:9 aspect ratio override (ps_get_rel_ar)
     - sub_005b8670: NULL pointer guard on arg2 (guest_va=0x0 crash fix)
     - sub_00906870: __attribute__((weak)) for native ARM64 memcpy/memmove override
     - sub_00748820: FusionFix section 2500 (0x9c4) streamer-pool fix (0x7489f8/0x748a09)
  2. Function-level transplant from --ref-dir (default: out_ps_online/lift):
     - All sub_* containing ps_re_ or ps_fx_ hooks (including their extern lines).
"""
import argparse
import glob
import os
import re
import sys

FUNC_HDR_RE = re.compile(
    r"^(?:__attribute__\(\(weak\)\)\s+)?void\s+(sub_[0-9a-f]{8}(?:_ring)?)\s*\("
)
HOOK_RE = re.compile(r"\b(ps_re_\w+|ps_fx_\w+)\b")
BANNER_RE = re.compile(r"^/\*\s*=====\s*(sub_[0-9a-f]{8})")


def split_blocks(text):
    """Split a shard file into (preamble, list of (name, block_text))."""
    lines = text.splitlines(keepends=True)
    # Locate each function header line
    headers = []
    for i, ln in enumerate(lines):
        m = FUNC_HDR_RE.match(ln)
        if m:
            # Walk backward to include contiguous extern / /* ===== */ lines right before header
            start = i
            while start > 0:
                prev = lines[start - 1].lstrip()
                if prev.startswith("extern ") or prev.startswith("/* ====="):
                    start -= 1
                else:
                    break
            headers.append((start, m.group(1)))
    if not headers:
        return text, []
    preamble = "".join(lines[: headers[0][0]])
    blocks = []
    for idx, (start, name) in enumerate(headers):
        end = headers[idx + 1][0] if idx + 1 < len(headers) else len(lines)
        blocks.append((name, "".join(lines[start:end])))
    return preamble, blocks


def collect_ref_hooks(ref_dir, skip_names):
    hooks = {}
    for fp in sorted(glob.glob(os.path.join(ref_dir, "shard_*.c"))):
        text = open(fp, encoding="utf-8", errors="replace").read()
        if "ps_re_" not in text and "ps_fx_" not in text:
            continue
        _pre, blocks = split_blocks(text)
        for name, blk in blocks:
            if name in skip_names:
                continue
            if HOOK_RE.search(blk):
                # Strip any trailing blank lines from unrelated code; keep newline
                hooks[name] = (os.path.basename(fp), blk)
    return hooks


def patch_004b0b50(blk):
    if "ps_vk_router_prepass_opt_enabled" in blk:
        return blk, False
    pat = re.compile(r"(void\s+sub_004b0b50\s*\([^)]*\)\s*\{\s*LR_ENTER;\s*\r?\n)")
    ins = (
        r"\1"
        "    extern int32_t ps_vk_router_prepass_opt_enabled(void);\n"
        "    if (ps_vk_router_prepass_opt_enabled()) { POP32(c->eip); c->esp = _r_esp; return; }\n"
    )
    new_blk, n = pat.subn(ins, blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_004b0b50 (#07 prepass hook)")
    return new_blk, True


def patch_004bcae0(blk):
    if "ps_get_rel_ar" in blk:
        return blk, False
    pat = re.compile(r"(L_004bcae0:;[^\n]*\r?\n)")
    ins = (
        r"\1"
        "    /* FusionFix: base aspect ratio is always 16:9; FOV/HUD/movies correct for actual AR. */\n"
        "    {\n"
        "        extern double ps_get_rel_ar(void);\n"
        "        if (ps_get_rel_ar() > 0.75) {\n"
        "            FPUSH((double)(16.0f / 9.0f));\n"
        "            POP32(c->eip); { c->esp = _r_esp; return; }\n"
        "        }\n"
        "    }\n"
    )
    new_blk, n = pat.subn(ins, blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_004bcae0 (FusionFix AR hook)")
    return new_blk, True


def patch_005b8670(blk):
    if "if (!MR32(_r_esp + 0x8u))" in blk:
        return blk, False
    pat = re.compile(r"(L_005b8670:;[^\n]*\r?\n)")
    ins = (
        r"\1"
        "    if (!MR32(_r_esp + 0x8u)) { POP32(c->eip); c->eax = 0u; c->esp = _r_esp; return; }\n"
    )
    new_blk, n = pat.subn(ins, blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_005b8670 (NULL guard)")
    return new_blk, True


def patch_00906870_weak(blk):
    if "__attribute__((weak)) void sub_00906870" in blk:
        return blk, False
    pat = re.compile(r"^void\s+sub_00906870\s*\(", re.M)
    new_blk, n = pat.subn("__attribute__((weak)) void sub_00906870(", blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_00906870 (weak attribute)")
    return new_blk, True


def patch_006d1590_release(blk):
    if "__atomic_thread_fence(__ATOMIC_RELEASE)" in blk:
        return blk, False
    pat = re.compile(r"([ \t]*MR32\(_r_ebx\+0x14u\)\s*=\s*\(_r_edi\);\r?\n)")
    ins = "    { __atomic_thread_fence(__ATOMIC_RELEASE); }\n" + r"\1"
    new_blk, n = pat.subn(ins, blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_006d1590 (0x6d15d2 release fence)")
    return new_blk, True


def patch_006d15e0_acquire(blk):
    if "__atomic_thread_fence(__ATOMIC_ACQUIRE)" in blk:
        return blk, False
    pat = re.compile(r"(L_006d1607:;[^\n]*\r?\n)")
    ins = r"\1" + "    { __atomic_thread_fence(__ATOMIC_ACQUIRE); }\n"
    new_blk, n = pat.subn(ins, blk, count=1)
    if n != 1:
        raise RuntimeError("Failed to patch sub_006d15e0 (0x6d1607 acquire fence)")
    return new_blk, True


def patch_00748820_fusionfix(blk):
    marker = "/* FusionFix: section 2500 -> streamer pool */"
    if marker in blk:
        return blk, False
    changed = False
    for lbl in ("L_007489f8", "L_00748a09"):
        pat = re.compile(rf"({lbl}:;[^\n]*\r?\n)")
        ins = rf"\1    MR8(_r_esp+0x13u) = (0x0u); {marker}\n"
        blk, n = pat.subn(ins, blk, count=1)
        if n != 1:
            raise RuntimeError(f"Failed to patch sub_00748820 ({lbl})")
        changed = True
    return blk, changed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target_dir", help="Freshly lifted shard directory")
    ap.add_argument(
        "--ref-dir",
        default=r"C:\Project\nfsps-android\out_ps_online\lift",
        help="Reference shard directory holding existing ps_re_*/ps_fx_* hooks",
    )
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    inplace = {
        "sub_004b0b50": patch_004b0b50,
        "sub_004bcae0": patch_004bcae0,
        "sub_005b8670": patch_005b8670,
        "sub_00906870": patch_00906870_weak,
        "sub_006d1590": patch_006d1590_release,
        "sub_006d15e0": patch_006d15e0_acquire,
        "sub_00748820": patch_00748820_fusionfix,
    }
    ref_hooks = collect_ref_hooks(args.ref_dir, set(inplace.keys()))
    print(f"[hooks] collected {len(ref_hooks)} transplanted hooks from {args.ref_dir}:")
    for name in sorted(ref_hooks):
        print(f"  - {name} (from {ref_hooks[name][0]})")

    applied_inplace = set()
    applied_ref = set()
    modified_files = []

    for fp in sorted(glob.glob(os.path.join(args.target_dir, "shard_*.c"))):
        text = open(fp, encoding="utf-8", errors="replace").read()
        preamble, blocks = split_blocks(text)
        if not blocks:
            continue
        changed = False
        new_blocks = []
        for name, blk in blocks:
            if name in inplace:
                blk2, did = inplace[name](blk)
                applied_inplace.add(name)
                if did:
                    changed = True
                new_blocks.append(blk2)
            elif name in ref_hooks:
                _src_fn, ref_blk = ref_hooks[name]
                if blk != ref_blk:
                    changed = True
                applied_ref.add(name)
                new_blocks.append(ref_blk)
            else:
                new_blocks.append(blk)
        if changed:
            modified_files.append(os.path.basename(fp))
            if not args.dry_run:
                with open(fp, "w", encoding="utf-8", newline="\n") as out:
                    out.write(preamble + "".join(new_blocks))

    # Handle _ring alias (e.g. sub_004b27e0_ring lives next to sub_004b27e0)
    missing_ref = sorted(set(ref_hooks.keys()) - applied_ref)
    if missing_ref:
        print(f"[WARN] hooks not matched by exact name (check manually): {missing_ref}")
    missing_ip = sorted(set(inplace.keys()) - applied_inplace)
    if missing_ip:
        print(f"[ERR] missing in-place hooks: {missing_ip}", file=sys.stderr)
        return 1

    print(
        f"[hooks] applied inplace={len(applied_inplace)}/{len(inplace)} "
        f"transplant={len(applied_ref)}/{len(ref_hooks)} "
        f"modified_files={len(modified_files)} dry_run={args.dry_run}"
    )
    if modified_files:
        print("  files:", ", ".join(modified_files))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
