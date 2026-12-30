#!/usr/bin/env python3
"""Parallel ARM64 NDK r27c compiler for ps_online lifted shards (-O3 -march=armv8.2-a + ccache)."""
import argparse
import os
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

NDK_CLANG_EXE = (
    r"C:\Users\Andrew\AppData\Roaming\nx2android\toolchains\android-ndk-r27c"
    r"\toolchains\llvm\prebuilt\windows-x86_64\bin\clang.exe"
)
CCACHE_EXE = r"C:\Project\nfsps-android\tools\ccache\ccache.exe"
CCACHE_DIR = r"C:\Project\nfsps-android\out_ps_online\ccache"
RT_DIR = r"C:\Project\nfsps-android\ps_online\lifter\runtime"


def make_env():
    env = os.environ.copy()
    env["CCACHE_DIR"] = CCACHE_DIR
    env["CCACHE_MAXSIZE"] = "4G"
    env["CCACHE_BASEDIR"] = r"C:\Project\nfsps-android"
    return env


def compile_one(src, obj, lift_dir, opt, use_ccache, env):
    deps = [src, os.path.join(RT_DIR, "cpu.h"), os.path.join(lift_dir, "decls.h")]
    min_mtime = max(os.path.getmtime(d) for d in deps)
    if os.path.exists(obj) and os.path.getmtime(obj) >= min_mtime:
        return src, 0, "", os.path.getsize(obj), True
    cmd = ([CCACHE_EXE] if use_ccache else []) + [
        NDK_CLANG_EXE, "--target=aarch64-linux-android29",
        "-c", src, "-o", obj,
        "-I", RT_DIR, "-I", lift_dir,
        opt, "-march=armv8.2-a", "-w", "-fno-strict-aliasing", "-fwrapv",
        "-fno-math-errno", "-fno-trapping-math", "-ffp-contract=fast",
        "-fno-stack-protector", "-U_FORTIFY_SOURCE", "-D_FORTIFY_SOURCE=0",
        "-fno-unwind-tables", "-fno-asynchronous-unwind-tables",
        "-fomit-frame-pointer", "-fvisibility=hidden", "-g0",
    ]
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
    sz = os.path.getsize(obj) if os.path.exists(obj) else 0
    return src, r.returncode, r.stdout, sz, False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("lift_dir")
    ap.add_argument("obj_dir")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--opt", default="-O3")
    ap.add_argument("--only", nargs="*", default=None)
    ap.add_argument("--no-ccache", action="store_true")
    args = ap.parse_args()

    os.makedirs(args.obj_dir, exist_ok=True)
    use_ccache = (not args.no_ccache) and os.path.exists(CCACHE_EXE)
    env = make_env()
    if use_ccache:
        os.makedirs(CCACHE_DIR, exist_ok=True)

    files = sorted(
        fn for fn in os.listdir(args.lift_dir)
        if fn.endswith(".c") and (not args.only or fn in args.only)
    )
    t0 = time.time()
    ok = fail = cached = total_sz = 0
    errors = []
    with ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futs = [
            ex.submit(
                compile_one,
                os.path.join(args.lift_dir, fn),
                os.path.join(args.obj_dir, fn[:-2] + ".o"),
                args.lift_dir,
                args.opt,
                use_ccache,
                env,
            )
            for fn in files
        ]
        for i, fut in enumerate(as_completed(futs), 1):
            src, rc, out, sz, was_cached = fut.result()
            if rc == 0:
                ok += 1
                total_sz += sz
                if was_cached:
                    cached += 1
            else:
                fail += 1
                errors.append((os.path.basename(src), out[:600]))
                print(f"[FAIL] {os.path.basename(src)}: {out[:400]}", flush=True)
            if i % 16 == 0 or i == len(files):
                print(f"[*] {i}/{len(files)} ok={ok} (cached={cached}) fail={fail} "
                      f"size={total_sz/1048576:.1f} MB ({time.time()-t0:.1f}s)", flush=True)
    print(f"=== DONE: ok={ok}/{len(files)} fail={fail} total_obj={total_sz/1048576:.2f} MB time={time.time()-t0:.1f}s ===")
    if use_ccache:
        s = subprocess.run([CCACHE_EXE, "-s"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
        print(s.stdout.strip())
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
