"""Write the host's copies of the decompilation's C: the modules and headers with the floats and the few edits a host needs.

usage: host_copy.py DECOMP OUTDIR DATA STAMP [MODULE.c ...]

MODULE.c is a path under the decomp (src/main.c, src/lib/libnaomi/nlmath.c); every header of include/ is copied as well.

- The lines of the Dreamcast version (TARGET_DC) are left out; the others keep their numbers.
- Each decimal float becomes the hex float SHC made of it, single and rounded toward zero (-fpu=single -round=zero):
  gcc would round it to nearest, and take one without a suffix as a double.
- DATA (port/data) has edits.tsv, the changes, a row each: file (a header's name or a module's), the text to find,
  the text to put, and how many times it is there; \\n, \\t and \\\\ stand for themselves. A row that doesn't fit
  stops the build: the decomp has changed there.
- A routine of `#pragma inline_asm` is left as a prototype: the host's own is linked (port/nl/nl_asm.c).
- A prototype with a wider number than its routine has gets the routine's. SHC's routines give and take whole registers,
  so a Uint8 routine that a caller has as Sint32 works on the board; here its high bits are junk. An empty prototype
  gets the routine's parameters, so that a narrow one is cut by the caller, as the ARM wants it.
- The library's register header is DATA's own nlreg.h.
- The headers the decomp makes from the image (image_tables.tsv) become defines of the tables' places in it.

A copy is written only when its text changes, so that a build compiles no more than it must.
"""
import re
import struct
import sys
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fmac  # noqa: E402

TOKEN = re.compile(r"""
    (?P<skip> /\*.*?\*/ | //[^\n]* | "(?:\\.|[^"\\\n])*" | \#\#\s*[\w.]+ | '(?:\\.|[^'\\\n])*' | 0[xX][0-9a-fA-F.]+[pP][+-]?\d+[fF]? | 0[xX][0-9a-fA-F]+\w* | [A-Za-z_]\w* )
  | (?P<float> (?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?[fFlL]? | \d+[eE][+-]?\d+[fFlL]? )
  | \d\w*
""", re.S | re.X)


def truncated(text):
    """the float nearest zero of the two around the decimal, as a C hex float"""
    v = Fraction(text.rstrip("fFlL"))
    if v == 0:
        return "0.0f"
    f = float(v)                        # near it: the double's own rounding is put right below
    bits = struct.unpack("<I", struct.pack("<f", min(f, 3.4028234663852886e38)))[0]
    while Fraction(struct.unpack("<f", struct.pack("<I", bits))[0]) > v:
        bits -= 1
    while bits < 0x7F7FFFFF and Fraction(struct.unpack("<f", struct.pack("<I", bits + 1))[0]) <= v:
        bits += 1
    if bits < 0x00800000:
        return "0.0f"                   # a denormal, which the SH-4 takes as 0
    exp, man = (bits >> 23) - 127, bits & 0x7FFFFF
    digits = f"{man << 1:06x}".rstrip("0")
    return f"0x1{'.' + digits if digits else ''}p{exp}f"


def floats(text):
    return TOKEN.sub(lambda m: truncated(m["float"]) if m["float"] else m[0], text)


def without_asm(text, name):
    """each inline_asm routine left as an extern prototype"""
    for pragma, names in re.findall(r"^(#pragma\s+inline_asm\s*\((.+)\)[ \t]*)$", text, re.M):
        for fn in re.split(r"[\s,]+", re.sub(r"\(.*?\)", "", names).strip()):
            head = r"^(?:static\s+)?([A-Za-z_][\w \t*]*\b%s\s*\([^)]*\))\s*" % fn
            d = re.search(head + r"\{.*?^\}", text, re.M | re.S)
            if d is None:
                sys.exit(f"host_copy: {name}: no body for inline_asm {fn}")
            lines = d[0].count("\n") - d[1].count("\n")
            text = text[:d.start()] + "extern " + d[1] + " ;" + "\n" * lines + text[d.end():]
            text = re.sub(r"^static\s+([\w \t*]*\b%s\s*\([^)]*\)\s*;)" % fn, r"extern \1", text, flags=re.M)
        text = text.replace(pragma, "", 1)
    return text


NUMBER = r"(?:Uint8|Sint8|Uint16|Sint16|Uint32|Sint32|Float|Bool|Int)"
ROUTINE = re.compile(r"^(?P<type>%s|void)[ \t]+(?P<name>\w+)[ \t]*\((?P<args>[^(){};]*)\)\s*\{" % NUMBER, re.M)
PROTOTYPE = re.compile(r"^(?P<head>(?:extern[ \t]+)?)(?P<type>%s|void)(?P<gap>[ \t]+)(?P<name>\w+)[ \t]*"
                       r"\((?P<args>[^(){};]*)\)(?P<end>[ \t]*;)" % NUMBER, re.M)


