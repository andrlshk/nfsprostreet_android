import re
txt = open(r"C:\Project\nfsps-android\gen_abk\recomp_part.c").read()
entries = re.findall(r"\{\s*(0x[0-9A-Fa-f]{8}u),\s*(sub_[0-9A-F]{8})\s*\}", txt)
with open(r"C:\Project\nfsps-android\src_runtime\abk_dispatch.c", "w", newline="\n") as f:
    f.write('#include "recomp_types.h"\n\n')
    for _, sym in entries:
        f.write(f"extern void {sym}(void);\n")
    f.write("\nconst recomp_dispatch_entry_t abk_recomp_dispatch_table[] = {\n")
    for va, sym in entries:
        f.write(f"    {{ {va}, {sym} }},\n")
    f.write("};\n\n")
    f.write(f"const uint32_t abk_recomp_dispatch_count = {len(entries)};\n")
print(f"Wrote abk_dispatch.c ({len(entries)} entries)")
