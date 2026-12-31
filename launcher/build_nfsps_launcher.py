#!/usr/bin/env python3
"""Build NFS ProStreet Android Java Launcher APK (pure native Views + NativeActivity :game),
mirroring NFSHPR launcher/build_launcher.py architecture strictly.
"""
import argparse, hashlib, json, os, shutil, struct, subprocess, zipfile, zlib
from pathlib import Path

ROOT = Path(r"C:\Project\nfsps-android\launcher")
SRC_DIR = ROOT / "src"
BUILD_DIR = ROOT / "build"
CLASSES_DIR = BUILD_DIR / "classes"
DEX_DIR = BUILD_DIR / "dex"

R8_JAR = Path(r"c:\Users\Andrew\Documents\antigravity\zealous-oppenheimer\launcher\tools\r8.jar")
ANDROID_JAR = Path(r"C:\Users\Andrew\.gradle\caches\8.14.3\transforms\0e384a7765b6a3b7071cf2123bb437ea\transformed\android.jar")
JAVAC = r"C:\Program Files\Java\jdk-26.0.1\bin\javac.exe"
JAVA = r"C:\Program Files\Java\jdk-26.0.1\bin\java.exe"

PKG = "com.nfsps.online"
LABEL = "NFS ProStreet"
MIN_SDK, TARGET_SDK = 29, 36
ANDROID_NS = "http://schemas.android.com/apk/res/android"
ATTR_IDS = {
    "label": 0x01010001, "icon": 0x01010002, "name": 0x01010003,
    "drawable": 0x01010199,
    "hasCode": 0x0101000c, "debuggable": 0x0101000f, "exported": 0x01010010,
    "process": 0x01010011, "screenOrientation": 0x0101001e,
    "configChanges": 0x0101001f, "value": 0x01010024,
    "minSdkVersion": 0x0101020c, "versionCode": 0x0101021b,
    "versionName": 0x0101021c, "targetSdkVersion": 0x01010270,
    "maxSdkVersion": 0x01010271, "isGame": 0x010103f4,
    "supportsRtl": 0x010103af,
    "extractNativeLibs": 0x010104ea, "appCategory": 0x01010545,
    "requestLegacyExternalStorage": 0x01010603,
}
T_REF, T_STRING, T_INT_DEC, T_INT_HEX, T_BOOL = 0x01, 0x03, 0x10, 0x11, 0x12
CONFIG_CHANGES = (
    0x0001 | 0x0002 | 0x0004 | 0x0008 | 0x0010 | 0x0020 | 0x0040 | 0x0080 |
    0x0100 | 0x0200 | 0x0400 | 0x0800 | 0x1000 | 0x2000 | 0x4000 | 0x10000000 | 0x40000000
)


