#!/bin/sh
# usage: tools/windows/package.sh VERSION BUILD OUTDIR   (Git Bash, or MSYS2's MINGW32 shell; cmake and the compiler's strip in the path)
# The Windows package: OUTDIR/doa2-windows-VERSION.zip, and its .sha256: doa2.exe without its symbols (BUILD's has them, to
# read a crash by), SDL3.dll, PLAYING.md, NOTICE.md, the licences, and an empty roms folder with a note. BUILD: one made with
# -DDOA2_VERSION=VERSION and netplay. SOURCE_DATE_EPOCH: the files' time, else the commit's.
set -eu
v=${1:?usage: package.sh VERSION BUILD OUTDIR} build=${2:?} out=${3:?}
port=$(cd "$(dirname "$0")/../.." && pwd)
grep -q "^DOA2_VERSION:[A-Z]*=$v\$" "$build/CMakeCache.txt" && grep -q "^DOA2_NETPLAY:[A-Z]*=ON" "$build/CMakeCache.txt" ||
    { echo "$build isn't a build of $v with netplay" >&2; exit 1; }
t=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct 2> /dev/null || echo 0)}
export SOURCE_DATE_EPOCH="$t"      # strip writes it into doa2.exe, else the time of day
name=doa2-windows-$v
mkdir -p "$out"
s=$out/$name
[ ! -e "$s" ] || { echo "$s is there: another OUTDIR, please" >&2; exit 1; }     # nothing is removed here
cmake --install "$build" --prefix "$s" --strip > /dev/null
mkdir "$s/roms"
: > "$s/roms/PUT doa2m.zip OR doa2m.7z HERE.txt"
lic=$port/LICENSE; [ -f "$lic" ] || lic=$port/../LICENSE    # the public tree has it at its root
cp "$lic" "$s/LICENSE.txt"
sh "$port/tools/licenses.sh" "$s/licenses"
${PYTHON:-python} -I "$port/tools/zip.py" "$s" "$s.zip" "$t"
(cd "$out" && sha256sum "$name.zip" | sed 's/ \*/  /' > "$name.zip.sha256")
ls -l "$s.zip"
