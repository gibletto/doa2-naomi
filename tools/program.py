"""The arcade's program and what the tools that write C from it share: where it is, its named addresses, Tecmo's options."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASE = 0x0C020000
IMAGE = ROOT / "build" / "orig" / "main_m.bin"
# Tecmo's options (README.md): -speed, where Capcom had -size, and rounding toward zero
OPTIONS = ["-cpu=sh4", "-endian=little", "-fpu=single", "-round=zero", "-macsave=0", "-pic=0",
           "-optimize=1", "-speed", "-string=const", "-goptimize", "-nestinline=2",
           "-extra=a=400"]


def read_symbols():
    """{address: name} of symbols.txt and symbols_lib.txt"""
    rows = [line.split("#")[0].split() for f in ("symbols.txt", "symbols_lib.txt")
            for line in (ROOT / f).read_text().splitlines()]
    return {int(p[0], 16): p[1] for p in rows if p}
