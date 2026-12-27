"""Write the camera's data as C, from the program: build/gen/camera_data.c and its options, and camera_place.c.

usage: camgen.py [OUTDIR]        (build/gen unless given; reads build/orig/main_m.bin)

The camera's clips, their tracks and the scenes (0C1715F4-0C1C0C48) were written by a tool of Tecmo's,
not by hand. This decodes them into the types of include/camera.h and include/camera_data.h: an object
for each list, the five tables of cam_clip and the scenes of camera_scene. The lists lie in groups, one
for each scene, then for each way of coming in, then for each move of each character; they are named by the group's
user (scene03_clip0, appear_zack_DB_look1, zack_7E_pos2), or by the number of its first clip where nothing asks
for it (unused0362_clip0). Everything is decoded: a word with no meaning here stops the tool with
its address, and nothing is written. The tables that say who asks for a clip are read for the names only.

The places that throws and the like leave the two players in (0C1C70F8-0C1C9FF8, cam_place and lie_place) go into
camera_place.c: a tool printed them too, to four decimals, but as text that Tecmo's compiler read, so its
floats are rounded toward zero and it has the usual options.
"""
import re
import struct
import sys
from collections import defaultdict
from fractions import Fraction
from itertools import groupby
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import program  # noqa: E402

START = 0x0C1715F4                      # the first clip
CAM_CLIP = 0x0C1C0B0C                   # the five tables' counts and addresses
CAM_SCENE, SCENE_MAX = 0x0C1C0B34, 69
ASK_ALL = (0x0C1C1B48, 0x0C1C0C48)      # moves of anyone, and by character: CAM_ASK, CAM_ASK_HIT
ASK_CHR, ASK_HIT = (0x0C1C6FD8, 0x0C1C7098), 0x0C1C7038
APPEAR_CLIP = 0x0C1CA408
TABLES = ("clip", "look", "pos", "roll", "fov")
CK_CLIP = 23
PLACE_NONE, PLACE_LIE, CAM_PLACE, PLACE_MAX = 0x0C1C70F8, 0x0C1C7118, 0x0C1C9F98, 24

KINDS = ("CK_FIGHT CK_SIDE CK_STAY CK_PL_FLOOR CK_PL_HEAD CK_PL_CHEST CK_PL_UP CK_PL_WATCH CK_PLACE CK_TURN "
         "CK_NEAR CK_OPP CK_EDGE CK_ROUND CK_HIT CK_REPLAY CK_WIN CK_WIN_VIEW CK_WIN_KEY CK_LOSER CK_SCRIPT "
         "CK_CLIP CK_PATH").split()
EASE = ("TE_EVEN", "TE_IN", "TE_OUT")
TRACK = ("CT_LOOK", "CT_POS", "CT_ROLL", "CT_FOV")
FLIP = ("CF_OFF", "CF_ON", "CF_SIDE", "CF_SIDE_NOT", "CF_FOOT", "CF_WALL", "CF_NOT")
JUMP = {0: "CJ_FOOT", 1: "CJ_WALL", 2: "CJ_SIDE", 4: "CJ_SIDE_FOOT", 5: "CJ_OPEN"}
PLACE = ("CP_1P", "CP_2P", "CP_PL", "CP_OPP", "CP_PL_WALL", "CP_OPP_WALL", "CP_PL_FRONT")
WHO = ("CW_1P", "CW_2P", "CW_PL", "CW_OPP")
KEEP = ("CLIP_FLOOR", "CLIP_WALL")
BONE = {1: "BONE_HEAD", 2: "BONE_WAIST", 3: "BONE_SHIN", 7: "BONE_FOOT", 9: "BONE_SHIN2", 13: "BONE_FOOT2"}

# each instruction: its name, type and fields. n a count, a an angle, f a float, v three of them, c a clip
# or -1, t a track of the kind before it; a tuple or dict, the names of its values
CLIP = {0: ("CO_ORIGIN", "CLIP_OP", ()), 1: ("CO_PLACE", "CLIP_AT", ("v", "a")),
        2: ("CO_TURN", "CLIP_PLACE", ("v", "a", "v")), 3: ("CO_TURN_AT", "CLIP_PLACE", ("v", "a", "v")),
        4: ("CO_PL", "CLIP_ARG1", (PLACE,)), 5: ("CO_FLIP", "CLIP_ARG1", (FLIP,)),
        6: ("CO_WHO", "CLIP_ARG1", (WHO,)), 8: ("CO_CUT", "CLIP_ARG1", ("n",)),
        9: ("CO_KEEP", "CLIP_ARG2", ((KEEP, "n"),)), 10: ("CO_JUMP", "CLIP_ARG1", ("c",)),
        11: ("CO_JUMP_IF", "CLIP_ARG2", ((JUMP, "c"),)), 12: ("CO_TRACK", "CLIP_TRACK", (TRACK, "t")),
        14: ("CO_WAIT", "CLIP_ARG1", ("n",)), 15: ("CO_END", "CLIP_OP", ())}
