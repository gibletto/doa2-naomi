"""Bring port/data/fmac.tsv up to a changed decompilation: SHC asked anew (fmac.py find) for each module whose listed
sums no longer fit, its rows replaced. Says how many rows a module had and has: a renamed routine keeps its number.

usage: resite.py DECOMP WORK     (SHC and the other releases' folders in the environment; WORK: an empty folder)
"""
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import fmac  # noqa: E402


def main():
    decomp, work = Path(sys.argv[1]), Path(sys.argv[2])
    table = HERE.parent / "data" / "fmac.tsv"
    want = fmac.read_sites(table)
    inc = [p.read_text(**fmac.C_TEXT) for p in sorted((decomp / "include").glob("*.h"))]
    bad = []
    for p in sorted((decomp / "src").rglob("*.c")):
        try:
            fmac.fused(p, p.read_text(**fmac.C_TEXT), want.get(p.stem, set()), inc)
        except SystemExit:
            bad.append(p)
    if not bad:
        print("every sum is where it was")
        return
    out = work / "sites.tsv"
    subprocess.run([sys.executable, "-B", str(HERE / "fmac.py"), "find", str(decomp), str(out), str(work / "w"),
                    *map(str, bad)], check=True)
    new, stems = out.read_text().splitlines(), {p.stem for p in bad}
    old = table.read_text().splitlines()
    for s in sorted(stems):
        print(s, *("%d" % sum(r.startswith(s + "\t") for r in rows) for rows in (old, new)))
    rows = [r for r in old if r.split("\t")[0] not in stems] + new
    rows.sort(key=lambda r: (r.split("\t")[:2], int(r.split("\t")[2].split("/")[0])))
    table.write_text("".join(r + "\n" for r in rows), newline="\n")


main()
