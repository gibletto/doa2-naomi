"""Make the assembler source that SHC wrote fit for asmsh: its long data lines split, its sections whole. For the modules
that are compiled to assembler source first (Makefile, build.bat).

usage: shortlines.py FILE.src ...
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def short_lines(src):
    """Rewrite SHC's long .DATA lines (5.1r01 runs one past 255 characters and continues it on a line
    starting with +, which no asmsh here takes) as lines of 16 values each: the same bytes."""
    out, data = [], None
    for line in src.read_text(errors="replace").splitlines():
        if line.startswith("+") and data:
            data[1].extend(v for v in line[1:].strip().split(",") if v)
            continue
        if data:
            out += [f"          {data[0]:<11} {','.join(data[1][i:i + 16])}" for i in range(0, len(data[1]), 16)]
            data = None
        m = re.match(r"\s+(\.DATA\.[BWL])\s+(\S.*?),?\s*$", line)
        if m and (len(line) > 200 or line.rstrip().endswith(",")):
            data = (m.group(1), m.group(2).split(","))
            continue
        out.append(line)
    if data:
        out += [f"          {data[0]:<11} {','.join(data[1][i:i + 16])}" for i in range(0, len(data[1]), 16)]
    name = src.stem + ".c"
    inline = any("#pragma inline_asm" in p.read_text(errors="replace")
                 for p in (ROOT / "src").glob("**/" + name))
    src.write_text("\n".join(out if inline else whole_lines(out)) + "\n")


def whole_lines(lines):
    """The assembler source SHC wrote, made to give what SHC's own object has and asmsh leaves out: each
    section a whole number of its alignment's units long (filled with zeros), and the import of a name that only code
    SHC dropped used, which has the linker take its module from a library. (Sega's modules with inline assembler
    lack both in the program: only those went through asmsh there. The others do here because SHC 5.0's own
    objects have the NOPs of -align16 with their bytes swapped.)"""
    first, last, out = {}, {}, []  # where each section starts; last: the line its last part ends before, its alignment
    here = None
    for n, line in enumerate(lines):
        m = re.match(r"\s+\.(SECTION|END)\b(?:\s+([\w$]+),(?:CODE|DATA),ALIGN=(\d+))?", line)
        if m:
            if here:
                last[here[0]] = n, max(here[1], last.get(here[0], (0, 0))[1])
            here = m.group(2) and (m.group(2), int(m.group(3)))
            if here:
                first.setdefault(here[0], n)
    ends = {n: (s, a) for s, (n, a) in last.items() if a > 4}
    tops = {first[s]: s for s, _ in ends.values() if s[0] == "P"}
    text = "\n".join(l.split(";")[0] for l in lines)
    names = [n for l in lines if re.match(r"\s+\.IMPORT\s", l) for n in re.findall(r"[\w$]+", l.split(";")[0])[1:]]
    kept = [n for n in names if len(re.findall(rf"(?<![\w$]){re.escape(n)}(?![\w$])", text)) == 1]
    for n, line in enumerate(lines):
        if n in ends:
            s, a = ends[n]  # .ALIGN fills code with NOPs
            out.append(f"          .ORG        ($-TOP_OF_{s}+{a - 1})/{a}*{a}" if s[0] == "P" else f"          .ALIGN      {a}")
        if re.match(r"\s+\.END\b", line):
            out += [f"import_{i}:  .EQU        {name}" for i, name in enumerate(kept)]
        out.append(line)
        if n in tops:
            out.append(f"TOP_OF_{tops[n]}:")
    return out


if __name__ == "__main__":
    for s in sys.argv[1:]:
        short_lines(Path(s))