POINT = {1: ("TO_STILL", "TRACK_STILL", ("v",)), 2: ("TO_LINE", "TRACK_LINE", ("n", EASE, "v", "v")),
         3: ("TO_CURVE", "TRACK_CURVE", ("n", EASE, "v", "v", "v", "v")),
         4: ("TO_BONE", "TRACK_BONE", ("n", WHO, BONE)), 5: ("TO_LINE_ON", "TRACK_LINE_ON", ("n", EASE, "v")),
         6: ("TO_CURVE_ON", "TRACK_CURVE_ON", ("n", EASE, "v", "v")),
         8: ("TO_WAIT", "CLIP_ARG1", ("n",)), 9: ("TO_END", "CLIP_OP", ())}
VALUE = {1: ("TO_STILL", "TRACK_STILL_VAL", ("f",)), 2: ("TO_LINE", "TRACK_LINE_VAL", ("n", EASE, "f", "f")),
         3: ("TO_CURVE", "TRACK_CURVE_VAL", ("n", EASE, "f", "f", "f", "f")),
         5: ("TO_LINE_ON", "TRACK_LINE_ON_VAL", ("n", EASE, "f")),
         8: ("TO_WAIT", "CLIP_ARG1", ("n",)), 9: ("TO_END", "CLIP_OP", ())}
# the letter each type has in the names of the lists' own types
LETTER = {"CLIP_OP": "O", "CLIP_ARG1": "A", "CLIP_ARG2": "B", "CLIP_AT": "P", "CLIP_PLACE": "Q", "CLIP_TRACK": "T",
          "TRACK_STILL": "S", "TRACK_LINE": "L", "TRACK_CURVE": "C", "TRACK_BONE": "N", "TRACK_LINE_ON": "M",
          "TRACK_CURVE_ON": "D", "TRACK_STILL_VAL": "SV", "TRACK_LINE_VAL": "LV", "TRACK_CURVE_VAL": "CV",
          "TRACK_LINE_ON_VAL": "MV"}
OPS = {"clip": CLIP, "look": POINT, "pos": POINT, "roll": VALUE, "fov": VALUE}

IMAGE = b""


def fail(addr, why):
    sys.exit(f"camgen.py: {addr:08X}: {why}; nothing written")


def words(addr, form):
    return struct.unpack_from("<" + form, IMAGE, addr - program.BASE)


def s32(addr):
    return words(addr, "i")[0]


def number(raw):
    """The shortest decimal that is this float, rounded to nearest."""
    f = struct.unpack("<f", raw)[0]
    if f != f or abs(f) > 1e6:
        return None
    for digits in range(1, 10):
        t = f"{f:.{digits}g}"
        if struct.pack("<f", float(t)) == raw:
            break
    else:
        return None
    t = f"{float(t):.12f}".rstrip("0") if "e" in t else t
    return t + ("" if "." in t else ".0") + "F" if not t.endswith(".") else t + "0F"


