#!/bin/sh
# usage: tools/licenses.sh FOLDER   the licences of the libraries in the program, for a package, into FOLDER, which is made
set -eu
to=${1:?usage: licenses.sh FOLDER}
ext=$(cd "$(dirname "$0")/.." && pwd)/port/ext
mkdir -p "$to"
cp "$ext/gekkonet/LICENSE" "$to/GekkoNet.txt"
cp "$ext/gekkonet/thirdparty/zpp/LICENSE" "$to/zpp_bits.txt"
cp "$ext/monocypher/LICENCE.md" "$to/Monocypher.txt"
cp "$ext/libchdr/LICENSE.txt" "$to/libchdr.txt"
cp "$ext/libchdr/deps/lzma-26.02/LICENSE" "$to/LZMA-SDK.txt"
# the comment at their tops, down to the licence's end
sed '/^ \*\/$/q' "$ext/sh4fpu/sh4fpu.c" > "$to/sh4fpu.txt"
sed -n '2,/^ \*\*\*.*\/$/p' "$ext/libchdr/deps/miniz-3.1.2/miniz.c" > "$to/miniz.txt"
