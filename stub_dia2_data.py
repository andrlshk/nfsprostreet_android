import re

p = r"C:\Project\nfsps-android\gen_dia2\recomp_0011.c"
s = open(p).read()
for name in ("sub_01C54000", "sub_01DC2000", "sub_01DC0000", "sub_01DC4000"):
    m = re.search(rf"^void {name}\(void\)\s*\{{", s, re.M)
    if not m:
        continue
    depth = 0
    i = m.end() - 1
    while i < len(s):
        if s[i] == "{":
            depth += 1
        elif s[i] == "}":
            depth -= 1
            if depth == 0:
                s = s[: m.start()] + f'void {name}(void) {{ fprintf(stderr, "data-page stub {name}\\n"); }}' + s[i + 1 :]
                break
        i += 1
open(p, "w", newline="\n").write(s)
print("New size of recomp_0011.c:", len(s), "B")