class Reader:
    """One list's words, each read as what the instruction says it is."""

    def __init__(self, kind, tables):
        self.kind, self.tables = kind, tables

    def field(self, a, f):
        """The text of the field at a, and the address after it."""
        if f == "v":
            v = [self.field(a + 4 * i, "f")[0] for i in range(3)]
            return "{ " + ", ".join(v) + " }", a + 12
        if isinstance(f, tuple) and not isinstance(f[0], str) or isinstance(f, tuple) and f[-1] in ("n", "c"):
            text = []
            for g in f:
                t, a = self.field(a, g)
                text.append(t)
            return "{ " + ", ".join(text) + " }", a
        if f == "f":
            t = number(IMAGE[a - program.BASE:a - program.BASE + 4])
            if t is None:
                fail(a, "not a float the camera would use")
            return t, a + 4
        n = s32(a)
        if isinstance(f, tuple):
            if not 0 <= n < len(f):
                fail(a, f"{n} is none of {f[0]}..")
            return f[n], a + 4
        if isinstance(f, dict):
            if n not in f and f is not BONE or f is BONE and not 0 <= n < 15:
                fail(a, f"{n} is none of {f[min(f)]}..")
            return f.get(n, str(n)), a + 4
        if f == "a":
            if not -0x10000 <= n <= 0x10000:
                fail(a, f"{n} is not an angle")
            return ("-" if n < 0 else "") + (hex(abs(n)) if n else "0"), a + 4
        if f == "c" and not -1 <= n < self.tables["clip"][0]:
            fail(a, f"there is no clip {n}")
        if f == "t" and not 0 <= n < self.tables[TABLES[1 + s32(a - 4)]][0]:
            fail(a, f"there is no such track {n}")
        if f == "n" and not 0 <= n < 0x8000:
            fail(a, f"{n} is not a count")
        return str(n), a + 4

    def list(self, a, stop):
        """The list at a: [(type, initializer, (table, number) it refers to)], and its end. An end may
        be written twice; stop is where the next object starts."""
        ops, out = OPS[self.kind], []
        while True:
            op, size = words(a, "HH")
            if op not in ops:
                fail(a, f"no instruction {op} in a {self.kind} list")
            name, type_, fields = ops[op]
            text, p, ref = [name, str(size)], a + 4, None
            for f in fields:
                if f == "t":
                    ref = (TABLES[1 + s32(p - 4)], s32(p))
                t, p = self.field(p, f)
                text.append(t)
            if name in ("CO_JUMP", "CO_JUMP_IF") and s32(p - 4) >= 0:
                ref = ("clip", s32(p - 4))
            if p != a + 4 * size:
                fail(a, f"{name} is {size} words long, not {(p - a) // 4}")
            out.append((type_, "{ " + ", ".join(text) + " }", ref))
            a = p
            if name.endswith("_END") and (a >= stop or words(a, "HH") != (op, size)):
                return out, a


def names_of_users(scenes):
    """{clip number: the name of what asks for it}."""
    chars = re.findall(r"^\t([A-Z]+),", (program.ROOT / "include" / "chr_id.h").read_text(), re.M)
    user = {}
    for no, (_, rows) in scenes.items():
        for frame, kind, clip, base in rows:
            if kind == CK_CLIP:
                user.setdefault(clip, f"scene{no:02d}")

    def asks(p, who):
        while s32(p) in (0, 1):
            if s32(p + 12) == CK_CLIP:
                user.setdefault(s32(p + 16), f"{who}_{s32(p + 4):X}")
            p += 24
    for p in ASK_ALL:
        asks(p, "all")
    for c, name in enumerate(chars):
        for t in ASK_CHR:
            asks(words(t + 4 * c, "I")[0], name.lower())
        p = words(ASK_HIT + 4 * c, "I")[0]
        while s32(p) != 0xFFFF:
            if s32(p + 16) == CK_CLIP:
                user.setdefault(s32(p + 20), f"{name.lower()}_{s32(p):X}")
            p += 24
    p = APPEAR_CLIP
    while words(p, "h")[0] >= 0:
        c, move, a, b = words(p, "hhii")
        for no in (a, b):
            user.setdefault(no, f"appear_{chars[c].lower()}_{move:X}")
        p += 12
    return user


def read():
    """The objects in ROM order: [(address, end, kind, numbers in its table, contents)], and the tables."""
    tables = {t: words(CAM_CLIP + 8 * i, "II") for i, t in enumerate(TABLES)}
    end = min(p for _, p in tables.values())
    at = {}
    for t, (num, p) in tables.items():
        for no, a in enumerate(words(p, f"{num}I")):
            if not START <= a < end:
                fail(p + 4 * no, f"{t} {no} is not in the data")
            at.setdefault(a, (t, []))[1].append(no)
    scenes = {}
    for no, a in enumerate(words(CAM_SCENE, f"{SCENE_MAX}I")):
        at.setdefault(a, ("scene", []))[1].append(no)
    out, a = [], START
    starts = sorted(at) + [end]
    while a < end:
        stop = next(s for s in starts if s > a)
        kind, nos = at.get(a, (None, []))
        if kind == "scene":
            rows, p = [], a
            while True:
                rows.append(words(p, "4i"))
                p += 16
                frame, k, no, base = rows[-1]
                if not 0 <= k <= 24 or k == 1 or not 0 <= frame < 0x8000 or no < 0 or not 0 <= base <= 2:
                    fail(p - 16, "not a step of a scene")
                if k == 0:
                    break
            scenes[nos[0]] = (a, rows)
            out.append((a, p, kind, nos, rows))
        else:                           # a list nothing points at is a value's: its lengths say so
            body, p = Reader(kind or "fov", tables).list(a, stop)
            out.append((a, p, kind or "none", nos, body))
        if p > stop:
            fail(a, f"runs into the next, at {stop:08X}")
        a = p
    p = end
    for t in TABLES:
        num, start = tables[t]
        if start != p:
            fail(start, f"the {t} table should be at {p:08X}")
        p += 4 * num
    if p != CAM_CLIP:
        fail(p, "the tables should end at cam_clip")
    return out, tables, scenes


