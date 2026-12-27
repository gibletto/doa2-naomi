"""Write the pictures that are in the program as C, from the program: build/gen/year_tex.c.

usage: yeargen.py [OUTDIR]        (build/gen unless given; reads build/orig/main_m.bin)

The "2000" of the attract mode and that of the ending (0C20E0F4-0C20F4F4) are textures that Tecmo's tools
made, linked into the program among src/huddata.c's and src/hudgame.c's tables. src/hud.c and src/ending.c
point a sprite's texture (spr_demo_tex, spr_end_etc_tex) at them.
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import program  # noqa: E402

START, END = 0x0C20E0F4, 0x0C20F4F4
# each one's name, its size as C has it, its words and what it is
PICTURES = (("demo_year_tex", "[32][64]", 32 * 64, "64 by 32, twiddled, ARGB4444"),
            ("end_year_tex", "[2][256]", 2 * 256, "two of 64 by 16, twiddled, of 16 colours"))
ACROSS = 16

HEAD = """/* The pictures of "2000" that are in the program: made by tools/yeargen.py from the program. */
#include "types.h"
#include "hud.h"
#include "sprite.h"
"""


def main():
    if len(sys.argv) > 2 or sys.argv[1:2] and sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out = Path(sys.argv[1]) if sys.argv[1:] else program.ROOT / "build" / "gen"
    image, at, text = program.IMAGE.read_bytes(), START, [HEAD]
    for name, size, n, what in PICTURES:
        v = [f"0x{w:04X}" for w in struct.unpack_from(f"<{n}H", image, at - program.BASE)]
        lines = [", ".join(v[i:i + ACROSS]) for i in range(0, n, ACROSS)]
        text += [f"/* {what} */", f"Uint16 {name}{size} = {{", *(f"\t{r}," for r in lines[:-1]), f"\t{lines[-1]}", "} ;", ""]
        at += n * 2
    if at != END:
        sys.exit(f"yeargen.py: the pictures end at {at:08X}, not {END:08X}; nothing written")
    out.mkdir(parents=True, exist_ok=True)
    path = out / "year_tex.c"
    path.write_text("\n".join(text), newline="\n")
    print(f"{path}: {len(PICTURES)} pictures")


if __name__ == "__main__":
    main()
