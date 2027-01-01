#!/bin/sh
# usage: tools/mister/package.sh VERSION OUTDIR   (Git Bash)
# The MiSTer package: OUTDIR/doa2-mister-VERSION.tar.gz (files below /media/fat, with games/doa2/MANIFEST) and
# doa2_setup.sh beside it, which installs it. PND_EXE: the game (build/mister/doa2-pinedra); WRAPPER: MiSTer_DOA2
# (build-hps.sh's, in build/mister), which must be the one built and tried on a MiSTer; WRAPPER_SHA: another's sha256.
set -e
v=${1:?usage: package.sh VERSION OUTDIR} out=${2:?usage: package.sh VERSION OUTDIR}
port=$(cd "$(dirname "$0")/../.." && pwd)
exe=${PND_EXE:-$port/build/mister/doa2-pinedra} wrapper=${WRAPPER:-$port/build/mister/MiSTer_DOA2}
name=doa2-mister-$v
sha=${WRAPPER_SHA:-b45ef1db5d237bb9ea57308358e1c2d1635a89afe77448f6cfdc2344e79cb913}
t=$(sh "$port/tools/when.sh")
grep -q "netplay on" "$exe" || { echo "$exe is a build without netplay: not what a player gets" >&2; exit 1; }
[ -s "$wrapper" ] || { echo "$wrapper is missing or empty: no package" >&2; exit 1; }
is=$(sha256sum < "$wrapper" | cut -c1-64)
[ "$is" = "$sha" ] || { echo "$wrapper isn't the wrapper to ship: its sha256 is $is, not $sha: no package" >&2; exit 1; }
s=$out/$name
[ ! -e "$s" ] || { echo "$s is there: another OUTDIR, please" >&2; exit 1; }       # nothing is removed here
mkdir -p "$s/games/doa2/bin" "$s/games/doa2/licenses/MiSTer_DOA2/source" "$s/_Other" "$s/Scripts"
cp "$wrapper" "$s/MiSTer_DOA2"
cp "$exe" "$s/games/doa2/bin/doa2-pinedra"
cp "$port/tools/mister/clock.sh" "$s/games/doa2/bin/clock.sh"
cp "$port/port/mister/doa2-pinedra.sh" "$s/games/doa2/doa2-pinedra"
cp "$port/MISTER.md" "$s/games/doa2/README.md"
lic=$port/LICENSE; [ -f "$lic" ] || lic=$port/../LICENSE    # the public tree has it at its root
cp "$lic" "$s/games/doa2/licenses/LICENSE.txt"
cp "$port/NOTICE.md" "$s/games/doa2/licenses/NOTICE.md"
sh "$port/tools/licenses.sh" "$s/games/doa2/licenses"
mkdir "$s/games/doa2/licenses/pinedra-port-kit"
cp "$port/port/mister/vr2/COPYING.LESSER" "$port/port/mister/vr2/COPYING" "$port/port/mister/vr2/NOTICE.md" "$s/games/doa2/licenses/pinedra-port-kit/"
cp "$port/tools/mister/agpl/LICENSE" "$port/tools/mister/agpl/NOTICE.md" "$s/games/doa2/licenses/MiSTer_DOA2/"
w=$port/tools/mister/agpl/wrapper
cp "$w/doa2_wrapper.cpp" "$w/doa2_joy_shm.h" "$w/Makefile.doa2" "$w/"*.patch "$s/games/doa2/licenses/MiSTer_DOA2/source/"
cp "$port/tools/mister/build-hps.sh" "$s/games/doa2/licenses/MiSTer_DOA2/source/"
cp "$port/tools/mister/doa2_setup.sh" "$s/Scripts/"
printf '%s\n' '<mistergamedescription>' '  <rbf>pinedra/vr2core/Pinedra SPEC VR2</rbf>' \
    '  <setname same_dir="1">DOA2 Pinedra</setname>' '</mistergamedescription>' > "$s/_Other/DOA2 (Pinedra).mgl"
echo "$v" > "$s/games/doa2/VERSION"
(cd "$s" && find . -type f ! -path ./games/doa2/MANIFEST | sed 's|^\./||' | LC_ALL=C sort |
    while IFS= read -r f; do sha256sum "$f"; done | sed 's/ \*/  /' > games/doa2/MANIFEST)
# every file with the commit's time (or SOURCE_DATE_EPOCH), so one commit makes the same package; and the same modes from
# Linux, whatever its checkout had (Git Bash's chmod does nothing: there a script shows as 755 and all else as 644, the same)
find "$s" -type f -exec chmod 644 {} +
chmod 755 "$s/Scripts/doa2_setup.sh" "$s/games/doa2/bin/clock.sh" "$s/games/doa2/doa2-pinedra" "$s/games/doa2/licenses/MiSTer_DOA2/source/build-hps.sh"
tar --sort=name --owner=0 --group=0 --numeric-owner --mode='u+rwX,go+rX,go-w' --mtime="@$t" \
    -C "$s" -cf "$out/$name.tar" .
gzip -9nf "$out/$name.tar"
cp "$port/tools/mister/doa2_setup.sh" "$out/doa2_setup.sh"
(cd "$out" && sha256sum "$name.tar.gz" doa2_setup.sh | sed 's/ \*/  /' > "$name.sha256")
ls -l "$out/$name.tar.gz" "$out/doa2_setup.sh"
