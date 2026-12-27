"""Write the meshes of the characters' moving parts as C, from the program: build/gen/part/*.h.

usage: partgen.py [OUTDIR]        (build/gen/part unless given; reads build/orig/main_m.bin)

Each character has a file of tables, src/part_NAME.c (0C1E9138-0C202DC8), of its models and of what swings
about on it (include/plsway.h). People wrote the settings, but the vertices, where they go in the models, the
triangles and the wings' beat are a tool's: this writes those, a header for each run of them, which the
character's file includes at its place. It follows the tables from model_part_tbl, and names each by whose it
is: cN the costume, then the bone and the kind of part, as c0_waist_rope0_vtx. Everything is decoded: what
isn't such a table stops the tool with its address, and nothing is written.
"""
import re
import struct
import sys
from collections import namedtuple
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import program  # noqa: E402

START, END = 0x0C1E9138, 0x0C202DC8
TBL, TBL_END = 0x0C1E90DC, 0x0C1E9128           # model_part_tbl
BONE = ("chest head waist foot forearm hand thigh shin arm foot2 forearm2 hand2 thigh2 shin2 arm2 hang").split()
MORE = 1                                        # in a place in a model: another follows for the same vertex
LIST, MOVE, SWAP, SHINE = 0xFFFF0000, 0xFFFF2000, 0xFFFF3000, 0xFFFF4000        # a part list's words (pldraw.h)
SP = {4: ("fit", "FIT_DATA", 0x18), 6: ("lid", "LID_DATA", 0x38), 7: ("trail", "Uint16", 2),
      8: ("hold", "HOLD_DATA", 0x1C), 9: ("demo", "DEMO_DATA", 0x34)}
FORM = {"VECTOR": "3f", "Sint32": "i", "SWAY_SAME": "2if", "SWAY_TRI": "3H", "SWAY_VTX": "2H3f", "ANG3": "3H"}
# tables that nothing points to: their character's, type, rows and name
LOOSE = {0x0C1E9EAC: ("ayane", "SWAY_HIT", 2, "c1_forearm_hit"), 0x0C1E9EE4: ("ayane", "SWAY_HIT", 2, "c1_forearm2_hit"),
         0x0C1F4D08: ("kasumi", "Sint32", 1, "c0_no_same"), 0x0C1F8B08: ("kasumi", "VECTOR", 9, "c4_waist_old_pos"),
         0x0C20217C: ("zack", "SWAY_HIT", 1, "c1_old_hit"), 0x0C202198: ("zack", "Uint16", 1, "c1_old_obj"),
         0x0C20219C: ("zack", "ROPE_DATA", 1, "c1_old_rope")}
TINA_SAME = 0x0C1FE4EC, 0xF4                    # a sphere's list after each lock of Tina's hair, not used

Table = namedtuple("Table", "chr type n size name mesh")
IMAGE = b""


def fail(a, why):
    sys.exit(f"partgen.py: {a:08X}: {why}; nothing written")


def read(form, a):
    return struct.unpack_from("<" + form, IMAGE, a - program.BASE)


def word(a):
    return read("I", a)[0]


def truncated(x):
    """The bits of the float a decimal gives, rounded toward zero."""
    sign, x, e = 0x80000000 if x < 0 else 0, abs(x), 0
    if not x:
        return 0
    while x >= 2:
        x, e = x / 2, e + 1
    while x < 1:
        x, e = x * 2, e - 1
    return sign | (e + 127) << 23 | int((x - 1) * (1 << 23))


def number(a):
    """The shortest decimal that SHC truncates to the float at a."""
    bits, f = word(a), read("f", a)[0]
    if bits & 0x7FFFFFFF == 0:
        return "-0.0F" if bits else "0.0F"
    if f != f or not 1e-7 < abs(f) < 1000:
        fail(a, "not a number of a moving part")
    if bits == truncated(Fraction("999.999")):
        return "VTX_END"
    if bits == truncated(Fraction("99.9999")):
        return "POS_NEXT_BONE"
    for places in range(1, 13):
        scale = 10 ** places
        n = int(abs(Fraction(f)) * scale)
        for m in (n, n + 1):
            if truncated(Fraction(m, scale)) == bits & 0x7FFFFFFF:
                return f"{'-' if f < 0 else ''}{m // scale}.{m % scale:0{places}d}F"
    fail(a, "no decimal gives this float")


def count(a, size, end):
    """How many rows of a list there are, with the last, which end(row's address) knows."""
    n = 0
    while not end(a + n * size):
        n += 1
        if a + n * size >= END:
            fail(a, "a list without an end")
    return n + 1


