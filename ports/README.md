# Ports

**AI Disclosure**:
Yes, this used Claude.

Dead or Alive 2 on PC (Windows and Linux) and MiSTer. The ports play the NAOMI arcade game, the version called *Millennium* (MAME's
`doa2m`).

It's not an emulator. The decompiled game in the rest of this repository is compiled for each machine, and the port does the job of
the arcade board and Sega's libraries around it. A lot of that started out as the Capcom vs. SNK 2 port's code.

To play on Windows, unzip a release, put `doa2m.zip` or `doa2m.7z` in `roms` next to `doa2.exe`, and run it.
[PLAYING.md](port/dist/PLAYING.md) has the keys and settings. Linux works the same way, with the `.AppImage`. The MiSTer has its own
guide, [MISTER.md](MISTER.md). [NETPLAY.md](NETPLAY.md) shows how to play online.

**No game data is included.** You need your own copy of MAME's `doa2m` set, as a .zip or a .7z. It is read at each start, and nothing is
unpacked to the disk.

## How it fits together

- `CMakeLists.txt` compiles the decompilation's C into one object with one global name. `port/game/program.c` stands around it.
- `port/tools/host_copy.py` makes the host's copies of the game's modules, with the few edits that `port/data` lists.
  `port/tools/gen_host.py` finds what the program uses that nothing defines, and gives it its place in the program from the ROMs.
  `port/tools/net_id.py` makes the id by which two builds know that they are the same.
- `port/naomi/` is the arcade board: it reads the ROM set, decrypts the program, puts main RAM at its arcade address, and has the
  I/O board, the backup memory and the game's tasks.
- `port/nl/` does the job of Sega's NAOMI library, up to the lists that the graphics chip would get.
- `port/snd/` is the sound: the sound CPU running the game's own driver, and the chip's channels and DSP.
- `port/render/` has the renderers: the GPU one (`rd_gpu.c`), OpenGL (`rd_gl1.c`) and software (`rd_soft.c`).
- `port/sdl/` is the PC front end, `port/mister/` the MiSTer's.
- `port/sys/` runs the game's tasks as coroutines and makes a division by zero give 0, like the original compiler's code did.
- `port/net/` is netplay ([NETPLAY.md](NETPLAY.md)): rollback or delay-based, between the PC, Linux and the MiSTer. `port/relay/`
  is the relay a host can go through.
- `port/ext/` has other people's libraries, with their licences. [NOTICE.md](NOTICE.md) lists all that isn't ours.

## PC (Windows, MSYS2 mingw32)

It's 32-bit, because the game keeps addresses in 32 bits. You need `mingw-w64-i686-gcc`, `-cmake`, `-ninja`, Python 3 and SDL3. For
SDL3, use MSYS2's `mingw-w64-i686-sdl3` if it still has one, or else the `i686-w64-mingw32` folder from libsdl's
`SDL3-devel-VERSION-mingw.tar.gz`, passed as `-DCMAKE_PREFIX_PATH=FOLDER`. A build needs neither the ROM set nor the decompilation's
own compilers. From this folder, in the MINGW32 shell:

    cmake -G Ninja -B build/win -DCMAKE_C_COMPILER=gcc -DDOA2_NETPLAY=ON
    ninja -C build/win
    build/win/doa2 [the set, or the folder it is in]

`SDL3.dll` has to be beside the program or in the path. `cmake --install build/win --prefix FOLDER` makes a folder to play from, with the
program, the DLL and `PLAYING.md` (from `port/dist`).

Build options:

- `-DDOA2_NETPLAY=ON`: with netplay. Two sides can only play each other if they were built from the same source.
- `-DDOA2_VERSION=0.1`: the version that the program says it is; without it, the commit
- `-DDOA2_DECOMP=FOLDER`: use a checkout of the decompilation somewhere else

The game writes `doa2.cfg` on its first start, with every setting in it commented out at its default. PLAYING.md covers them.

Each time it starts, the game checks GitHub for a newer release. When there is one, it offers to update itself, and F1 shows it too; the
release is checked against its signature before it's installed (`port/sdl/update_install.c`). That needs a version and the public key
(`port/dist/update_key.pub`) in the build; without the key it opens the releases page. `update_check = off` turns the check off. PLAYING.md's
Updates has the rest.