def name_all(objects, user):
    """{address: name}, by the group each is in: a new one starts at a clip after anything else."""
    groups, last = [], None
    for o in objects:
        if o[2] == "clip" and last != "clip":
            groups.append([])
        groups[-1].append(o)
        last = o[2]
    name, used = {}, defaultdict(int)
    for g in groups:
        clips = [n for o in g if o[2] == "clip" for n in o[3]]
        scene = [n for o in g if o[2] == "scene" for n in o[3]]
        who = f"scene{scene[0]:02d}" if scene else next((user[c] for c in clips if c in user), f"unused{clips[0]:04d}")
        used[who] += 1
        if used[who] > 1:
            who += "_" + "abcdefghijklmnop"[used[who] - 1]
        count = defaultdict(int)
        for a, _, kind, nos, _ in g:
            name[a] = f"scene{nos[0]:02d}_cue" if kind == "scene" else f"{who}_{kind}{count[kind]}"
            count[kind] += 1
    if len(set(name.values())) != len(name):
        fail(START, "two lists have one name")
    return name


def shape(types, shapes):
    """The type of a list of these instructions, its members noted in shapes."""
    t, members = "LIST_", []
    n = 0
    for type_, group in groupby(types):
        run = len(list(group))
        t += LETTER[type_] + (str(run) if run > 1 else "")
        members.append(f"{type_} " + ", ".join(f"i{n + k}" for k in range(run)))
        n += run
    shapes[t] = " ; ".join(members)
    return t


HEAD = """/* The camera's clips, the tracks they start and the scenes: made by tools/camgen.py from the program.
   A clip says where it is laid, then starts tracks for what the camera looks at (look), its place
   (pos), its roll and its angle of view (fov); each is a list of instructions (CO_, TO_). */

#include "types.h"
#include "matrix.h"
#include "camera.h"
#include "camera_data.h"

/* a list is a struct of its instructions, one type for each make-up: LIST_ and a letter for each
   instruction's type (O CLIP_OP, A CLIP_ARG1, B CLIP_ARG2, P CLIP_AT, Q CLIP_PLACE, T CLIP_TRACK, S TRACK_STILL,
   L TRACK_LINE, C TRACK_CURVE, N TRACK_BONE, M TRACK_LINE_ON, D TRACK_CURVE_ON; V after it: the same of one
   value), with how many follow one another */
"""


def write(objects, tables, name):
    lines, shapes = [], {}
    byno = {(k, n): name[a] for a, _, k, nos, _ in objects for n in nos}
    for a, _, kind, nos, body in objects:
        if kind == "scene":
            lines.append(f"static CAM_CUE {name[a]}[] = {{")
            for frame, k, no, base in body:
                note = f"\t\t/* {byno['clip', no]} */" if k == CK_CLIP else ""
                lines.append(f"\t{{ {frame}, {KINDS[k - 2] if k else 0}, {no}, {base} }},{note}")
            lines[-1] = lines[-1].replace("},", "}")
            lines.append("} ;\n")
            continue
        note = "\t\t/* " + (f"{kind} " + ", ".join(map(str, nos)) if nos else "in none of the tables") + " */"
        if len(body) == 1:
            lines.append(f"static {body[0][0]} {name[a]} = {body[0][1]} ;{note}\n")
            continue
        lines.append(f"static {shape([b[0] for b in body], shapes)} {name[a]} = {{{note}")
        for i, (_, text, ref) in enumerate(body):
            lines.append(f"\t{text}" + ("," if i < len(body) - 1 else "") + (f"\t\t/* {byno[ref]} */" if ref else ""))
        lines.append("} ;\n")
    for t in TABLES:
        lines.append(f"static const CLIP_OP *{t}_tbl[{tables[t][0]}] = {{")
        lines += [f"\tCLIP_LIST( {byno[t, n]} )," for n in range(tables[t][0])]
        lines[-1] = lines[-1][:-1]
        lines.append("} ;\n")
    lines.append("CAM_CLIP_DATA cam_clip = {")
    lines += [f"\t{{ {tables[t][0]}, {t}_tbl }}" + ("," if t != "fov" else "") for t in TABLES]
    lines.append("} ;\n\nconst CAM_CUE *camera_scene[] = {")
    lines += [f"\t{byno['scene', n]}" + ("," if n < SCENE_MAX - 1 else "") for n in range(SCENE_MAX)]
    lines.append("} ;")
    types = [f"typedef struct {{ {members} ; }} {t} ;" for t, members in sorted(shapes.items())]
    return HEAD + "\n" + "\n".join(types) + "\n\n" + "\n".join(lines) + "\n"