class Parts:
    """Every table of the characters' files: {address: Table}."""

    def __init__(self):
        self.tables = {}
        names = program.read_symbols()
        for t in range(TBL, TBL_END, 4):
            if word(t):
                self.chr = names[word(t)].removeprefix("part_")
                self.character(word(t))
        for a, (self.chr, kind, n, name) in LOOSE.items():
            size = dict(SWAY_HIT=28, ROPE_DATA=0x60, Uint16=2, Sint32=4, VECTOR=12)[kind]
            self.add(a, kind, n, size, name, kind in ("Sint32", "VECTOR"))
        self.chr = "tina"
        for i in range(18):
            self.same(TINA_SAME[0] + i * TINA_SAME[1], f"c0_{self.tables[TINA_SAME[0] + i * TINA_SAME[1] - 0x40].name[3:-4]}")
        self.fit()

    def add(self, a, kind, n, size, name, mesh=False):
        """A table, by the first name it gets; False if it is known, or not there."""
        if not a:
            return False
        if a in self.tables:
            if self.tables[a][1:3] != (kind, n):
                fail(a, f"{self.tables[a]} is {n} of {kind} too")
            return False
        if not START <= a < END:
            fail(a, f"{name} is not among the parts")
        self.tables[a] = Table(self.chr, kind, n, n * size, name, mesh)
        return True

    def fit(self):
        """The tables fill the range, each after the one before."""
        at, order = START, sorted(self.tables)
        for a, after in zip(order, [*order[1:], END]):
            t = self.tables[a]
            if t.name.endswith("_pofs") and a + t.size > after:   # it goes by how many are to be read; the list is shorter
                t = self.tables[a] = t._replace(n=(after - a) // 4, size=after - a)
            if a - at not in (0, 1, 2, 3) or any(IMAGE[at - program.BASE:a - program.BASE]):
                fail(at, f"{a - at:#x} bytes between {at:08X} and {t.name}")
            at = a + t.size
        if at != END:
            fail(at, "the tables don't end where they should")

    def character(self, tbl):
        n = count(tbl, 4, lambda a: not word(a))
        self.add(tbl, "Uint32 *", n, 4, f"part_{self.chr}")
        for i in range(n - 1):
            self.costume(word(tbl + i * 4), f"c{i}")

    def costume(self, a, cos):
        top = a
        while word(a):
            kind, at = word(a), word(a + 4)
            a += 8
            if kind == MOVE:
                self.moving(at, cos)
            elif kind == SWAP:
                n = 5 + 2 * read("B", at + 4)[0]
                self.add(at, "TEX_SWAP", n, 1, f"{cos}_swap")
            elif kind == SHINE:
                self.add(at, "SHINE_TBL", 1, 28, f"{cos}_shine")
            else:                       # a list of models alone
                a -= 4
                self.add(kind, "Uint8", count(kind, 1, lambda p: read("B", p)[0] == 0xFF), 1, f"{cos}_model")
        self.add(top, "Uint32", (a - top) // 4 + 1, 4, f"{cos}_part")

    def moving(self, top, cos):
        """A list of SWAY_LIST and what it has."""
        a, kind, num = top, None, {}
        while read("B", a)[0] != 0xFF:
            k, at = read("B", a)[0], word(a + 4)
            kind = kind if k == 0xFE else k
            a += 8
            if at == 0xFFFFFFFF:
                continue
            bone = read("B", at + (0 if kind in (4, 6) else 4 if kind == 8 else 1))[0]
            what = {0: "hang", 1: "rope", 2: "cloth", 5: "wing", 0xFC: "still", 0xFD: "ball"}.get(kind) or SP[kind][0]
            stem = f"{cos}_{BONE[bone]}_{what}" if kind in (0, 1, 2) else f"{cos}_{what}"
            if at in self.tables:
                continue
            num[stem] = num.get(stem, -1) + 1
            name = f"{stem}{num[stem]}" if kind in (0, 1, 2, 8, 9) else stem
            if kind == 0:
                self.add(at, "HANG_DATA", 1, 0x30, name)
            elif kind == 1:
                self.rope(at, name)
            elif kind == 2:
                self.cloth(at, name)
            elif kind == 5:
                self.wing(at, name)
            elif kind == 0xFC:
                self.add(at, "SWAY_VTX", count(at, 16, lambda p: read("H", p)[0] == 0xFFFF), 16, name, True)
            elif kind == 0xFD:
                self.add(at, "SWAY_SPHERE", count(at, 20, lambda p: read("H", p)[0] == 0xFFFF), 20, name)
            else:
                self.add(at, SP[kind][1], 1, SP[kind][2], name)
        self.add(top, "SWAY_LIST", (a - top) // 8 + 1, 8, f"{cos}_sway")

    def hit(self, a, name):
        if a:
            self.add(a, "SWAY_HIT", count(a, 28, lambda p: read("B", p + 1)[0] == 0xFF), 28, name + "_hit")

    def places(self, a, n, name):
        """n vertices' places in a model: each one, or some with MORE and the last, or LIST_END."""
        if not a:
            return
        p = a
        for _ in range(n):
            while word(p) != 0xFFFFFFFF and word(p) & MORE:
                p += 4
            p += 4
        self.add(a, "Sint32", (p - a) // 4, 4, name, True)

    def same(self, a, name):
        if a:
            self.add(a, "SWAY_SAME", count(a, 12, lambda p: word(p) == 0xFFFFFFFF), 12, name + "_same", True)

    def normals(self, norm, tri, same, name):
        if norm:
            self.add(norm, "Sint32", count(norm, 4, lambda p: word(p) == 0xFFFFFFFF), 4, name + "_norm", True)
        if tri:
            self.add(tri, "SWAY_TRI", count(tri, 6, lambda p: read("H", p)[0] == 0xFFFF), 6, name + "_tri", True)
        if same:
            self.add(same, "Sint32", count(same, 4, lambda p: word(p) == 0xFFFFFFFF), 4, name + "_nsame", True)

    def rope(self, a, name):
        if not self.add(a, "ROPE_DATA", 1, 0x60, name):
            return
        num = read("B", a)[0]
        hit, obj, vtx, ofs, same, *norm = read("8I", a + 0x40)
        self.hit(hit, name)
        if obj:
            skin = read("H", obj)[0] >= 0xFFFE
            self.add(obj, "Uint16", 2 if skin else num, 2, name + "_obj")
        if num and vtx and vtx not in self.tables:
            n = 0
            for _ in range(num):
                n += count(vtx + n * 12, 12, lambda p: word(p) == truncated(Fraction("999.999")))
            self.add(vtx, "VECTOR", n, 12, name + "_vtx", True)
            self.places(ofs, n - num, name + "_ofs")
        self.same(same, name)
        self.normals(*norm, name)

    def cloth(self, a, name):
        if not self.add(a, "CLOTH_DATA", 1, 0xFC, name):
            return
        col, row, _, flag = read("4B", a + 4)
        pos, ofs, hit, *norm, pos_ofs = read("7I", a + 0xE0)
        self.add(pos, "VECTOR", col + (flag & 1), 12, name + "_pos", True)
        self.places(ofs, col * row, name + "_ofs")
        self.hit(hit, name)
        self.normals(*norm, name)
        self.places(pos_ofs, col, name + "_pofs")

    def wing(self, a, name):
        self.add(a, "WING_DATA", 1, 0x1C, name)
        num, rest, *key, obj, pos = read("H2x6I", a)
        self.add(rest, "ANG3", 3, 6, name + "_rest", True)
        for i, k in enumerate(key):
            self.add(k, "ANG3", num, 6, f"{name}_key{i}", True)
        self.add(obj, "Uint16", 6, 2, name + "_obj")
        self.add(pos, "VECTOR", 3, 12, name + "_pos")

    def runs(self):
        """The headers: (name, the addresses of its tables)."""
        out, last = [], False
        for a in sorted(self.tables):
            t = self.tables[a]
            if t.mesh and last:
                out[-1][1].append(a)
            elif t.mesh:
                stem = f"{t.chr}_{t.name}"
                out.append((stem if t.type == "Uint16" else re.sub(r"_(vtx|pos|pofs|ofs|same|norm|nsame|rest)$", "", stem), [a]))
            last = t.mesh
        names = [n for n, _ in out]
        return [(f"{n}_{names[:i].count(n) + 1}" if names[:i].count(n) else n, run) for i, (n, run) in enumerate(out)]


def value(a, form):
    if form == "f":
        return number(a)
    v = read(form, a)[0]
    if form == "i":
        if v != -1 and not 0 <= v < 0x20000:
            fail(a, f"{v} is no place in a model")
        return "LIST_END" if v == -1 else str(v)
    return str(v)


def rows(a, t):
    """A table's rows, as C."""
    form = FORM[t.type]
    fields = "".join(c * int(n or 1) for n, c in re.findall(r"(\d*)(\w)", form))
    size = struct.calcsize("<" + form)
    if len(fields) == 1:
        v = [value(a + 4 * i, form) for i in range(t.n)]
        return [", ".join(v[i:i + 16]) for i in range(0, t.n, 16)]
    out = []
    for p in range(a, a + t.n * size, size):
        at, row = p, []
        for c in fields:
            n = struct.calcsize(c)
            row.append(f"0x{read('H', at)[0]:04X}" if t.type == "ANG3" or c == "H" and read("H", at)[0] == 0xFFFF else value(at, c))
            at += n
        out.append("{ " + ", ".join(row) + " }")
    return out


def table(a, t):
    r = rows(a, t)
    return [f"static {t.type} {t.name}[] = {{", *(f"\t{x}," for x in r[:-1]), f"\t{r[-1]}", "} ;", ""]


def load():
    global IMAGE
    IMAGE = program.IMAGE.read_bytes()
    return Parts()


def main():
    if len(sys.argv) > 2 or sys.argv[1:2] and sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out = Path(sys.argv[1]) if sys.argv[1:] else program.ROOT / "build" / "gen" / "part"
    parts = load()
    files = {}
    for name, run in parts.runs():
        head = f"/* A mesh of part_{parts.tables[run[0]].chr}.c's: made by tools/partgen.py from the program. */"
        files[name + ".h"] = "\n".join([head, *(x for a in run for x in table(a, parts.tables[a]))])
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob("*.h"):
        if f.name not in files:
            f.unlink()
    for name, text in files.items():
        (out / name).write_text(text, newline="\n")
    print(f"{out}: {len(files)} headers")


if __name__ == "__main__":
    main()
