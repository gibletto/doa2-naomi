"""Write the collision maps that are in the program as C, from the program: build/gen/stg21_hit.h.

usage: hitgen.py [OUTDIR]        (build/gen unless given; reads build/orig/main_m.bin)

A stage's floor and walls are in its sNN_dat.bin, but those of stage 21's three lower parts lie in the
program (0C1CC360-0C1DBB3C), among src/hitmap.c's own data, which includes this file. They were made by a
tool of Tecmo's. Each map is three addresses, then what they point to: the floor's cells, the walls' points
and the walls. Everything is decoded: a kind, a coordinate or an angle that isn't what such a map holds
stops the tool with its address, and nothing is written.
"""
import math
import struct
import sys
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import program  # noqa: E402

START, END = 0x0C1CC360, 0x0C1DBB3C
# each map's name, its corners each way and its walls: the numbers src/hitmap.c sets for it
MAPS = (("stg21", 1, 107, 83, 31), ("stg21", 2, 157, 62, 75), ("stg21", 3, 192, 61, 68))
FLOORS = {0, 4, 8}                      # a cell's kind: two floors, and 8 (HIT_OUT) behind a wall
WALLS = {9: "9", 10: "10", 11: "11", 12: "12", 14: "14", 0xFE: "HIT_NONE"}
ACROSS = 12                             # cells to a line

HEAD = """/* The floors and walls of stage 21's lower parts: made by tools/hitgen.py from the program, for hitmap.c.
   A cell is its kind (the first digit) and how high its corner is, in HIT_UNIT; they go by z, then by x.
   A point is { x, z }, and a wall { from, to, ang, kind }. */
"""


def fail(a, why):
    sys.exit(f"hitgen.py: {a:08X}: {why}")


def read(image, form, a):
    return struct.unpack_from("<" + form, image, a - program.BASE)


def number(a, v):
    """A coordinate as the shortest number the compiler, which rounds toward zero, makes it of. They are
    millimetres but for the last place or two, from Tecmo's tool."""
    if abs(v) > 1000 or abs(v * 1000 - round(v * 1000)) > 0.01:
        fail(a, f"{v!r} is no whole number of millimetres")
    up = struct.unpack("<f", struct.pack("<I", struct.unpack("<I", struct.pack("<f", abs(v)))[0] + 1))[0]
    for digits in range(3, 12):
        n = math.ceil(Fraction(abs(v)) * 10 ** digits)
        if Fraction(n, 10 ** digits) < Fraction(up):
            return ("-" if v < 0 else "") + f"{n // 10 ** digits}.{n % 10 ** digits:0{digits}d}F"
    fail(a, f"can't write {v!r}")


def decode(image, a, nx, nz, walls):
    """(cells, points, lines, the address after them) of the map at a."""
    cell, point, line = read(image, "3I", a)
    if cell != a + 12 or point != (cell + nx * nz * 2 + 3 & ~3) or line <= point or (line - point) % 8:
        fail(a, "its lists don't follow one another")
    cells = read(image, f"{nx * nz}H", cell)
    if any(image[cell + nx * nz * 2 - program.BASE:point - program.BASE]):
        fail(point - 2, "something between the cells and the points")
    for i, c in enumerate(cells):
        if c >> 12 not in FLOORS:
            fail(cell + i * 2, f"a cell of kind {c >> 12}")
    points = [read(image, "2f", p) for p in range(point, line, 8)]
    lines = [read(image, "3H2B", p) for p in range(line, line + walls * 8, 8)]
    for i, (n0, n1, ang, kind, pad) in enumerate(lines):
        p = line + i * 8
        if max(n0, n1) >= len(points) or n0 == n1 or kind not in WALLS or pad:
            fail(p, "no wall")
        (x0, z0), (x1, z1) = points[n0], points[n1]
        off = (ang - math.atan2(x1 - x0, z1 - z0) * 32768 / math.pi) % 0x8000 - 0x4000
        if abs(off) > 0x20:             # it faces to one side of its line or the other
            fail(p + 4, f"a wall that faces {ang:04X}, not across its line")
    return cells, [[number(point + i * 8 + k * 4, v) for k, v in enumerate(p)] for i, p in enumerate(points)], lines, line + walls * 8


def rows(items):
    return [f"\t{t}," for t in items[:-1]] + [f"\t{items[-1]}", "} ;"]


def write(name, no, nx, nz, cells, points, lines):
    c, p, w = (f"{name}_{k}{no}" for k in ("cell", "point", "line"))
    out = [f"static Uint16 {c}[{nx} * {nz}] ;", f"static HIT_POINT {p}[{len(points)}] ;", f"static HIT_LINE {w}[{len(lines)}] ;",
           f"static void *{name}_hit{no}[3] = {{ {c}, {p}, {w} }} ;", "", f"static Uint16 {c}[{nx} * {nz}] = {{"]
    text = []
    for x in range(nx):
        row = [f"0x{v:04X}" for v in cells[x * nz:(x + 1) * nz]]
        text += [", ".join(row[i:i + ACROSS]) for i in range(0, nz, ACROSS)]
        text[-(-(-nz // ACROSS))] = f"/* {x} */ " + text[-(-(-nz // ACROSS))]
    out += rows(text) + ["", f"static HIT_POINT {p}[{len(points)}] = {{"] + rows([f"{{ {x}, {z} }}" for x, z in points])
    out += ["", f"static HIT_LINE {w}[{len(lines)}] = {{"]
    return out + rows([f"{{ {a}, {b}, 0x{ang:04X}, {WALLS[kind]} }}" for a, b, ang, kind, _ in lines]) + [""]


def main():
    if len(sys.argv) > 2 or sys.argv[1:2] and sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out = Path(sys.argv[1]) if sys.argv[1:] else program.ROOT / "build" / "gen"
    image = program.IMAGE.read_bytes()
    at, text = START, [HEAD]
    for name, no, nx, nz, walls in MAPS:
        cells, points, lines, at = decode(image, at, nx, nz, walls)
        text += write(name, no, nx, nz, cells, points, lines)
    if at != END:
        fail(at, f"the maps end here, not at {END:08X}")
    out.mkdir(parents=True, exist_ok=True)
    path = out / "stg21_hit.h"
    path.write_text("\n".join(text), newline="\n")
    print(f"{path}: {len(MAPS)} maps")


if __name__ == "__main__":
    main()
