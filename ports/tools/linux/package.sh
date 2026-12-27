#!/bin/sh
# usage: tools/linux/package.sh VERSION OUTDIR   (Linux, or Git Bash with Docker Desktop)
# The Linux package, of build.sh's build with DOA2_VERSION=VERSION and netplay, made in the same toolchain:
# OUTDIR/doa2-linux-VERSION.tar.gz and its .sha256. As the Windows zip, with DoA2-i686.AppImage in place of doa2.exe and SDL3.dll
# (doa2, libSDL3.so.0 and libxkbcommon.so.0 in it). The game keeps its data, doa2.cfg and saves beside the AppImage.
# DOA2_BUILD and DOA2_IMAGE as build.sh has them. SOURCE_DATE_EPOCH: the files' time, else the commit's.
set -eu
port=$(cd "$(dirname "$0")/../.." && pwd)
if [ "${1:-}" != --inside ]; then
    v=${1:?usage: package.sh VERSION OUTDIR} out=${2:?usage: package.sh VERSION OUTDIR}
    build=${DOA2_BUILD:-$port/build/linux}
    grep -q "^DOA2_VERSION:[A-Z]*=$v\$" "$build/CMakeCache.txt" && grep -q "^DOA2_NETPLAY:[A-Z]*=ON" "$build/CMakeCache.txt" ||
        { echo "$build isn't a build of $v with netplay" >&2; exit 1; }
    lic=$port/LICENSE; [ -f "$lic" ] || lic=$port/../LICENSE    # the public tree has it at its root
    t=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct 2> /dev/null || echo 0)}
    mkdir -p "$out"
    host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
    MSYS_NO_PATHCONV=1 docker run --rm --platform linux/386 --network none -v "$(host "$port"):/port:ro" -v "$(host "$build"):/out" \
        -v "$(host "$(dirname "$lic")")/LICENSE:/LICENSE:ro" -v "$(host "$out"):/dist" "${DOA2_IMAGE:-doa2-linux-i386}" \
        sh /port/tools/linux/package.sh --inside "$v" "$t"
    exit
fi
v=$2 t=$3 name=doa2-linux-$2
stage=$(mktemp -d)
s=$stage/$name app=$stage/AppDir
cmake --install /out --prefix "$s" --strip > /dev/null
mkdir "$app"
mv "$s/doa2" "$s/libSDL3.so.0" "$app/"
# SDL's Wayland needs libxkbcommon, which SteamOS lacks in 32 bits; SDL loads it from its own folder first
cp -L /usr/lib/i386-linux-gnu/libxkbcommon.so.0 "$app/libxkbcommon.so.0"
ln -s doa2 "$app/AppRun"
cp "$port/tools/linux/doa2.desktop" "$app/doa2.desktop"
python3 -I "$port/port/tools/art.py" png256 "$app/doa2.png"
ln -s doa2.png "$app/.DirIcon"
chmod 755 "$app" "$app/doa2"
chmod 644 "$app/doa2.png" "$app/doa2.desktop" "$app/libSDL3.so.0" "$app/libxkbcommon.so.0"
env -u SOURCE_DATE_EPOCH mksquashfs "$app" "$stage/app.squashfs" -root-owned -noappend -comp zstd -all-time "$t" -mkfs-time "$t" -quiet > /dev/null
cat /opt/runtime-i686 "$stage/app.squashfs" > "$s/DoA2-i686.AppImage"
mkdir "$s/roms"
: > "$s/roms/PUT doa2m.zip OR doa2m.7z HERE.txt"
cp /LICENSE "$s/LICENSE.txt"
sh "$port/tools/licenses.sh" "$s/licenses"
cp /usr/share/doc/libxkbcommon0/copyright "$s/licenses/libxkbcommon.txt"
find "$s" -type d -exec chmod 755 {} +
find "$s" -type f -exec chmod 644 {} +
chmod 755 "$s/DoA2-i686.AppImage"
tar --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$t" -C "$stage" -cf "$stage/$name.tar" "$name"
gzip -9n < "$stage/$name.tar" > "/dist/$name.tar.gz"
(cd /dist && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")
ls -l "/dist/$name.tar.gz"