PLACE_HEAD = """/* The places a move leaves the two players in, by character, and those of the throws on one who lies: made
   by tools/camgen.py from the program. */

#include "types.h"
#include "movedata.h"
#include "camera.h"

"""


def printed(a):
    """The float at a as it was printed: the fewest decimals, up to four, that toward zero give it."""
    raw = words(a, "I")[0]
    if raw == 0:
        return "0.0F"
    v, up = (abs(Fraction(struct.unpack("<f", struct.pack("<I", raw + i))[0])) for i in (0, 1))
    for k in range(1, 5):
        n = -(-v.numerator * 10 ** k // v.denominator)
        if v <= Fraction(n, 10 ** k) < up:
            return f"{'-' if raw >> 31 else ''}{n // 10 ** k}.{n % 10 ** k:0{k}d}F"
    fail(a, "not a float of four decimals")


def places():
    """camera_place.c's text."""
    include = program.ROOT / "include"
    chars = re.findall(r"^\t([A-Z]+),", (include / "chr_id.h").read_text(), re.M)
    moves = {}
    for name, n in re.findall(r"^#define (MOVE_\w+)\s+(0x[0-9A-F]+)\b", (include / "movedata.h").read_text(), re.M):
        # the names above this are reactions'; here the same numbers are moves of the character's own
        if int(n, 16) < 0xD0 and not name.endswith(("_TOP", "_END", "_LAST")):
            moves.setdefault(int(n, 16), name)
    table = words(CAM_PLACE, f"{PLACE_MAX}I")
    name = {PLACE_NONE: "static CAM_PLACE none_place", PLACE_LIE: "CAM_PLACE lie_place"}
    for c, p in enumerate(table):
        name.setdefault(p, f"static CAM_PLACE {chars[c].lower()}_place" if c < len(chars) else "")
    lines, a = [], PLACE_NONE
    while a < CAM_PLACE:
        if not name.get(a):
            fail(a, "no character has these places")
        lines.append(f"{name[a]}[] = {{")
        while True:
            move, on, frame = words(a, "ihh")
            v = [printed(a + 8 + 4 * i) for i in range(6)]
            if not 0 <= move <= 0xFFFF or on not in (0, 1) or not 0 <= frame < 0x400:
                fail(a, "not a place")
            lines.append(f"\t{{ {moves.get(move) or hex(move).upper().replace('X', 'x')}, {on}, {frame}, "
                         f"{{ {', '.join(v[:3])} }}, {{ {', '.join(v[3:])} }} }}" + ("," if move != 0xFFFF else ""))
            a += 32
            if move == 0xFFFF:
                break
        lines.append("} ;\n")
    lines.append("const CAM_PLACE *cam_place[] = {")
    for c, p in enumerate(table):
        lines.append(f"\t{name[p].split()[-1]}" + ("," if c < PLACE_MAX - 1 else "")
                     + f"\t\t/* {chars[c] if c < len(chars) else 'one over'} */")
    lines.append("} ;")
    return PLACE_HEAD + "\n".join(lines) + "\n", len(name)


def main():
    global IMAGE
    if len(sys.argv) > 2 or sys.argv[1:] and sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out = Path(sys.argv[1]) if sys.argv[1:] else program.ROOT / "build" / "gen"
    IMAGE = program.IMAGE.read_bytes()
    objects, tables, scenes = read()
    name = name_all(objects, names_of_users(scenes))
    text = write(objects, tables, name)
    place, num = places()
    out.mkdir(parents=True, exist_ok=True)
    (out / "camera_data.c").write_text(text, newline="\n")
    # the tool that made it wrote its floats to nearest; the rest as Tecmo's
    opts = ["-round=nearest" if o.startswith("-round=") else o for o in program.OPTIONS]
    (out / "camera_data.options").write_text("\n".join(opts) + "\n", newline="\n")
    print(f"{out / 'camera_data.c'}: {len(objects)} lists, {text.count(chr(10))} lines")
    (out / "camera_place.c").write_text(place, newline="\n")
    print(f"{out / 'camera_place.c'}: {num} lists, {place.count(chr(10))} lines")


if __name__ == "__main__":
    main()
