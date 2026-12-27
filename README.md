# Dead or Alive 2 - NAOMI program source

**AI Disclosure**:
Yes, this used Claude.
The names of the routines, files and fields are ours: the arcade's program has none of Tecmo's in it, and some of ours
are guesses. The characters, stages and data files have the game's own names.

## What this is

This is the program of the arcade game *Dead or Alive 2* (Tecmo, 1999-2000, for Sega's NAOMI board), turned back into
C source code. It builds the version called *Millennium* (MAME's `doa2m`), and it comes out exactly the same, byte for
byte, as the one on the cartridge:

```
build/doa2.bin   2,063,872 bytes   sha1 d40d11baf5f7bfcce6a02898612065b06faaee93   the game's program, decrypted
```

All of the game's 2,401 routines are here: 2,387 in C, and 14 in assembler (the start-up and the task switch), which
were assembler to begin with. Nothing is copied out of the arcade's program to fill a gap, and there's no game data here.

MAME's two other sets, `doa2` and `doa2a`, are other builds of the game. About 2,090 of the 2,401 routines are the same in
each, but nothing here builds them yet.

The same C runs on other machines too. `ports/` builds Windows, Linux and MiSTer versions, which play from your own ROM
set.

It follows the Marvel vs. Capcom 2 and Capcom vs. SNK 2 decomps, which are for the same arcade board and compiler. It
borrows their layout, style and tools. The games themselves share no code but Sega's.

## Choose your version

To build an exact copy of the original program: [Building](#building). That needs Windows, Hitachi's compiler and Sega's
SDK libraries. We can't include those here, but the section says where to find them.

To play the game on another machine, build a port:

- PC (Windows) and Linux: [ports/README.md](ports/README.md), with the keys and settings in
  [PLAYING.md](ports/port/dist/PLAYING.md)
- MiSTer: [ports/MISTER.md](ports/MISTER.md). It needs Pinedra GPU, which you install first.

The ports only need their own tools, which ports/README.md lists. The [releases](../../releases) have them ready to play.
[ports/NETPLAY.md](ports/NETPLAY.md) is about playing online.

## Building

The program is on the cartridge encrypted. The build decrypts it from your own ROM set, and takes from it the data that
Tecmo's own tools had made (camera moves, storyboards, meshes), which isn't in this repository.

You need:

- Windows (the compiler's tools are Windows programs)
- Python 3 with numpy (`python -m pip install numpy`), 7-Zip, and Git for Windows for its shell, with `python` and `7z` on
  the `PATH`
- your own ROM set, MAME's `doa2m`, as a .7z
- these files from Sega's SDKs

From the item `NaomiSDK` on the Internet Archive:

- `archive/hitachi/pcv51r08.zip` - the compiler, sha1 104e78c75f83a70b023850daa1ea3b729e852ab2
- `archive/hitachi/pcv5r31.zip` - an older release, for most of the NAOMI libraries, sha1
  f94fc027a71d3931177cfe111cb89258ce1810bf
- `archive/hitachi/pcv5r28.zip` - an older one still, for libline and one module of libnaomi, sha1
  fb6c49b2c8dba63e26ea59f41bdda080f4872217
- `archive/naomi/libwin.zip` - Sega's NAOMI libraries, sha1 a8723959364f9793d0185a73889d64706108b2d1

From the item `dc_sdks` (the Dreamcast SDK, whose libraries the NAOMI shares):

- "Dreamcast SDK Sega Library Ver.1.42J.zip", sha1 45210ebe635f9e6870a98004b6383859d45456c7: a CD image with an installer.
  You need the folder with `shinobi.lib` and `sh4nlfzz.lib`. A later version's won't do.
- "Sega Katana Development Software - Release 9.zip", sha1 a8b0d630851bd90b39dceb65cd2957bd13208383: a CD
  image with an installer too. You need its `Lib` folder.

And SHC 5.1 Release 04, for the graphics driver, Kamui2. We haven't found it in either item. Its `shc.exe` has the sha1
d56dc91d60e3843a024a8287d684c19cade3d26d.

It has to be these exact versions. Any other compiler or library builds different code.

Then:

1. Put your `doa2m.7z` in `roms/`, with its files at the top of the archive (`doa2verm.ic22` is the program's chip).
   A set that also has the clones, in folders `doa2` and `doa2a`, is fine.
2. Unpack the rest and tell the build where it is. `SHC` is the compiler's `bin` folder, the next three are the other
   releases', and `SDK_LIBS` is three library folders, in this order:

       set SHC=C:\pcv51r08\bin
       set SHC_5_1R04=C:\pcv51r04\bin
       set SHC_5_0R31=C:\pcv5r31\bin
       set SHC_5_0R28=C:\pcv5r28\bin
       set SDK_LIBS=C:\sl142j\Lib;C:\KATANA_R9\Lib;C:\libwin\lib

   You can also set `PYTHON` if Python isn't just `python`.
3. Run `sh tools/setup.sh` once, in Git Bash. It decrypts the program and writes the data it needs to `build/`.
4. Run `build.bat` (or `make`). With `make`, putting the variables on its command line works better, especially when you
   run MSYS2's make from another shell:

       make SHC="$SHC" SHC_5_1R04="$SHC_5_1R04" SHC_5_0R31="$SHC_5_0R31" SHC_5_0R28="$SHC_5_0R28" SDK_LIBS="$SDK_LIBS"

It builds `build/doa2.bin` and prints its SHA-1. To check your own files:

    doa2verm.ic22              sha1 225cd3e5dd5f21facf0a1d5e66fa17db8497573d
    shinobi.lib    1.42J       sha1 3c49e315a3d74a5a851efae255211920369579f2
    sh4nlfzz.lib   1.42J       sha1 ca2c6ed2e5343b3a54f885b3064017ecafe0b796
    Kamui2.lib     Release 9   sha1 1f23a2b028166a560d7a1448be34712459202669
    sh4nlfzz.lib   Release 9   sha1 8698f30bfe8a60b134ce2b088d091a060f395bfb

## Things that were learned on the way

- **The big routines were the hard ones.** Tecmo's are 345 bytes on average, three times Capcom's of the same time, and
  the more a routine holds, the more ways there are to give out its registers.
- **Tecmo compiled for speed.** Loops are unrolled everywhere. Capcom's games for the same board were built for size.
- **The developers' paths are still in there.** The program finds its files by names such as `c:/doa2/bin/kasumi.mot`.
  That and the texts on the screen are all that's left of them.
- **Files disagreed about each other's routines.** Some modules were compiled with another idea of what a routine takes
  or returns, and one of the camera's bugs comes from just that. The source keeps the game's bugs, as the arcade's bytes
  have them.
- **Some matches need a line that does nothing.** 39 routines have one, marked `/* forced */`. Tecmo
  probably didn't write them, and nobody has found a more natural way yet, so they're a good place to start helping.
- **Not every library used the same compiler.** A file called `shc` in a library's folder names the release it needs.

## Layout

    src/           game code, a file for each of Tecmo's modules
    src/lib/       the modules of Sega's libraries that the SDKs have no matching version of (see Sega's libraries)
    include/       headers
    doa2.sub       link order and section addresses
    functions.tsv  where each routine of the program starts, and its size
    pointers.tsv   the words of the program that hold addresses, and those addresses, which a port needs to load the
                   program's data. Both files are addresses only, with no game data in them
    symbols.txt    every named address of the game's part of the program (symbols_lib.txt: of Sega's)
    tools/         setup.sh, and what it and the build run: they read your ROM set
    roms/          your ROM set goes here
    ports/         the ports

The fighters' code is in `pl*.c`: what they do in `plmain.c` and `plmove.c`, the hit test in `plhit.c`, their skeletons and
motions in `plskel.c`, `plbone.c` and `plmotion.c`, their drawing in `pldraw.c`. `command.c` and `cmdmain.c` read the pads,
`com.c` plays for the computer, `cam*.c` is the camera, and each stage has its own `stgNN.c`. `game.c`, `select.c`,
`fight.c`, `judge.c` and `ending.c` take a game from start to end, and `hud.c` and `font.c` draw over the picture.

## Names

The program names none of its routines or source files. So names come from these places:

- **The game's own text.** Characters, stages and data files, from the paths and the texts on the screen.
- **Sega's SDKs.** The library routines have Sega's names.
- **What the code does.** Everything else. A field we don't understand yet is called `unk_` plus its offset.

Where one source file ends and the next begins is worked out from the code too, and some of those borders are guesses.
How Tecmo's source looked can't be proved, only that this one gives the same bytes.

## Compiler

The same C can come out as different machine code with another compiler version or other options. These build the game's
part exactly:

    -cpu=sh4 -endian=little -fpu=single -round=zero -macsave=0 -pic=0 -optimize=1 -speed -string=const -goptimize -nestinline=2 -extra=a=400

Everything here builds to the exact bytes, and nothing gets patched afterwards. The few assembler files (`.src`) were
written in assembler to begin with.

## Sega's libraries

This part is for anyone taking apart another NAOMI game of 1999.

A NAOMI game also has Sega's libraries built into it: the graphics driver, the system library, the NAOMI libraries and the
compiler's own run-time. 201 of their modules in this game come straight from the SDKs above. The catch is that most of
the others are older than any SDK we found. Their versions are still in the program:

    NAOMI LIBRARY Ver 0.9           Jun 1999
    Kamui2 16.2.6                   May 1999
    Shinobi 1.42                    with some modules of the arcade's own, Apr 1999
    libintr 1.03                    Apr 1999
    nlam 1.232840                   Jul 1999
    libsnd 0.87                     Jun 08 1999
    jamma.c 1.44

Those 113 modules are in `src/lib`, one folder per library, and `NOTICE.md` says where they come from. If your
game is from around the same time, they might be just what you're missing. Each library has its own compiler options, not the game's: they're in `src/lib/LIBRARY/options`, or in a
`MODULE.options` file for a module built differently.

## Contributing

Found a mistake? Open an issue on GitHub.

Everything has to keep matching exactly. After a change, build and check that the SHA-1 line still matches. GitHub can't do
that for you, as it has neither the ROMs nor the compiler: it builds the ports, and checks only that the source is all
there. The ports build from the same files.

Good changes make the code easier to read: a better name, a field worked out, or a clearer way to write a routine that
still builds the same bytes.

## License

GNU Affero General Public License v3.0 (`LICENSE`). `NOTICE.md` lists what the license doesn't cover, and
`ports/NOTICE.md` lists what the ports take from elsewhere.
