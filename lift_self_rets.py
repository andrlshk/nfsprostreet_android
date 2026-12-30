#!/usr/bin/env python3
"""Lift the 17 missing <ret> VAs discovered by fix_self_icall.py into gen_miss_dia3/recomp_self_0000.c."""
import os
import shutil
import sys

sys.path.insert(0, r"C:\Project\nfsps-android")
import lift_xchg_rets as lxr

MISS_DIA = [
    0x019F4503,
    0x01A0702F,
    0x01BCA078,
    0x01BE00C7,
    0x01BE506E,
    0x01BEB040,
    0x01BFC097,
    0x01C130F5,
    0x01C2305A,
    0x01C3C05B,
    0x01C3D0D2,
    0x01E25042,
    0x01E2A0A8,
    0x01E2D03A,
    0x01E3005B,
    0x01E5D04A,
    0x01E6406C,
]

def main():
    existing = lxr.load_existing()
    tmp_d = os.path.join(lxr.ROOT, "build", "tmp_self_d")
    if os.path.exists(tmp_d):
        shutil.rmtree(tmp_d)
    print(f"Lifting {len(MISS_DIA)} MISS_DIA VAs...")
    lxr.lift_scoped(os.path.join(lxr.ROOT, "build", "cat_self_d.json"), tmp_d, lxr.DIA_LO, lxr.DIA_HI, MISS_DIA)
    nd = lxr.integrate(tmp_d, os.path.join(lxr.ROOT, "gen_miss_dia3"), "recomp_self", existing, lxr.DIA_LO, lxr.DIA_HI)
    print(f"DONE: added dia={nd}")

if __name__ == "__main__":
    main()