def make_manifest(vcode, vname, debuggable=False):
    return ("manifest", [(False, "package", PKG), (True, "versionCode", vcode), (True, "versionName", vname)], [
        ("uses-sdk", [(True, "minSdkVersion", MIN_SDK), (True, "targetSdkVersion", TARGET_SDK)], []),
        ("uses-permission", [(True, "name", "android.permission.VIBRATE")], []),
        ("uses-permission", [(True, "name", "android.permission.WAKE_LOCK")], []),
        ("uses-permission", [(True, "name", "android.permission.INTERNET")], []),
        ("uses-permission", [(True, "name", "android.permission.REQUEST_INSTALL_PACKAGES")], []),
        ("uses-permission", [(True, "name", "android.permission.MANAGE_EXTERNAL_STORAGE")], []),
        ("uses-permission", [(True, "name", "android.permission.READ_EXTERNAL_STORAGE"), (True, "maxSdkVersion", 29)], []),
        ("uses-permission", [(True, "name", "android.permission.WRITE_EXTERNAL_STORAGE"), (True, "maxSdkVersion", 29)], []),
        ("application", [
            (True, "label", LABEL),
            (True, "icon", ("ref", 0x7f010000)),
            (True, "hasCode", True),
            (True, "debuggable", debuggable),
            (True, "isGame", True),
            (True, "supportsRtl", True),
            (True, "extractNativeLibs", True),
            (True, "requestLegacyExternalStorage", True),
            (True, "appCategory", 0),
        ], [
            ("activity", [
                (True, "name", "com.nfsps.online.launcher.MainActivity"),
                (True, "exported", True),
                (True, "screenOrientation", 6),
                (True, "configChanges", ("hex", CONFIG_CHANGES)),
            ], [
                ("intent-filter", [], [
                    ("action", [(True, "name", "android.intent.action.MAIN")], []),
                    ("category", [(True, "name", "android.intent.category.LAUNCHER")], []),
                ])
            ]),
            ("activity", [
                (True, "name", "com.nfsps.online.launcher.GameActivity"),
                (True, "exported", False),
                (True, "process", ":game"),
                (True, "screenOrientation", 6),
                (True, "configChanges", ("hex", CONFIG_CHANGES)),
            ], [
                ("meta-data", [(True, "name", "android.app.lib_name"), (True, "value", "nfsps_online")], []),
            ])
        ])
    ])


def walk_attrs(n):
    for a in n[1]:
        yield a
    for k in n[2]:
        yield from walk_attrs(k)


def axml(root):
    res_names = sorted({n for _, n, _ in walk_attrs(root) if n in ATTR_IDS}, key=lambda n: ATTR_IDS[n])
    strings = list(res_names)

    def s(x):
        if x not in strings:
            strings.append(x)
        return strings.index(x)

    s("android")
    s(ANDROID_NS)
    body = []

    def chunk(t, hsize, payload):
        return struct.pack("<HHI", t, hsize, 8 + len(payload)) + payload

    def node(n, line=[1]):
        tag, attrs, kids = n
        enc = []
        for is_ns, name, v in attrs:
            ns = s(ANDROID_NS) if is_ns else 0xffffffff
            if isinstance(v, bool):
                raw, dt, data = 0xffffffff, T_BOOL, 0xffffffff if v else 0
            elif isinstance(v, int):
                raw, dt, data = 0xffffffff, T_INT_DEC, v
            elif isinstance(v, tuple):
                raw, dt, data = 0xffffffff, T_REF if v[0] == "ref" else T_INT_HEX, v[1]
            else:
                raw, dt, data = s(v), T_STRING, s(v)
            enc.append((ATTR_IDS.get(name, 0xffffffff) if is_ns else 0xffffffff,
                        struct.pack("<IIIHBBI", ns, s(name), raw, 8, 0, dt, data)))
        enc.sort(key=lambda a: a[0])
        a = b"".join(e for _, e in enc)
        body.append(chunk(0x0102, 16, struct.pack("<II", line[0], 0xffffffff)
                          + struct.pack("<IIHHHHHH", 0xffffffff, s(tag), 20, 20, len(attrs), 0, 0, 0) + a))
        line[0] += 1
        for k in kids:
            node(k)
        body.append(chunk(0x0103, 16, struct.pack("<IIII", line[0], 0xffffffff, 0xffffffff, s(tag))))
        line[0] += 1

    ns = struct.pack("<IIII", 1, 0xffffffff, s("android"), s(ANDROID_NS))
    node(root)
    nodes = chunk(0x0100, 16, ns) + b"".join(body) + chunk(0x0101, 16, ns)
    offs, data = [], b""
    for x in strings:
        offs.append(len(data))
        u = x.encode("utf-16-le")
        data += struct.pack("<H", len(x)) + u + b"\0\0"
    data += b"\0" * (-len(data) % 4)
    hdr = struct.pack("<IIIII", len(strings), 0, 0, 28 + 4 * len(strings), 0)
    pool = chunk(0x0001, 28, hdr + b"".join(struct.pack("<I", o) for o in offs) + data)
    rmap = chunk(0x0180, 8, b"".join(struct.pack("<I", ATTR_IDS[n]) for n in res_names))
    return chunk(0x0003, 8, pool + rmap + nodes)


