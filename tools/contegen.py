"""Write the storyboards' and the lights' data as C, from the program: build/gen/conte_data.c and light_data.c.

usage: contegen.py [OUTDIR]        (build/gen unless given; reads build/orig/main_m.bin)

The storyboards (0C13F55C-0C155074, read by src/conte.c) are lists of some 9700 instructions, and the tables
their numbers go into. This decodes them into the types of include/conte_data.h: what each loads, the 75 lists, the
places, sprites and points. The instructions' names are read from conte_data.h's enum, so a name changed there is
changed here. Everything is decoded: a word with no meaning stops the tool with its address, and nothing is
written. The lights (0C156680-0C162500, src/light.c) are those of include/light.h: the fighters' own, the ones
they shine in, and what the storyboards do to them. The numbers were truncated to floats, as Tecmo's compiler options do.
"""
import re
import struct
import sys
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import program  # noqa: E402

CONTE_MAX = 75
LOAD, LOAD_TBL = 0x0C13F55C, 0x0C13F6D4         # what each loads
LIST, LIST_TBL = 0x0C13F800, 0x0C152848         # the instructions
PLACE, LOOK, SPR, SPR_TO = 0x0C152974, 0x0C1537FC, 0x0C153DF0, 0x0C154A98
GAZE, PATH, END = 0x0C155028, 0x0C155070, 0x0C155074

SHINE, POSE, POSE_TBL, TITLE = 0x0C156680, 0x0C156698, 0x0C158648, 0x0C1586A4
NML, MLT, SLOT, OWN, LIGHT_END = 0x0C1588CC, 0x0C159528, 0x0C1622B8, 0x0C1622D8, 0x0C162500
POSE_SIZE = 13 * 2 * 24                         # a fighter's: 13 poses of two lights
NML_CMD = {0: "NML_STAY", 1: "NML_SET", 2: "NML_MOVE"}
MLT_CMD = {3: "MLT_STAY", 4: "MLT_SET", 5: "MLT_MOVE", 6: "MLT_OFF"}

CHR = {-1: "CNC_PL", -2: "CNC_OPP"}             # the characters by number are added from chr_id.h
COS = {-1: "CNC_COS_PL", -2: "CNC_COS_OPP", -3: "CNC_COS_ANY", -4: "CNC_COS_OTHER"}
SOUND = {0: "CNS_SE", 1: "CNS_BGM_LOAD", 2: "CNS_BGM", 3: "CNS_STOP"}
SPRITE = {0: "CNP_SET", 1: "CNP_END", 2: "CNP_MOVE", 3: "CNP_STOP"}
KIND = {0: "CNL_CHR", 1: "CNL_STG", 2: "CNL_SPR"}
MODE = {2: "MODE_STORY", 9: "MODE_TAG"}
SET = "X Y Z SX SY ANG ALPHA ATTR TIME NO".split()
# the numbers of an instruction that have names: by its name, a dict (or None) for each
ARGS = {"CN_CHR": (None, CHR, COS), "CN_VOICE_LOAD": (CHR,), "CN_SPRITE": (SPRITE,), "CN_MODE": (MODE,),
        "CN_LOAD": (KIND,), "CN_LOAD_ALONE": (KIND,), "CN_SOUND": ({-1: "CNS_NEXT"}, SOUND)}

IMAGE = b""


def fail(addr, why):
    sys.exit(f"contegen.py: {addr:08X}: {why}; nothing written")


def words(addr, form):
    return struct.unpack_from("<" + form, IMAGE, addr - program.BASE)


def truncated(x):
    """The bits of the float a decimal gives, rounded toward zero."""
    if not x:
        return 0
    sign, x, e = 0x80000000 if x < 0 else 0, abs(x), 0
    while x >= 2:
        x, e = x / 2, e + 1
    while x < 1:
        x, e = x * 2, e - 1
    return sign | (e + 127) << 23 | int((x - 1) * (1 << 23))


def number(addr):
    """The shortest decimal that SHC truncates to the float at addr."""
    bits, f = words(addr, "I")[0], words(addr, "f")[0]
    if f != f or abs(f) > 1e6 or f and abs(f) < 1e-6 or bits == 0x80000000:
        fail(addr, "not a float a storyboard would use")
    for places in range(1, 12):
        scale = 10 ** places
        n = int(abs(Fraction(f)) * scale)
        for m in (n, n + 1):
            x = Fraction(m, scale) * (-1 if f < 0 else 1)
            if truncated(x) == bits:
                return f"{'-' if f < 0 else ''}{m // scale}.{m % scale:0{places}d}f"
    fail(addr, "no decimal gives this float")


def vector(addr):
    return ", ".join(number(addr + 4 * i) for i in range(3))


def angle(n):
    return ("-" if n < 0 else "") + hex(abs(n)) if n else "0"


