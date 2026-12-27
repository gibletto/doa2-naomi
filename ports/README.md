# Dead or Alive 2 (NAOMI) on Windows, Linux and the MiSTer

**AI Disclosure**:
Yes, this used Claude.

The arcade game's own C, from the decompilation in the folder above, compiled for a PC (and for the MiSTer's ARM with
the Pinedra GPU core), with a layer around it that does the job of the NAOMI board and Sega's libraries. It is not an
emulator.

**No game data is included.** The port reads your own MAME set `doa2m` (Millennium), as a .7z or a .zip, at each start.

The MiSTer has its own page, [MISTER.md](MISTER.md). [NETPLAY.md](NETPLAY.md) shows how to play online.

## Building

First set up the decompilation, in the folder above, with your ROM set as `roms/doa2m.7z` there, Python 3 with
numpy, and 7-Zip (on Windows, in Git Bash):

    python -m pip install numpy
    sh tools/setup.sh

That writes the data the game's C includes, from your ROMs. The compilers and SDKs that the decompilation's own build asks for
aren't needed here. Everything below is run from this folder (`ports`); with `-DDOA2_DECOMP=FOLDER` (or `DOA2_DECOMP` for the
scripts) the decompilation can be somewhere else.

The game keeps addresses in 32 bits, so every build is a 32-bit one. `-DDOA2_NETPLAY=ON` puts netplay in; without it there is no
NETPLAY page. Two sides can only play each other if they were built from the same source.

**Windows**: MSYS2 with `mingw-w64-i686-gcc`, `-cmake` and `-ninja`, Python 3 and SDL3. For SDL3, use MSYS2's
`mingw-w64-i686-sdl3` if it still has one, or else the `i686-w64-mingw32` folder from libsdl's
`SDL3-devel-VERSION-mingw.tar.gz`, named by `-DCMAKE_PREFIX_PATH=FOLDER`. In the MINGW32 shell:

    cmake -G Ninja -B build/win -DCMAKE_C_COMPILER=gcc -DDOA2_NETPLAY=ON
    ninja -C build/win

The program is `build/win/doa2.exe`. It needs `SDL3.dll` beside it, or MSYS2's `mingw32/bin` in the path.

**Linux** (32-bit x86) and the **MiSTer** are built in Docker, by toolchains that the scripts make from their Dockerfiles. The
first build downloads those (compilers, SDL3, MiSTer's own sources) and takes much longer than the next:

    DOA2_CMAKE=-DDOA2_NETPLAY=ON sh tools/linux/build.sh        build/linux/doa2
    sh tools/mister/build.sh                                    build/mister/doa2-pinedra, with netplay
    sh tools/mister/build-hps.sh                                build/mister/MiSTer_DOA2, which starts it

On Linux the game needs SDL3 for 32-bit programs (`libSDL3.so.0`, beside it or installed).

The packages, each with its `.sha256`, are made of builds that have the version in them: `-DDOA2_VERSION=0.1` on Windows, `DOA2_VERSION=0.1`
before the two scripts. `SOURCE_DATE_EPOCH` is the time that every file in them gets, so that the same source makes the same packages.
Version 0.1's is 27 December 2026, 00:00 UTC. For version 0.1 give the `export` line before the builds; the packages go into a folder `dist`:

    export DOA2_VERSION=0.1 SOURCE_DATE_EPOCH=1798329600
    sh tools/windows/package.sh 0.1 build/win dist              doa2-windows-0.1.zip
    sh tools/linux/package.sh 0.1 dist                          doa2-linux-0.1.tar.gz, with the game as an AppImage
    sh tools/mister/package.sh 0.1 dist                         doa2-mister-0.1.tar.gz, with doa2_setup.sh beside it

## Playing

[PLAYING.md](port/dist/PLAYING.md) has the keys, the menus and the settings for Windows and Linux. In short: put `doa2m.7z` or `doa2m.zip`
in a folder `roms` beside the program and start it, or name the set: `doa2 PATH/doa2m.7z`. The arrow keys move, A, S and D are free
(guard, and hold), punch and kick, 5 is coin, 1 is start, and F1 opens the menus.

## What isn't right yet

- **MiSTer**: now and then the graphics core stands still in the middle of a frame. It is reset and the game goes on, with the picture
  standing for about a quarter of a second. The cause isn't found.
- **MiSTer**: the heaviest scenes, a tag battle above all, show some frames late. It was tried on a 15 kHz CRT and over HDMI, not on a
  31 kHz monitor.
- Nothing has been compared with an arcade board's picture or sound. The fights were compared with an emulator, 779 matches of them, frame by
  frame, and came out the same.

## The profile

`profile = log` in `doa2.cfg` times each frame's parts and writes `doa2-profile.txt` beside the saves as the game ends or at F4: a table of the
last minute's medians and worst, and the 16 slowest frames. It has the build, the clocks, the stages and the fighters in it, no names, paths or
addresses. It never touches the game.

## Folders

- `port/game`: what is linked into the game's program
- `port/naomi`: the board, the ROM set and its cipher, the I/O board
- `port/nl`: Sega's NAOMI library; `port/render`: the PowerVR2's drawing; `port/snd`: the AICA and libsnd
- `port/sdl`: the PC front end; `port/mister`: the MiSTer's; `port/sys`: coroutines and division by zero
- `port/data`: the edits made to host copies of the game's modules; `port/tools`: the build's scripts
- `port/net`: netplay and the state it goes back to; `port/relay`: a relay that anyone can run
- `port/ext`: other people's libraries, with their licences
- `tools`: the Linux and MiSTer builds

## Licence

The port's code is under the GNU Affero General Public License, version 3 (`LICENSE`, at the top of the tree). `NOTICE.md` lists the parts that are others', with
their own licences. The game is its owner's, and nothing of it is here.
