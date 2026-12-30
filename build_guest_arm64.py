#!/usr/bin/env python3
"""Incremental parallel ARM64 NDK compiler for lifted C chunks."""
import argparse
import os
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

NDK_CLANG = (
    r"C:\Users\Andrew\AppData\Roaming\nx2android\toolchains\android-ndk-r27c"
    r"\toolchains\llvm\prebuilt\windows-x86_64\bin\aarch64-linux-android29-clang.cmd"
)
PCRECOMP_RT = r"C:\Project\nfsps-android\pcrecomp\runtime\recomp32"
ARM64_HDR = r"C:\Project\nfsps-android\refs\nfsmwpc-recompiled\android\app\src\main\cpp\arm64_guest.h"


def compile_one(src, obj, inc_dirs, opt):
    rt_hdr = os.path.join(PCRECOMP_RT, "recomp_types.h")
    min_mtime = max(os.path.getmtime(src), os.path.getmtime(rt_hdr), os.path.getmtime(ARM64_HDR))
    if os.path.exists(obj) and os.path.getmtime(obj) >= min_mtime:
        return src, 0, "", os.path.getsize(obj), True
    cmd = [
        NDK_CLANG, "-c", src, "-o", obj,
        "-I", PCRECOMP_RT,
    ]
    for d in inc_dirs:
        cmd += ["-I", d]
    cmd += [
        "-DRECOMP_STRICT_ICALL", "-DRECOMP_LOCAL_REGS", "-DRECOMP_X87_WINDOW",
        "RECOMP_MEM_QUAL=",  # replaced below with -D
    ]
    cmd[-1] = "-DRECOMP_MEM_QUAL="
    cmd += [
        opt, "-w", "-fwrapv", "-fno-strict-aliasing", "-fexceptions",
        "-ffp-contract=off", "-fvisibility=hidden", "-g0",
        "-include", ARM64_HDR,
    ]
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    sz = os.path.getsize(obj) if os.path.exists(obj) else 0
    return src, r.returncode, r.stdout, sz, False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src_dir")
    ap.add_argument("obj_dir")
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--opt", default="-O1")
    ap.add_argument("--skip", nargs="*", default=[])
    args = ap.parse_args()

    os.makedirs(args.obj_dir, exist_ok=True)
    skip = set(args.skip)
    files = [
        fn for fn in sorted(os.listdir(args.src_dir))
        if fn.endswith(".c") and fn not in skip
    ]
    t0 = time.time()
    ok = fail = cached = total_sz = 0
    errors = []
    with ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futs = {}
        for fn in files:
            src = os.path.join(args.src_dir, fn)
            obj = os.path.join(args.obj_dir, fn[:-2] + ".o")
            futs[ex.submit(compile_one, src, obj, [args.src_dir], args.opt)] = fn
        done = 0
        for fut in as_completed(futs):
            fn = futs[fut]
            done += 1
            src, rc, out, sz, was_cached = fut.result()
            if rc == 0:
                ok += 1
                total_sz += sz
                if was_cached:
                    cached += 1
            else:
                fail += 1
                errors.append((fn, out.strip()[:400]))
                print(f"[FAIL] {fn}: {out.strip()[:300]}", flush=True)
            if done % 20 == 0 or done == len(files):
                print(f"[*] {done}/{len(files)} ok={ok} (cached={cached}) fail={fail} size={total_sz/1048576:.1f} MB ({time.time()-t0:.1f}s)", flush=True)
    print(f"=== DONE: ok={ok}/{len(files)} fail={fail} total_obj={total_sz/1048576:.2f} MB time={time.time()-t0:.1f}s ===", flush=True)
    if errors:
        print("First errors:")
        for fn, msg in errors[:5]:
            print(f"  {fn}: {msg}")
        raise SystemExit(1)


if __name__ == "__main__":
    main()
