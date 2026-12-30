#!/usr/bin/env python3
"""
Builds the APK assets/ps_vk/ shader bundle containing all 3 validated SPV packs
(fp32_fallback, fp32_bindless, fp16_bindless) plus a compact binary index
ps_vk_shaders.bin for fast zero-JSON loading on Android via AAssetManager.

Binary format (little-endian):
  Header (16B): magic='PSVK' (0x4B565350), version=1, count=207, reserved=0
  Entry[count] (32B each):
    sha1_prefix (8B)     -- first 8 bytes of trimmed DXSO SHA-1 (big-endian bytes)
    file_stem   (16B)    -- NUL-terminated "vs_xxxxxxxxxxxx" / "ps_xxxxxxxxxxxx"
    stage       (u8)     -- 0=VS, 1=PS
    mrt_count   (u8)     -- 0 for VS, 1..2 for PS
    flags       (u8)     -- bit0=writes_depth, bit1=uses_discard, bit2=rel_addr, bit3=vol_guarded
    sampler_mask(u8)     -- bit k set if sampler sK declared
    c_regs      (u16)    -- max uniform vec4 regs (256 for rel_addr VS)
    sampler_types(u16)   -- 2 bits per sampler s0..s7: 0=2d, 1=cube, 2=3d
"""

from __future__ import annotations

import json
import os
import shutil
import struct
import sys

GEN_DIR = r"C:\Project\nfsps-android\ps_vk\generated"
IDX_JSON = os.path.join(GEN_DIR, "shader_pack_index.json")
ASSETS_DIR = os.path.join(GEN_DIR, "assets", "ps_vk")
PACKS = ["fp32_fallback", "fp32_bindless", "fp16_bindless"]


def main() -> int:
    with open(IDX_JSON, "r", encoding="utf-8") as f:
        idx = json.load(f)
    shaders = idx["shaders"]

    if os.path.isdir(ASSETS_DIR):
        shutil.rmtree(ASSETS_DIR)
    os.makedirs(ASSETS_DIR, exist_ok=True)

    total_spv = 0
    for pack in PACKS:
        src = os.path.join(GEN_DIR, f"spv_{pack}")
        dst = os.path.join(ASSETS_DIR, f"spv_{pack}")
        os.makedirs(dst, exist_ok=True)
        for fn in sorted(os.listdir(src)):
            if not fn.endswith(".spv"):
                continue
            sp = os.path.join(src, fn)
            dp = os.path.join(dst, fn)
            shutil.copy2(sp, dp)
            total_spv += os.path.getsize(dp)

    entries = bytearray()
    type_code = {"2d": 0, "cube": 1, "3d": 2}
    for sid, s in sorted(shaders.items()):
        sha_bytes = bytes.fromhex(s["sha1_dxvk"][:16])
        stem_b = s["file_stem"].encode("ascii")
        assert len(stem_b) < 16, stem_b
        stem_pad = stem_b + b"\x00" * (16 - len(stem_b))
        stage = 1 if s["stage"] == "ps" else 0
        mrt = int(s["mrt_count"])
        flags = 0
        if s["writes_depth"]: flags |= 1
        if s["uses_discard"]: flags |= 2
        if s["uses_relative_addr"]: flags |= 4
        if s["packs"]["fp16_bindless"]["vol_guard_kind"] != "none": flags |= 8
        smask = 0
        stypes = 0
        for k_str, tname in s["samplers"].items():
            k = int(k_str)
            if 0 <= k < 8:
                smask |= (1 << k)
                stypes |= (type_code.get(tname, 0) << (2 * k))
        entries += struct.pack(
            "<8s16sBBBBHH",
            sha_bytes, stem_pad, stage, mrt, flags, smask,
            int(s["c_regs"]), stypes,
        )

    header = struct.pack("<IIII", 0x4B565350, 1, len(shaders), 0)
    bin_path = os.path.join(ASSETS_DIR, "ps_vk_shaders.bin")
    with open(bin_path, "wb") as bf:
        bf.write(header)
        bf.write(entries)

    print(f"Built {ASSETS_DIR}: {len(shaders)} shaders x 3 packs ({total_spv} B SPV) + index ({len(header) + len(entries)} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
