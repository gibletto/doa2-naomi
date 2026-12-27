#!/bin/sh
# clock.sh [MHZ]   on the MiSTer: the ARM's clock in MHz as it is, and set to MHZ (800, 1000 or 1200) after that
# By Pinedra's library, as Pinedra Collection does it for a game; nothing said where that isn't installed.
lib=${PND_LIB:-/media/fat/pinedra/lib/libGL.so.1}
[ -f "$lib" ] || exit 1
python3 -c '
import ctypes, sys
lib = ctypes.CDLL(sys.argv[1])
was = lib.pnd_gl_cpu_mhz()
want = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else 0
if want in (800, 1000, 1200) and want != was:
    lib.pnd_gl_cpu_set(want)
print(was)' "$lib" "$@" 2> /dev/null
