"""List where the program holds the tables that the decompilation makes from the image: port/data/image_tables.tsv.

usage: image_places.py DECOMP        (a maintainer's tool: it reads the decomp's build folder)

The decomp writes these as C from the user's image (build/gen); the port must not carry them, so its copies of the
modules find them in the program image, in place. Rows: header that defines it (- for a module of its own), type,
name, address. No data is written, only names and addresses.
"""
import re
import sys
from pathlib import Path

decomp = Path(sys.argv[1])
sys.dont_write_bytecode = True      # the decomp is read only
sys.path.insert(0, str(decomp / "tools"))
import match  # noqa: E402
import partgen  # noqa: E402

rows = []
partgen.IMAGE = (decomp / "build/orig/main_m.bin").read_bytes()
tables = {(t.chr, t.name): (a, t.type) for a, t in partgen.Parts().tables.items()}
for h in sorted((decomp / "build/gen/part").glob("*.h")):
    chr_ = h.stem.split("_")[0]
    for kind, name in re.findall(r"^static (\w+) (\w+)\[", h.read_text(), re.M):
        a, t = tables[chr_, name]
        assert t == kind, (h, name, t, kind)
        rows.append((f"part/{h.name}", kind, name, a))
word = lambda a: partgen.word(a)  # noqa: E731
at = 0x0C1CC360
for n in range(1, 4):
    assert word(at) == at + 12
    rows.append(("stg21_hit.h", "void *", f"stg21_hit{n}", at))
    if n < 3:
        at = word(at + 8)
        while word(at) != at + 12:
            at += 4
known = {n for (n, _) in match.read_symbols()}
seen = set()
for m in re.finditer(r"^\s+_(\w+)\s+([0-9A-F]{8})\s", (decomp / "build/doa2.map").read_text(errors="replace"), re.M):
    seen.add(m[1])
defs = {}
for f in sorted((decomp / "build/gen").glob("*.c")):
    for name in re.findall(r"^(?!static|typedef|extern)[A-Za-z_][\w ]*[ *](\w+)(?:\[[^=]*\])? = ", f.read_text(), re.M):
        defs[name] = f.name
text = (decomp / "build/doa2.map").read_text(errors="replace")
for name in sorted(defs):
    if name in known:
        continue
    m = re.search(r"\b_%s\s+(?:H')?([0-9A-F]{8})\b" % name, text) or re.search(r"\b_%s\s*\n\s+(?:H')?([0-9A-F]{8})" % name, text)
    if m is None:
        sys.exit(f"{name} is not in the map")
    rows.append(("-", defs[name], name, int(m[1], 16)))
out = Path(__file__).resolve().parent.parent / "data" / "image_tables.tsv"
out.write_text("# header\ttype\tname\taddress: written by port/tools/image_places.py\n"
               + "".join("%s\t%s\t%s\t%08X\n" % r for r in rows), newline="\n")
print(len(rows), "tables")