def types(args):
    """a parameter list's types, or None where one isn't a plain number"""
    out = []
    for a in args.split(",") if args.strip() not in ("", "void") else []:
        m = re.fullmatch(r"\s*(%s)(?:\s+\w+)?\s*" % NUMBER, a)
        if m is None:
            return None
        out.append(m[1])
    return out


def routines(paths):
    """each routine of plain numbers the modules define: its type and its parameters'"""
    out = {}
    for p in paths:
        for m in ROUTINE.finditer(fmac.source(p)):
            out[m["name"]] = m["type"], types(m["args"])
    return out


WIDTH = {"Uint8": 1, "Sint8": 1, "Uint16": 2, "Sint16": 2, "Uint32": 4, "Sint32": 4, "Bool": 4, "Int": 4}


def narrower(mine, theirs):
    """the routine's type where it is the narrower; a prototype narrower than its routine cuts the value, as on the board"""
    return theirs if WIDTH.get(theirs, 9) < WIDTH.get(mine, 0) else mine


def agree(text, known):
    """the prototypes made to agree with their routines"""
    def one(m):
        kind, params = known.get(m["name"], (m["type"], None))
        args, mine = m["args"], types(m["args"])
        if params and mine and len(params) == len(mine) and params != mine:
            args = " " + ", ".join(map(narrower, mine, params)) + " "
        elif params and not args.strip():
            args = " " + ", ".join(params) + " "
        return m["head"] + narrower(m["type"], kind) + m["gap"] + m["name"] + "(" + args + ")" + m["end"]
    return PROTOTYPE.sub(one, text)


def unescape(s):
    return re.sub(r"\\(.)", lambda m: {"n": "\n", "t": "\t"}.get(m[1], m[1]), s)


def read_edits(path):
    out = {}
    for i, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.rstrip("\n")
        if not line.strip() or line.startswith("#"):
            continue
        p = line.split("\t")
        if len(p) != 4:
            sys.exit(f"{path}:{i}: {len(p)} columns, not 4")
        out.setdefault(p[0], []).append((unescape(p[1]), unescape(p[2]), int(p[3]), i))
    return out


def put(dst, text):
    data = text.encode("utf-8", errors="surrogateescape")
    if dst.is_file() and dst.read_bytes() == data:
        return 0
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_bytes(data)
    return 1


def image_headers(path, out):
    """each header made from the image: its tables' names for their places"""
    text = {}
    for line in open(path, encoding="utf-8"):
        header, kind, name, address = line.rstrip("\n").split("\t") if not line.startswith("#") else ("-",) * 4
        if header != "-":
            text[header] = text.get(header, "") + f"#undef {name}\n#define {name} ( ( {kind} * )0x{address} )\n"
    return sum(put(out / h, t) for h, t in text.items())


def main():
    decomp, out, data_dir, stamp = (Path(a) for a in sys.argv[1:5])
    edits = read_edits(data_dir / "edits.tsv")
    files = [(p, out / "include" / p.name) for p in sorted((decomp / "include").glob("*.h"))]
    files += [(data_dir / "nlreg.h" if m.endswith("/nlreg.h") else decomp / m, out / m) for m in sys.argv[5:]]
    sites = fmac.read_sites(data_dir / "fmac.tsv")
    inc = [fmac.source(p) for p in sorted((decomp / "include").glob("*.h"))]
    known = routines(decomp / m for m in sys.argv[5:])
    changed = image_headers(data_dir / "image_tables.tsv", out / "include")
    for src, dst in files:
        text = fmac.source(src)
        for old, new, count, row in edits.pop(src.name, []):
            if text.count(old) != count:
                sys.exit(f"host_copy: {src.name} has {text.count(old)} of edits.tsv:{row}'s text, not {count}")
            text = text.replace(old, new)
        if src.suffix == ".c":
            text = fmac.fused(src, text, sites.pop(src.stem, None), inc)
        if "inline_asm" in text:
            text = without_asm(text, src.name)
        text = agree(text, known)
        text = f'#line 1 "{src.name}"\n' + floats(text)
        changed += put(dst, text)
    if edits:
        sys.exit("host_copy: edits for files not copied: " + " ".join(sorted(edits)))
    if sites:
        sys.exit("host_copy: fused sums of files not copied: " + " ".join(sorted(sites)))
    stamp.write_text("done\n")
    print(f"host_copy: {len(files)} files, {changed} written")


if __name__ == "__main__":
    main()