def flags(addr, n):
    if n >> len(SET) or n < 0:
        fail(addr, f"{n:#x} is not a set of SPR_SET_")
    return " | ".join(f"SPR_SET_{s}" for i, s in enumerate(SET) if n >> i & 1) or "0"


def op_names():
    """{number: name}, from the enum of CN_ in conte_data.h."""
    text = (program.ROOT / "include" / "conte_data.h").read_text()
    names, n = {}, 0
    for name, value in re.findall(r"^\t(CN_\w+)(?:\s*=\s*(0x[0-9A-Fa-f]+))?,?", text, re.M):
        n = int(value, 16) if value else n
        names[n] = name
        n += 1
    return {n: s for n, s in names.items() if s != "CN_MAX"}


def fighter(n):
    """A character and its costume in one number."""
    chr_, cos = n >> 8, (n & 0xFF) - (0x100 if n & 0x80 else 0)
    return f"CNC( {CHR.get(chr_, chr_)}, {COS.get(cos, cos)} )"


def instruction(a, ops):
    op, *arg = words(a, "4h")
    if op not in ops:
        fail(a, f"no instruction {op:#x}")
    name = ops[op]
    text = [str(n) for n in arg]
    for i, names in enumerate(ARGS.get(name, ())):
        if names:
            text[i] = names.get(arg[i], text[i])
    if name in ("CN_LOAD", "CN_LOAD_ALONE") and arg[0] == 0:
        text[2] = fighter(arg[2])
    while text and text[-1] == "0":
        text.pop()
    return name, "{ " + ", ".join([name, *text]) + " }"


def table(head, rows):
    return [head + " = {", *(f"\t{r}," for r in rows[:-1]), f"\t{rows[-1]}", "} ;", ""]


def light(a):
    """Six words: a grey, a colour and two angles."""
    rx, ry = words(a + 16, "2i")
    return ", ".join([*(number(a + 4 * i) for i in range(4)), "RX_KEEP" if rx == 0xFFFF else angle(rx), angle(ry)])


def lights():
    chars = re.findall(r"^\t([A-Z]+),", (program.ROOT / "include" / "chr_id.h").read_text(), re.M)
    count, out = (TITLE - POSE_TBL) // 4, []
    shine = words(SHINE, f"{count}B")
    out += ["/* the fighters who may shine */"]
    out += table("Uint8 shine_chr[CHR_MAX]", [f"/* {chars[i]} */ {n}" for i, n in enumerate(shine)])
    pose = words(POSE_TBL, f"{count}I")
    starts = list(range(POSE, POSE_TBL, POSE_SIZE))
    names = {}
    for a in starts:
        users = [i for i, p in enumerate(pose) if p == a]
        if not users:
            fail(a, "lights no fighter uses")
        names[a] = "shine_all" if len(users) > 1 else "shine_" + chars[users[0]].lower()
        rows = [f"{{ {light(b)} }}" for b in range(a, a + POSE_SIZE, 24)]
        out += table(f"static SHINE_LIGHT {names[a]}[SHINE_POSE * SHINE_MAX]", rows)
    for i, p in enumerate(pose):
        if p not in names:
            fail(POSE_TBL + 4 * i, "not a fighter's lights")
    out += table("SHINE_LIGHT *shine_pose_tbl[CHR_MAX]", [names[p] for p in pose])
    out += ["/* the fighters on the select screen */"]
    out += table("NML_LIGHT chr_select_light[CHR_MAX]", [f"{{ {light(a)} }}" for a in range(TITLE, NML, 24)])
    rows = []
    for a in range(NML, MLT, 28):
        cmd, time = words(a + 24, "2H")
        if cmd not in NML_CMD:
            fail(a, f"no command {cmd}")
        rows.append(f"{{ {{ {light(a)} }}, {NML_CMD[cmd]}, {time} }}")
    out += ["/* what CN_NML_LIGHT does to a scene's light */", *table("NML_CMD nml_cmd_tbl[NML_CMD_MAX]", rows)]
    rows = []
    for a in range(MLT, SLOT, 60):
        no, cmd, time, pad = words(a + 52, "4H")
        if cmd not in MLT_CMD or pad:
            fail(a, f"no command {cmd}, or something after it")
        ambient, color = (", ".join(number(a + b + 4 * i) for i in range(4)) for b in (12, 28))
        rx, ry = words(a + 44, "2i")
        rows.append(f"{{ {{ {vector(a)} }}, {{ {ambient} }}, {{ {color} }}, {angle(rx)}, {angle(ry)}, {no}, "
                    f"{MLT_CMD[cmd]}, {time} }}")
    out += ["/* and to one of its models' four */", *table("MLT_CMD mlt_cmd_tbl[MLT_CMD_MAX]", rows)]
    out += table("Sint32 mlt_slot[8]", [", ".join(map(str, words(SLOT, "8i")))])
    out += ["/* the fighters' own lights */"]
    out += table("NML_LIGHT chr_light_tbl[CHR_MAX]", [f"{{ {light(a)} }}" for a in range(OWN, LIGHT_END, 24)])
    return "\n".join(out)


