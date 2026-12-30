#!/usr/bin/env python3
"""Package a stripped, ZIP_DEFLATED (level 9) APK v2 signed with an existing signing JSON.
Reuses mkapk.py's AXML manifest builder and APK Signature Scheme v2 signer untouched.
"""
import argparse
import hashlib
import importlib.util
import json
import os
import struct
import sys
import zlib

MKAPK = r"c:\Users\Andrew\Documents\antigravity\zealous-oppenheimer\nx2android\nxnative\dm\android\apk\mkapk.py"


def load_mkapk(args_list):
    saved = sys.argv
    sys.argv = ["mkapk.py"] + args_list
    try:
        spec = importlib.util.spec_from_file_location("mkapk_mod", MKAPK)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        return mod
    finally:
        sys.argv = saved


def build_zip_deflated(entries, compress_exts=(".so", ".spv", ".bin")):
    """entries: [(name, data, align)]. Deflates matching extensions (method 8, level 9)."""
    out, cd = bytearray(), bytearray()
    dos_time, dos_date = 0, ((2026 - 1980) << 9) | (1 << 5) | 1
    for name, data, align in entries:
        nb = name.encode()
        crc = zlib.crc32(data) & 0xFFFFFFFF
        if name.endswith(compress_exts):
            co = zlib.compressobj(9, zlib.DEFLATED, -zlib.MAX_WBITS)
            payload = co.compress(data) + co.flush()
            method, ver = 8, 20
            extra = b""
        else:
            payload = data
            method, ver = 0, 10
            pad = -(len(out) + 30 + len(nb)) % align
            if 0 < pad < 4:
                pad += align
            extra = struct.pack("<HH", 0xD935, pad - 4) + b"\0" * (pad - 4) if pad else b""
        off = len(out)
        out += (
            struct.pack(
                "<IHHHHHIIIHH",
                0x04034B50, ver, 0, method, dos_time, dos_date,
                crc, len(payload), len(data), len(nb), len(extra),
            )
            + nb + extra + payload
        )
        cd += (
            struct.pack(
                "<IHHHHHHIIIHHHHHII",
                0x02014B50, ver, ver, 0, method, dos_time, dos_date,
                crc, len(payload), len(data), len(nb), 0, 0, 0, 0, 0, off,
            )
            + nb
        )
    eocd = struct.pack(
        "<IHHHHIIH", 0x06054B50, 0, 0, len(entries), len(entries), len(cd), len(out), 0
    )
    return bytes(out), bytes(cd), eocd


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("so")
    ap.add_argument("out")
    ap.add_argument("key")
    ap.add_argument("--package", required=True)
    ap.add_argument("--label", required=True)
    ap.add_argument("--lib", required=True)
    ap.add_argument("--version-code", type=int, required=True)
    ap.add_argument("--version-name", required=True)
    ap.add_argument("--landscape", action="store_true")
    ap.add_argument("--internet", action="store_true")
    ap.add_argument("--extra-so", action="append", default=[], help="extra arm64 .so packed into lib/arm64-v8a/")
    ap.add_argument("--assets-dir", action="append", default=[], help="SRC[:DEST_SUBDIR] packed under assets/")
    args = ap.parse_args()

    mk_args = [
        args.so, args.out, args.key,
        "--package", args.package, "--label", args.label, "--lib", args.lib,
        "--version-code", str(args.version_code), "--version-name", args.version_name,
    ]
    if args.landscape:
        mk_args.append("--landscape")
    if args.internet:
        mk_args.append("--internet")
    mk = load_mkapk(mk_args)

    kd = json.load(open(args.key))
    k = {a: int(v) for a, v in kd.items() if a != "cert"}
    crt = bytes.fromhex(kd["cert"])

    so_bytes = open(args.so, "rb").read()
    entries = [
        ("AndroidManifest.xml", mk.axml(mk.MANIFEST), 4),
        (f"lib/arm64-v8a/lib{args.lib}.so", so_bytes, 16384),
    ]
    extra_total = 0
    for eso in args.extra_so:
        edata = open(eso, "rb").read()
        ename = os.path.basename(eso)
        entries.append((f"lib/arm64-v8a/{ename}", edata, 16384))
        extra_total += len(edata)
    assets_count = 0
    assets_total = 0
    for ad in args.assets_dir:
        if ":" in ad and not (len(ad) > 2 and ad[1] == ":" and ad.count(":") == 1):
            src_dir, dst_sub = ad.rsplit(":", 1)
        else:
            src_dir, dst_sub = ad, ""
        src_dir = os.path.abspath(src_dir)
        for root, _dirs, files in os.walk(src_dir):
            for fn in sorted(files):
                fp = os.path.join(root, fn)
                rel = os.path.relpath(fp, src_dir).replace("\\", "/")
                arc = f"assets/{dst_sub.strip('/')}/{rel}" if dst_sub else f"assets/{rel}"
                adata = open(fp, "rb").read()
                entries.append((arc, adata, 4))
                assets_count += 1
                assets_total += len(adata)
    z, cd, eocd = build_zip_deflated(entries)
    apk = mk.sign_v2(z, cd, eocd, k, crt)
    open(args.out, "wb").write(apk)
    print(
        f"{args.out}: {len(apk)} bytes (so_raw={len(so_bytes)}, extra_so={len(args.extra_so)}/{extra_total}B, "
        f"assets={assets_count}/{assets_total}B), signer SHA-256 {hashlib.sha256(crt).hexdigest()[:16]}..."
    )


if __name__ == "__main__":
    main()
