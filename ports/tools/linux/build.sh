#!/bin/sh
# usage: tools/linux/build.sh   (Linux, or Git Bash with Docker Desktop)
# The game for 32-bit x86 in Dockerfile's toolchain, into build/linux (DOA2_BUILD: another folder). DOA2_DECOMP: the decompilation (default: the
# tree around this one). DOA2_VERSION: a release's, such as 0.1, said in the commit's place. DOA2_IMAGE: a Docker image already made from the same Dockerfile.
set -eu
port=$(cd "$(dirname "$0")/../.." && pwd)
dec=$(cd "${DOA2_DECOMP:-$port/..}" && pwd)
image=${DOA2_IMAGE:-doa2-linux-i386}
out=${DOA2_BUILD:-$port/build/linux}
mkdir -p "$out"
[ -z "${DOA2_VERSION:-}" ] || version=-DDOA2_VERSION=$DOA2_VERSION
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
[ -n "${DOA2_IMAGE:-}" ] || docker build --platform linux/386 -q -t "$image" "$(host "$port/tools/linux")" > /dev/null
# setarch: cmake takes the processor from uname, which says x86_64 in a 32-bit container
MSYS_NO_PATHCONV=1 docker run --rm --platform linux/386 -v "$(host "$port"):/port" -v "$(host "$dec"):/decomp:ro" -v "$(host "$out"):/out" \
    -w /port "$image" setarch i686 sh -c \
    "cmake -S . -B /out -G Ninja -DCMAKE_PREFIX_PATH=/opt/sdl3 -DDOA2_DECOMP=/decomp ${version:-} ${DOA2_CMAKE:-} > /dev/null &&
     sh tools/ninja_check.sh /out -j${JOBS:-6} doa2"