def write():
    ops = op_names()
    chars = re.findall(r"^\t([A-Z]+),", (program.ROOT / "include" / "chr_id.h").read_text(), re.M)
    CHR.update(enumerate(chars))
    out = []

    if words(LOAD_TBL, f"{CONTE_MAX}I") != tuple(LOAD + 5 * i for i in range(CONTE_MAX)):
        fail(LOAD_TBL, "the loads are not in order")
    rows = []
    for i in range(CONTE_MAX):
        c0, s0, c1, s1, stg = words(LOAD + 5 * i, "5b")
        rows.append(f"{{ {CHR.get(c0, c0)}, {COS.get(s0, s0)}, {CHR.get(c1, c1)}, {COS.get(s1, s1)}, {stg} }}")
    out += ["/* what each begins with: both fighters and the stage */"]
    out += table("static CONTE_LOAD conte_load_data[CONTE_MAX]", rows)
    out += table("CONTE_LOAD *conte_load_tbl[CONTE_MAX]", [f"&conte_load_data[{i}]" for i in range(CONTE_MAX)])

    starts = [*words(LIST_TBL, f"{CONTE_MAX}I"), LIST_TBL]
    if starts[0] != LIST or starts != sorted(starts):
        fail(LIST_TBL, "the lists are not in order")
    for i in range(CONTE_MAX):
        rows = [instruction(a, ops) for a in range(starts[i], starts[i + 1], 8)]
        if not rows or rows[-1][0] != "CN_END" or (starts[i + 1] - starts[i]) % 8:
            fail(starts[i], "a list without its end")
        out += table(f"static CONTE_OP conte_{i:02d}[]", [r[1] for r in rows])
    out += table("CONTE_OP *conte_tbl[CONTE_MAX]", [f"conte_{i:02d}" for i in range(CONTE_MAX)])

    rows = [f"{{ {vector(a)}, {', '.join(map(angle, words(a + 12, '3i')))} }}" for a in range(PLACE, LOOK, 24)]
    out += ["/* CN_PL_PLACE's places */", *table("CONTE_PLACE conte_place[]", rows)]
    out += ["/* CN_LOOK's */", *table("VECTOR conte_look[]", [f"{{ {vector(a)} }}" for a in range(LOOK, SPR, 12)])]
    rows = []
    for a in range(SPR, SPR_TO, 40):
        attr, time, no, set_ = words(a + 28, "iihh")
        rows.append("{ " + ", ".join([number(a + 4 * i) for i in range(7)] + [angle(attr), str(time), str(no)])
                    + f", {flags(a, set_)} }}")
    out += ["/* CN_SPRITE's: as each begins, */", *table("SPR_ANIM conte_spr[]", rows)]
    rows = []
    for a in range(SPR_TO, GAZE, 16):
        set_, _, time, unk = words(a, "4i")
        rows.append(f"{{ {flags(a, set_)}, {number(a + 4)}, {time}, {unk} }}")
    out += ["/* and where its numbers go */", *table("SPR_TO conte_spr_to[]", rows)]
    out += ["/* what CN_GAZE has a fighter look at (pllook.c) */"]
    out += table("VECTOR gaze_point[]", [f"{{ {vector(a)} }}" for a in range(GAZE, PATH, 12)])
    out += table("CONTE_PATH conte_path[]", ["{ %d, %d }" % words(a, "2h") for a in range(PATH, END, 4)])
    return "\n".join(out)


HEAD = """/* The storyboards: made by tools/contegen.py from the program. Each is a list of instructions (CN_), each
   with up to three numbers, played by conte.c. */
#include "types.h"
#include "chr_id.h"
#include "conte_data.h"
#include "gamenow.h"

"""


LIGHT_HEAD = """/* The lights' numbers: made by tools/contegen.py from the program, for light.c. */
#include "types.h"
#include "chr_id.h"
#include "light.h"

"""


def main():
    global IMAGE
    if len(sys.argv) > 2 or sys.argv[1:] and sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out = Path(sys.argv[1]) if sys.argv[1:] else program.ROOT / "build" / "gen"
    IMAGE = program.IMAGE.read_bytes()
    text, light_text = HEAD + write(), LIGHT_HEAD + lights()
    out.mkdir(parents=True, exist_ok=True)
    (out / "conte_data.c").write_text(text, newline="\n")
    print(f"{out / 'conte_data.c'}: {CONTE_MAX} storyboards, {text.count(chr(10))} lines")
    (out / "light_data.c").write_text(light_text, newline="\n")
    print(f"{out / 'light_data.c'}: {light_text.count(chr(10))} lines")


if __name__ == "__main__":
    main()