def der(tag, body):
    l = len(body)
    ln = bytes([l]) if l < 0x80 else (lambda b: bytes([0x80 | len(b)]) + b)(l.to_bytes((l.bit_length() + 7) // 8, "big"))
    return bytes([tag]) + ln + body


def der_int(v):
    return der(0x02, v.to_bytes(v.bit_length() // 8 + 1, "big"))


def der_seq(*xs):
    return der(0x30, b"".join(xs))


def der_oid(s):
    a = [int(x) for x in s.split(".")]
    out = bytes([a[0] * 40 + a[1]])
    for v in a[2:]:
        b = [v & 0x7f]
        v >>= 7
        while v:
            b.append(0x80 | (v & 0x7f))
            v >>= 7
        out += bytes(reversed(b))
    return der(0x06, out)


NULL = b"\x05\x00"
ALG_SHA256_RSA = der_seq(der_oid("1.2.840.113549.1.1.11"), NULL)


def spki(k):
    return der_seq(der_seq(der_oid("1.2.840.113549.1.1.1"), NULL), der(0x03, b"\0" + der_seq(der_int(k["n"]), der_int(k["e"]))))


def rsa_sign(k, msg):
    di = bytes.fromhex("3031300d060960864801650304020105000420") + hashlib.sha256(msg).digest()
    kl = (k["n"].bit_length() + 7) // 8
    em = b"\x00\x01" + b"\xff" * (kl - len(di) - 3) + b"\x00" + di
    return pow(int.from_bytes(em, "big"), k["d"], k["n"]).to_bytes(kl, "big")


def lp(b):
    return struct.pack("<I", len(b)) + b


def chunked_sha256(sections):
    digests = []
    for sec in sections:
        for i in range(0, len(sec), 1 << 20):
            c = sec[i:i + (1 << 20)]
            digests.append(hashlib.sha256(b"\xa5" + struct.pack("<I", len(c)) + c).digest())
    return hashlib.sha256(b"\x5a" + struct.pack("<I", len(digests)) + b"".join(digests)).digest()


def sign_v2(z, cd, eocd, k, crt):
    ALG = 0x0103
    digest = chunked_sha256([z, cd, eocd])
    signed = lp(lp(struct.pack("<I", ALG) + lp(digest))) + lp(lp(crt)) + lp(b"")
    signer = lp(signed) + lp(lp(struct.pack("<I", ALG) + lp(rsa_sign(k, signed)))) + lp(spki(k))
    value = lp(lp(signer))
    pair = struct.pack("<QI", 4 + len(value), 0x7109871a) + value
    size = len(pair) + 8 + 16
    block = struct.pack("<Q", size) + pair + struct.pack("<Q", size) + b"APK Sig Block 42"
    new_eocd = eocd[:16] + struct.pack("<I", len(z) + len(block)) + eocd[20:]
    return z + block + cd + new_eocd


def build_zip(entries):
    out, cd = bytearray(), bytearray()
    dos_time, dos_date = 0, (2026 - 1980) << 9 | 1 << 5 | 1
    for name, data, align in entries:
        nb = name.encode("utf-8")
        crc = zlib.crc32(data) & 0xffffffff
        if name.endswith((".so", ".spv", ".bin")):
            co = zlib.compressobj(9, zlib.DEFLATED, -zlib.MAX_WBITS)
            payload = co.compress(data) + co.flush()
            method, ver, extra = 8, 20, b""
        else:
            payload = data
            method, ver = 0, 10
            pad = -(len(out) + 30 + len(nb)) % align
            if 0 < pad < 4:
                pad += align
            extra = struct.pack("<HH", 0xD935, pad - 4) + b"\0" * (pad - 4) if pad else b""
        off = len(out)
        out += struct.pack("<IHHHHHIIIHH", 0x04034b50, ver, 0, method, dos_time, dos_date,
                           crc, len(payload), len(data), len(nb), len(extra)) + nb + extra + payload
        cd += struct.pack("<IHHHHHHIIIHHHHHII", 0x02014b50, ver, ver, 0, method, dos_time, dos_date,
                          crc, len(payload), len(data), len(nb), 0, 0, 0, 0, 0, off) + nb
    eocd = struct.pack("<IHHHHIIH", 0x06054b50, 0, 0, len(entries), len(entries), len(cd), len(out), 0)
    return bytes(out), bytes(cd), eocd


def make_adaptive_icon_xml():
    return ("adaptive-icon", [], [
        ("background", [(True, "drawable", ("ref", 0x7f020000))], []),
        ("foreground", [(True, "drawable", ("ref", 0x7f010001))], []),
    ])


def make_arsc(pkg_name, icon_png_path, icon_xml_path, icon_fg_path):
    """Minimal valid resources.arsc with API 26+ <adaptive-icon> (kills white circle border on MIUI/Pixel!)."""
    def str_pool(strings, utf8=True):
        enc_strs, offs, cur = [], [], 0
        for s in strings:
            offs.append(cur)
            b = s.encode("utf-8")
            item = bytes([len(s), len(b)]) + b + b"\x00"
            enc_strs.append(item)
            cur += len(item)
        data = b"".join(enc_strs)
        data += b"\x00" * ((-len(data)) % 4)
        strings_start = 28 + 4 * len(strings)
        hdr = struct.pack("<HHI", 0x0001, 28, strings_start + len(data)) + \
              struct.pack("<IIIII", len(strings), 0, 0x100, strings_start, 0)
        return hdr + b"".join(struct.pack("<I", o) for o in offs) + data

    # Global string pool: [0]=legacy png, [1]=adaptive xml, [2]=fg png
    global_pool = str_pool([icon_png_path, icon_xml_path, icon_fg_path])
    type_pool = str_pool(["mipmap", "color"])
    key_pool = str_pool(["ic_launcher", "ic_launcher_fg", "ic_bg"])

    def make_entry(key_idx, data_type, data_val):
        return struct.pack("<HHI", 8, 0, key_idx) + struct.pack("<HBBI", 8, 0, data_type, data_val)

    def make_type_chunk(type_id, sdk_ver, entry_slots):
        cfg = bytearray(48)
        struct.pack_into("<I", cfg, 0, 48)
        if sdk_ver:
            struct.pack_into("<H", cfg, 24, sdk_ver)
        offs, body = [], bytearray()
        for slot in entry_slots:
            if slot is None:
                offs.append(0xFFFFFFFF)
            else:
                offs.append(len(body))
                body += slot
        entries_start = 20 + len(cfg) + 4 * len(entry_slots)
        total = entries_start + len(body)
        hdr = struct.pack("<HHI", 0x0201, 20 + len(cfg), total) + \
              struct.pack("<BBHII", type_id, 0, 0, len(entry_slots), entries_start)
        return hdr + bytes(cfg) + b"".join(struct.pack("<I", o) for o in offs) + bytes(body)

    # Type 1: mipmap (entries: 0=ic_launcher, 1=ic_launcher_fg)
    spec_mipmap = struct.pack("<HHI", 0x0202, 16, 16 + 8) + struct.pack("<BBHI", 1, 0, 0, 2) + struct.pack("<II", 0, 0)
    type_mipmap_def = make_type_chunk(1, 0, [make_entry(0, 0x03, 0), make_entry(1, 0x03, 2)])
    type_mipmap_v26 = make_type_chunk(1, 26, [make_entry(0, 0x03, 1), None])

    # Type 2: color (entry: 0=ic_bg = #FF0C0E0C dark matte charcoal)
    spec_color = struct.pack("<HHI", 0x0202, 16, 16 + 4) + struct.pack("<BBHI", 2, 0, 0, 1) + struct.pack("<I", 0)
    type_color_def = make_type_chunk(2, 0, [make_entry(2, 0x1c, 0xFF0C0E0C)])

    pkg_name_u16 = (pkg_name.encode("utf-16le") + b"\x00" * 256)[:256]
    pkg_hdr_size = 288
    pkg_body = type_pool + key_pool + spec_mipmap + type_mipmap_def + type_mipmap_v26 + spec_color + type_color_def
    pkg_hdr = struct.pack("<HHI", 0x0200, pkg_hdr_size, pkg_hdr_size + len(pkg_body)) + \
              struct.pack("<I", 0x7f) + pkg_name_u16 + \
              struct.pack("<IIIII", pkg_hdr_size, 2, pkg_hdr_size + len(type_pool), 3, 0)
    pkg_chunk = pkg_hdr + pkg_body

    table_size = 12 + len(global_pool) + len(pkg_chunk)
    return struct.pack("<HHI", 0x0002, 12, table_size) + struct.pack("<I", 1) + global_pool + pkg_chunk


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--so", default=r"C:\Project\nfsps-android\out_ps_online\cmake_arm64_vk\libnfsps_online.stripped.so")
    ap.add_argument("--out", default=r"C:\Project\nfsps-android\dist\NFSPS-launcher-arm64.apk")
    ap.add_argument("--key", default=r"C:\Project\nfsps-android\dist\nfsps-signing.json")
    ap.add_argument("--version-code", type=int, default=137)
    ap.add_argument("--version-name", default="0.10.49-psvk-wave2-safe")
    ap.add_argument("--with-vvl", action="store_true")
    ap.add_argument("--debuggable", action="store_true")
    ap.add_argument("--game-pack", default="", help="Optional local game archive stored uncompressed at assets/game_pack.bin (< 4 GiB ZIP32 limit)")
    args = ap.parse_args()

    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    CLASSES_DIR.mkdir(parents=True)
    DEX_DIR.mkdir(parents=True)

    java_files = [str(p) for p in SRC_DIR.rglob("*.java")]
    subprocess.run([JAVAC, "--release", "11", "-cp", str(ANDROID_JAR), "-d", str(CLASSES_DIR)] + java_files, check=True)
    class_files = [str(p) for p in CLASSES_DIR.rglob("*.class")]
    subprocess.run([JAVA, "-cp", str(R8_JAR), "com.android.tools.r8.D8", "--min-api", str(MIN_SDK),
                    "--lib", str(ANDROID_JAR), "--output", str(DEX_DIR)] + class_files, check=True)
    dex_bytes = (DEX_DIR / "classes.dex").read_bytes()
    print(f"Compiled classes.dex ({len(dex_bytes):,} B)")

    kd = json.loads(Path(args.key).read_text(encoding="utf-8"))
    k = {a: int(v) for a, v in kd.items() if a != "cert"}
    crt = bytes.fromhex(kd["cert"])

    so_path = Path(args.so)
    # Guard against stale libnfsps_online.stripped.so: auto-strip from libnfsps_online.so when newer
    if so_path.name.endswith(".stripped.so"):
        raw_so = so_path.with_name(so_path.name[:-len(".stripped.so")] + ".so")
        if raw_so.exists() and (not so_path.exists() or raw_so.stat().st_mtime > so_path.stat().st_mtime):
            strip_exe = r"C:\Users\Andrew\AppData\Roaming\nx2android\toolchains\android-ndk-r27c\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe"
            print(f"Stripping updated {raw_so.name} -> {so_path.name} ...")
            subprocess.run([strip_exe, "--strip-unneeded", str(raw_so), "-o", str(so_path)], check=True)
            print(f"Stripped: {raw_so.stat().st_size:,} B -> {so_path.stat().st_size:,} B")

    icon_path = ROOT / "res" / "ic_launcher.png"
    icon_fg_path = ROOT / "res" / "ic_launcher_fg.png"
    entries = [
        ("AndroidManifest.xml", axml(make_manifest(args.version_code, args.version_name, debuggable=args.debuggable)), 4),
        ("classes.dex", dex_bytes, 4),
        ("lib/arm64-v8a/libnfsps_online.so", so_path.read_bytes(), 16384),
    ]
    if icon_path.exists() and icon_fg_path.exists():
        icon_png = "res/mipmap/ic_launcher.png"
        icon_xml = "res/mipmap-anydpi-v26/ic_launcher.xml"
        icon_fg  = "res/mipmap/ic_launcher_fg.png"
        entries.append(("resources.arsc", make_arsc(PKG, icon_png, icon_xml, icon_fg), 4))
        entries.append((icon_png, icon_path.read_bytes(), 4))
        entries.append((icon_fg,  icon_fg_path.read_bytes(), 4))
        entries.append((icon_xml, axml(make_adaptive_icon_xml()), 4))
        print(f"Bundled adaptive PC icon: {icon_path.stat().st_size:,} B + fg {icon_fg_path.stat().st_size:,} B")
    if args.with_vvl:
        vvl_so = Path(r"C:\Users\Andrew\AppData\Roaming\nx2android\toolchains\vvl\android-binaries-1.4.370.0\arm64-v8a\libVkLayer_khronos_validation.so")
        entries.append(("lib/arm64-v8a/libVkLayer_khronos_validation.so", vvl_so.read_bytes(), 16384))
        print(f"Bundled VVL: {vvl_so.stat().st_size:,} B")
    archive_so = Path(r"C:\Project\nfsps-android\out_archive_arm64\libnfsps_archive.so")
    if archive_so.exists():
        entries.append(("lib/arm64-v8a/libnfsps_archive.so", archive_so.read_bytes(), 16384))
        print(f"Bundled libnfsps_archive.so: {archive_so.stat().st_size:,} B")
    for eso in sorted(Path(r"C:\Project\nfsps-android\work\nfshpr_drv").glob("*.so")):
        entries.append((f"lib/arm64-v8a/{eso.name}", eso.read_bytes(), 16384))
    assets_dir = Path(r"C:\Project\nfsps-android\ps_vk\generated\assets")
    for fp in sorted(assets_dir.rglob("*")):
        if fp.is_file():
            rel = fp.relative_to(assets_dir).as_posix()
            entries.append((f"assets/{rel}", fp.read_bytes(), 4))
    launcher_assets_dir = ROOT / "assets"
    if launcher_assets_dir.exists():
        for fp in sorted(launcher_assets_dir.rglob("*")):
            if fp.is_file():
                rel = fp.relative_to(launcher_assets_dir).as_posix()
                entries.append((f"assets/{rel}", fp.read_bytes(), 4))
    if args.game_pack:
        gp = Path(args.game_pack)
        if not gp.exists():
            raise FileNotFoundError(f"--game-pack not found: {gp}")
        est_total = sum(len(d) for _, d, _ in entries) + gp.stat().st_size
        if est_total >= 0xF8000000:
            raise ValueError(f"APK would exceed safe 32-bit ZIP limit ({est_total:,} B >= 3.875 GiB); compress pack smaller with zstd/LZMA2 or remove --with-vvl")
        entries.append(("assets/game_pack.bin", gp.read_bytes(), 4))
        print(f"Bundled game_pack.bin: {gp.stat().st_size:,} B (STORE)")

    z, cd, eocd = build_zip(entries)
    apk = sign_v2(z, cd, eocd, k, crt)
    Path(args.out).write_bytes(apk)
    print(f"Built {args.out}: {len(apk):,} bytes (dex={len(dex_bytes):,}B), signer SHA-256 {hashlib.sha256(crt).hexdigest()[:16]}...")


if __name__ == "__main__":
    main()
