#!/bin/sh
# /media/fat/games/doa2/doa2-pinedra: the game on Pinedra GPU SPEC VR2, as the DOA2 wrapper starts it on the core loaded
# as "DOA2 Pinedra"; settings from env.txt beside it, NAME=value a line
cd "$(dirname "$0")" || exit 1
# the ARM at 1000 MHz while the game runs, by Pinedra's library, and put back when it ends; 800 in env.txt: left as it is
DOA2_CPU_MHZ=1000
# whole frames, as fast as the core's other way, fields of half the lines; "auto" in env.txt: those on an interlaced screen
export PND_VR2_SHOW="${PND_VR2_SHOW:-whole}"
if [ -f env.txt ]; then
    set -a
    . ./env.txt
    set +a
fi
# the MAME set from a USB drive's or a network share's games/doa2/roms before the SD card's, as MiSTer's cores look for
# their games, unless env.txt (DOA2_ROM) says where it is
if [ -z "$DOA2_ROM" ]; then
    DOA2_ROM=roms
    for m in /media/usb0 /media/usb1 /media/usb2 /media/usb3 /media/usb4 /media/usb5 /media/network /media/fat/cifs; do
        if timeout 10 ls "$m/games/doa2/roms" 2> /dev/null | grep -iqE '^doa2m\.(zip|7z)$'; then
            DOA2_ROM=$m/games/doa2/roms
            break
        fi
    done
fi
was=/tmp/doa2-clock.was
if [ "$DOA2_CPU_MHZ" = 1000 ]; then
    now=$(sh bin/clock.sh 1000)
    # one left by a run that was cut short is the true one
    [ -s "$was" ] || [ -z "$now" ] || echo "$now" > "$was"
fi
pid=
trap '[ -z "$pid" ] || kill -TERM "$pid" 2> /dev/null' TERM INT HUP
bin/doa2-pinedra "$DOA2_ROM" &
pid=$!
wait "$pid"
code=$?
while kill -0 "$pid" 2> /dev/null; do      # a signal ended the wait, not the game
    wait "$pid"
    code=$?
done
# one that was killed could not give back what it holds in the core: the OSD's option (0x68 and its tag, "VSync follows")
# and the refresh rate (0x70, its tag at 0x7C)
if [ "$code" != 0 ] && [ "$(cat /tmp/CORENAME 2> /dev/null)" = "DOA2 Pinedra" ]; then
    devmem 0x3100006C 32 0 2> /dev/null
    devmem 0x3100007C 32 0 2> /dev/null
fi
if [ -s "$was" ]; then
    sh bin/clock.sh "$(cat "$was")" > /dev/null
    rm -f "$was"
fi
exit $code
