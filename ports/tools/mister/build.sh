#!/bin/sh
# usage: tools/mister/build.sh   (Linux, or Git Bash with Docker Desktop)
# The MiSTer's game in Dockerfile's toolchain, into build/mister: doa2, doa2-pinedra without its symbols, vr2_bench and snd_bench.
# As the player gets it: with netplay. The log's first line says so, and package.sh takes no other.
# DOA2_BUILD: another folder for it. DOA2_DECOMP: the decompilation (default: the tree around this one). DOA2_CMAKE:
# more options for cmake (a test's build). DOA2_VERSION: a release's, such as 0.1, said in the commit's place. DOA2_IMAGE: a Docker image already made from the same Dockerfile.
set -eu
port=$(cd "$(dirname "$0")/../.." && pwd)
dec=$(cd "${DOA2_DECOMP:-$port/..}" && pwd)
image=${DOA2_IMAGE:-doa2-mister-gcc}
out=${DOA2_BUILD:-$port/build/mister}
mkdir -p "$out"
id=-DDOA2_BUILD=$(git -C "$port" describe --always --dirty 2>/dev/null || echo unknown)
[ -z "${DOA2_VERSION:-}" ] || id=-DDOA2_VERSION=$DOA2_VERSION
host() { (cd "$1" && { pwd -W 2>/dev/null || pwd; }); }
[ -n "${DOA2_IMAGE:-}" ] || docker build -q -t "$image" "$(host "$port/tools/mister")" > /dev/null
MSYS_NO_PATHCONV=1 docker run --rm -v "$(host "$port"):/port" -v "$(host "$dec"):/decomp:ro" -v "$(host "$out"):/out" -w /port "$image" sh -c \
    "cmake -S . -B /out -G Ninja -DCMAKE_TOOLCHAIN_FILE=port/cmake/mister.cmake -DDOA2_DECOMP=/decomp $id -DDOA2_NETPLAY=ON ${DOA2_CMAKE:-} > /dev/null &&
     sh tools/ninja_check.sh /out -j${JOBS:-6} doa2 vr2_bench snd_bench &&
     arm-linux-gnueabihf-strip -o /out/doa2-pinedra /out/doa2"
