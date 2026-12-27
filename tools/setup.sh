#!/bin/sh
# Make the files the builds need in build/ from the ROM set, roms/doa2m.7z (read in place, nothing unpacked):
#   build/orig/  the program, decrypted and checked, and three headers for src/lib/libam: the I/O controller's
#                program and ID, and the boot ROM's copyright text
#   build/gen/   the data that Tecmo's own tools had made, as C: the camera's (tools/camgen.py), the storyboards' and the
#                lights' (tools/contegen.py), stage 21's collision maps (tools/hitgen.py), two pictures (tools/yeargen.py)
#                and the meshes of the characters' moving parts (tools/partgen.py)
set -e
cd "$(dirname "$0")/.."
PY=${PYTHON:-python}
$PY tools/doa2rom.py
$PY tools/camgen.py
$PY tools/contegen.py
$PY tools/hitgen.py
$PY tools/yeargen.py
$PY tools/partgen.py