It runs at the arcade board's speed by default (59.79 frames a second), whatever your monitor's refresh rate. The picture is drawn on
the GPU through SDL_GPU (Direct3D 12 or Vulkan). If that can't start, the game falls back to OpenGL, and then to software at 640 by 480.

The test switches, in the environment (`port/sdl/main_sdl.c` and `script.c` have the rest):

- `DOA2_FRAMES=n`: stop after n frames
- `DOA2_HIDDEN=1`: no window; drawn in software unless `DOA2_RENDERER` names another
- `DOA2_TURBO=1`: run as fast as it can
- `DOA2_INPUT=FILE`: the controls, in lines of `FRAME COUNT NAMES` (`coin`, `test`, `p1.start`, `p2.up`, `p1.b1` and so on)
- `DOA2_SHOTS=600,700-800/10`: save those frames' pictures in the folder `DOA2_OUT`
- `DOA2_SUMS=FILE`: a line of checksums for each frame, to compare two builds by
- `DOA2_WAV=FILE`: record the sound
- `DOA2_SAVE=FOLDER`: where the settings and the backup are kept; empty for nowhere
- `DOA2_CLOCK=seconds`: fix the clock (UTC)

`profile = log` in `doa2.cfg` times each frame's parts, and writes the last minute's medians, worst and slowest frames to
`doa2-profile.txt` beside the saves when the game ends or at F4. There are no names, paths or addresses in it.

### Controls

The keyboard:

|                     | Player 1 | Player 2 |
|---------------------|----------|----------|
| move                | arrows   | I J K L  |
| free, punch, kick   | A S D    | R T Y    |
| start               | 1        | 2        |
| coin                | 5        |          |

The first controller plugged in is player 1's and the second is player 2's. Buttons are named by their position, with the Xbox
letter after:

| Button                        |                   |
|-------------------------------|-------------------|
| d-pad, left stick             | move              |
| West (X), North (Y), East (B) | free, punch, kick |
| Start                         | start             |
| Back                          | coin              |

Free is the game's own name for its third button: it guards, and with a direction it holds. F1, or Back with the right shoulder held,
opens the menus over the paused game, with the controls, the settings, the picture, the sound and netplay. PLAYING.md has the other keys.

## Linux (32-bit x86)

This is the PC build for Linux, for a Steam Machine or any x86-64 system with 32-bit libraries. It's built in
`tools/linux/Dockerfile`'s image, on Linux or in Git Bash with Docker Desktop. The first build makes the image and takes much
longer than the next:

    DOA2_CMAKE=-DDOA2_NETPLAY=ON sh tools/linux/build.sh

That makes `build/linux/doa2`, which needs `libSDL3.so.0` beside it or installed. `tools/linux/relay.sh VERSION OUTDIR` builds the
netplay relay as one static 64-bit file.

## MiSTer

The game runs on the MiSTer's ARM CPU, with Pinedra GPU's core SPEC VR2 drawing the picture. [MISTER.md](MISTER.md) is the player's
guide, and [tools/mister/README.md](tools/mister/README.md) says what the scripts do. On Linux, or in Git Bash with Docker Desktop:

    sh tools/mister/build.sh          build/mister/doa2-pinedra, the game, with netplay
    sh tools/mister/build-hps.sh      build/mister/MiSTer_DOA2, which starts it

## The packages

GitHub makes them all, and the release, from a version tag such as 0.1.1 (`.github/workflows/release.yml`). By hand, the three builds are
made with the version in them (`-DDOA2_VERSION` on Windows, `DOA2_VERSION` in the environment for the scripts), and then:

    sh tools/windows/package.sh VERSION build/win OUTDIR      doa2-windows-VERSION.zip
    sh tools/linux/package.sh VERSION OUTDIR                  doa2-linux-VERSION.tar.gz, with the game as an AppImage
    sh tools/mister/package.sh VERSION OUTDIR                 doa2-mister-VERSION.tar.gz, with doa2_setup.sh beside it

Every file in them gets the commit's time, or `SOURCE_DATE_EPOCH` where that is set, so that the same source and tools make the same
package. Version 0.1's is 1798329600.

## Which game it runs

Only *Millennium*, MAME's `doa2m`. The older sets, `doa2` and `doa2a`, are other programs and don't run here. The set is looked for in the first of
these that's given: the command line, `DOA2_ROM`, `rom =` in `doa2.cfg`, then `roms` beside the program. If it isn't there, the
game's window says what it needs and where to put it.

The picture and the sound haven't been compared with an arcade board's.
