"""The checks a machine without the ROM set, Hitachi's compiler and Sega's libraries can make on the program's source
(GitHub's runners have none of them): each object that doa2.sub and the libraries' .sub files name has one source, or a
tool that writes it from the ROM set; each file of source is linked; each header that is included is there; the tables of addresses are in order and agree with
each other; each Python tool compiles; and nothing in the
tree looks like game data. That the program comes out as the arcade's is for build.bat to say.

usage: python3 -I .github/tree_check.py   (from anywhere)
"""
import py_compile
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# what tools/setup.sh writes from the ROM set: a module and its tool; the headers
MADE = {"camera_data": "camgen.py", "camera_place": "camgen.py", "conte_data": "contegen.py", "light_data": "contegen.py",
        "year_tex": "yeargen.py"}
MADE_HEADERS = re.compile(r"part/\w+\.h|stg21_hit\.h|nla6149(id)?\.h|boot_text\.h")
TABLES = {"symbols.txt": r"[0-9A-F]{8} \w+.*", "symbols_lib.txt": r"[0-9A-F]{8} \w+.*",
          "functions.tsv": r"[0-9A-F]{8}\t[0-9A-F]+", "pointers.tsv": r"[0-9A-F]{8}\t[0-9A-F]{8}"}
DATA = (".bin", ".ic", ".chd", ".gdi", ".cdi", ".iso", ".cue", ".zip", ".7z", ".raw", ".bmp", ".adx", ".afs", ".pvr", ".mot",
        ".apv", ".lib", ".obj", ".abs", ".exe", ".dll")
BIG = 2 << 20
# the program: its start, the end of its initialised data and that of all its data
BASE, END, TOP = 0x0C020000, 0x0C217D88, 0x0C377060


def committed():
    """the files a commit would take: git's tracked and new ones, less what .gitignore keeps out"""
    try:
        out = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "-z"], cwd=ROOT, capture_output=True,
                             check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        sys.exit("tree_check.py needs git and the tree's .git")
    return [ROOT / n for n in out.decode().split("\0") if n and (ROOT / n).is_file()]


def lines(path, comment):
    return [s for s in path.read_text(encoding="utf-8").splitlines() if s.strip() and not s.startswith(comment)]


def link(errors):
    """the objects that the link and the libraries name, and how many modules they take from the SDKs"""
    subs = [ROOT / "doa2.sub", *sorted(ROOT.glob("src/lib/*/*.sub"))]
    sources = {}
    for p in sorted([*ROOT.glob("src/*"), *ROOT.glob("src/lib/*/*")]):
        if p.suffix in (".c", ".src"):
            sources.setdefault(p.stem, []).append(p.relative_to(ROOT).as_posix())
    objects, modules = {}, set()
    for sub in subs:
        name = sub.relative_to(ROOT).as_posix()
        text = "\n".join(lines(sub, ";"))
        for obj in re.findall(r"build\\obj\\(\w+)\.obj", text):
            if obj in objects:
                errors.append(f"{name}: {obj}.obj is in {objects[obj]} too")
            objects[obj] = name
        for lib, names in re.findall(r"build\\sdk\\\d\\(\w+)\.lib\(([^)]*)\)", text):
            modules |= {(lib.lower(), n.strip()) for n in names.split(",")}
        for lib in re.findall(r"^library build\\lib\\(\w+)\.lib", text, re.M):
            if not any(s.stem == lib for s in subs):
                errors.append(f"{name}: no {lib}.sub makes {lib}.lib")
    for obj, name in objects.items():
        tool = MADE.get(obj)
        if tool:
            if obj not in (ROOT / "tools" / tool).read_text(encoding="utf-8"):
                errors.append(f"{name}: tools/{tool} doesn't write {obj}")
        elif len(sources.get(obj, ())) != 1:
            errors.append(f"{name}: {obj}.obj has {' and '.join(sources.get(obj, ())) or 'no source'}")
    errors += [f"{p}: nothing links it" for obj, paths in sources.items() if obj not in objects for p in paths]
    return len(objects), len(modules)


def includes(errors):
    for p in sorted([*ROOT.glob("src/*.c"), *ROOT.glob("src/lib/*/*.[ch]"), *ROOT.glob("include/*.h")]):
        for h in re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', p.read_text(encoding="latin-1"), re.M):
            if not MADE_HEADERS.fullmatch(h) and not (ROOT / "include" / h).is_file() and not (p.parent / h).is_file():
                errors.append(f"{p.relative_to(ROOT).as_posix()}: no {h}")


def tables(errors):
    """symbols.txt and symbols_lib.txt, functions.tsv and pointers.tsv"""
    at = len(errors)
    rows = {}
    for name, row in TABLES.items():
        if not (ROOT / name).is_file():
            errors.append(f"no {name}")
            continue
        rows[name] = lines(ROOT / name, "#")
        errors += [f"{name}: {s[:80]}" for s in rows[name] if not re.fullmatch(row, s)]
    if len(errors) > at:
        return
    routines, pointers = ([tuple(int(x, 16) for x in s.split()) for s in rows[n]] for n in ("functions.tsv", "pointers.tsv"))
    for name, table in ("functions.tsv", routines), ("pointers.tsv", pointers):
        errors += [f"{name}: {b[0]:08X} after {a[0]:08X}" for a, b in zip(table, table[1:]) if b[0] <= a[0]]
        errors += [f"{name}: {a:08X} isn't in the program" for a, _ in table if not BASE <= a < END]
    errors += [f"functions.tsv: {a:08X} runs into {b:08X}" for (a, size), (b, _) in zip(routines, routines[1:]) if a + size > b]
    errors += [f"pointers.tsv: {v:08X}, at {a:08X}, isn't in the program" for a, v in pointers if a & 3 or not BASE <= v < TOP]
    starts, code = {a for a, _ in routines}, routines[-1][0]
    named = {int(s.split()[0], 16) for n in ("symbols.txt", "symbols_lib.txt") for s in rows[n]}
    named = {a for a in named if a <= code}
    # a name in the code may be a second way into a routine, or one that the finder misses: 1 in 39 of them
    if len(named & starts) < 0.95 * len(named):
        errors.append(f"functions.tsv has only {len(named & starts)} of the {len(named)} places in the code that symbols.txt names")


def main():
    errors = []
    objects, modules = link(errors)
    includes(errors)
    tables(errors)
    tools = sorted({*ROOT.glob("tools/**/*.py"), *ROOT.glob(".github/*.py"), *ROOT.glob("ports/port/tools/*.py"),
                    *ROOT.glob("ports/tools/**/*.py")})
    with tempfile.TemporaryDirectory() as tmp:
        for t in tools:
            try:
                py_compile.compile(str(t), cfile=str(Path(tmp) / "t.pyc"), doraise=True)
            except py_compile.PyCompileError as e:
                errors.append(f"{t.relative_to(ROOT).as_posix()}: {e.msg.strip()}")
    files = committed()
    for p in files:
        name = p.relative_to(ROOT).as_posix()
        if p.suffix.lower() in DATA or re.fullmatch(r"\.ic\d+s?", p.suffix.lower()):
            errors.append(f"{name}: a data file")
        elif p.stat().st_size > BIG:
            errors.append(f"{name}: {p.stat().st_size >> 20} MB")
    for e in errors:
        print(e)
    print(f"{objects} objects from source, {modules} modules from the SDKs' libraries, {len(tools)} Python tools, "
          f"{len(files)} files: {f'{len(errors)} problems' if errors else 'all right'}")
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()
