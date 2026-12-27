# Dead or Alive 2 - NAOMI program source

**AI Disclosure**:
Yes, this used Claude.

This is the program of the arcade game *Dead or Alive 2* (Tecmo, 1999-2000, for Sega's NAOMI board), turned back into
C source code. Built with the compiler Tecmo used, it comes out exactly the same, byte for byte, as the one on the
cartridge:

```
build/doa2.bin   2,063,872 bytes   sha1 d40d11baf5f7bfcce6a02898612065b06faaee93   the game's program, decrypted
```

That's the version called *Millennium*, MAME's `doa2m`. All of the game's 2,401 routines are here in readable form: 2,387
in C, and 14 in assembler (the start-up and the task switch), which were assembler to begin with. Nothing is copied out of the arcade's program to fill a gap.

There's no game data here, and no compiler or SDK. You need your own copy of the cartridge's ROMs, and
[Building](#building) says what else.

The same C runs on other machines too: `ports/` has versions for Windows, Linux and the MiSTer, which play from your own
ROM set. See [Playing it](#playing-it).

It follows the *Marvel vs. Capcom 2* and *Capcom vs. SNK 2* decomps, two other NAOMI games, in its layout, its style and
many of its tools. The games themselves share no code but Sega's.

## Playing it

`ports/` compiles this source for other machines, with a layer around it that does the job of the NAOMI board and Sega's
libraries. It isn't an emulator. It has menus, and netplay between all three machines.

- PC (Windows) and Linux: [PLAYING.md](ports/port/dist/PLAYING.md) has the keys and settings, [ports/README.md](ports/README.md)
  how to build it
- MiSTer: [ports/MISTER.md](ports/MISTER.md). It needs Pinedra GPU, which you install first.
- Playing online: [ports/NETPLAY.md](ports/NETPLAY.md)

The [Releases page](../../releases) has all three ready to play, with no game data in them: they read your own `doa2m` set,
as a .7z or a .zip. To build one yourself you need `tools/setup.sh` from the steps below
and the tools ports/README.md lists, but not Hitachi's compiler or Sega's libraries.

## Building

`make` (or `build.bat`) builds `build/doa2.bin`, the program as the cart's loader lays it out at
0C020000, and checks it:

    build/doa2.bin   2,063,872 bytes   SHA-1 d40d11baf5f7bfcce6a02898612065b06faaee93   doa2m's program

It compiles the modules `doa2.sub` names (Tecmo's, from `src/`) and those of Sega's libraries (`src/lib/`, each with
its library's options and release, or its own `MODULE.options` and `MODULE.shc`), makes the libraries with LBR from
`src/lib/LIBRARY/LIBRARY.sub`, which take the other modules from the SDK's, byte for byte, links with LNK by
`doa2.sub`, and cuts the program with elf2bin.

### What you need

You must have these yourself. None of them is in the repository, and nobody here can give them to you.

| What | Which |
|---|---|
| The ROM set | Your own dump of the MAME set `doa2m`, as `roms/doa2m.7z`, with its files at the top of the archive (`doa2verm.ic22` is the program's chip). A set that also holds the clones, in folders `doa2` and `doa2a`, is fine; they aren't needed. |
| Hitachi SHC 5.1 Release 08 | For Tecmo's code. Its `bin` folder must have `shc.exe`, `asmsh.exe`, `lnk.exe` (H Series Linkage Editor 6.0A), `lbr.exe` (Object Librarian 2.0A) and `elf2bin.exe`. |
| Hitachi SHC 5.0 Release 31 | It built libnaomi, libnlobj, libspr, libjamma, libintr, libam, libsnd and Shinobi's `syChain_` (each folder's `shc`, and `syChain_.shc`, name it). |
| Hitachi SHC 5.0 Release 28 | It built libline and libnaomi's `nllight` (`src/lib/libline/shc` names it). |
| Hitachi SHC 5.1 Release 04 | It built Kamui2 (`src/lib/kamui2/shc` names it). |
| Sega's Katana SDK R1.42J | April 1999: its `Lib` folder, for Shinobi and SHC's run-time library. A later SDK's will not do. |
| Sega's Katana SDK R9 | November 1999: its `Lib` folder, for Kamui2 16.3.2. |
| Sega's NAOMI libraries | `libwin`, August 2000: its `lib` folder. |
| Python 3 (with numpy), 7-Zip, a POSIX shell | For `tools/setup.sh` and the tools; `python` and `7z` must be on the `PATH`. `python -m pip install numpy` gets numpy. Git for Windows has the shell. `make` is needed only for the Makefile. |

How to know the right ones. A compiler gives its version in its first line when it's run with `SHC_LIB` set to its own
folder:

| `shc.exe` | First line | SHA-256 |
|---|---|---|
| 5.1 Release 08 | `SH SERIES C/C++ Compiler Ver. 5.1(Release08)` | `707dd917024423deceba1028b40e547f8eebad7026489cf452ef5a11a00170cc` |
| 5.1 Release 04 | `SH SERIES C/C++ Compiler Ver. 5.1(Release04)` | `e739388d5d1addb9a4081c4d16cb35d013989c1128b9b3988e3be76e2a384e91` |
| 5.0 Release 31 | `SH SERIES C/C++ Compiler Ver. 5.0(Release31)` | `7113feff1bd1f34915a52553848d9df545d1792d1972977d56a2a8536a2d94ab` |
| 5.0 Release 28 | `SH SERIES C Compiler Ver. 5.0(Release28)` | `dfcc398be4b0c215e5175d87e6ed63086eddf57c42feb1ca9a871007b4caea6a` |

| Library | SHA-256 |
|---|---|
| R1.42J's `shinobi.lib` | `25ac1638ccb5ba0c6330c4ba8f1991d1d50d8d4ddf3361bb73de2f5dd6dfbbff` |
| R1.42J's `sh4nlfzz.lib` | `11cea5989fb6c125ad8281ccba583737377ded6e3c60fb97f9c30846587db928` |
| R9's `Kamui2.lib` | `02511aa923a2b640acec94c6f29401080bf843bc3c36f97208e94fafbce82f5b` |
| R9's `sh4nlfzz.lib` | `e1a9cf3ade971dd3d1860f5fe9da2cbf5980a97872827e7ee33cc2c350150386` |
| `libwin`'s `libnaomi.lib` | `fcb6e68138d6940e6b156bfcc1578cecf4d39ac6a8793676f8153ed091070560` |
| `libwin`'s `libnaomik2.lib` | `f904d4fa4fb08d9cd39b6b3ddeee4a2e2abb60067f7d719a0fbf103d57e7f201` |
| `libwin`'s `libnlobj.lib` | `c5c9efb5a0f2610c1a0cdb5bf52f98bbaa8f017eff68c5d1d2a08b41e3e27a85` |
| `libwin`'s `libindex.lib` | `1244a3c99fc75ac9304551f05610369218f265146b17ca2523321c84e794b2d6` |

The tools are Windows programs, and the build has only been run on Windows. No other version
will do: the code is what SHC 5.1 Release 08 writes for Tecmo's options, and the link takes Sega's
modules straight from these libraries.

### Steps

1. Unpack the compiler and the libraries somewhere outside the repo, make a folder `roms` in the repo and put `doa2m.7z` there.
2. Set `SHC` to the compiler's `bin` folder, `SHC_5_1R04` to Release 04's (Kamui2),
   `SHC_5_0R31` to SHC 5.0 Release 31's (libnaomi, libnlobj, libspr, libjamma, libintr, libam,
   libsnd and `syChain_`), `SHC_5_0R28` to Release 28's (libline and `nllight`) and `SDK_LIBS` to the library folders, in this order, separated by `;`:

       set SHC=C:\shc51r08\bin
       set SHC_5_1R04=C:\shc51r04\bin
       set SHC_5_0R31=C:\shc50r31\bin
       set SHC_5_0R28=C:\shc50r28\bin
       set SDK_LIBS=C:\katana142j\Lib;C:\KATANA\R9\Lib;C:\naomi\libwin\lib

   That is for the Command Prompt, and holds in that window only. In Git Bash it's `export SHC='C:\shc51r08\bin'`
   and so on, each in quotes.
3. Run `sh tools/setup.sh` once, from the top of the repo, in Git Bash (the Command Prompt often doesn't find `sh`). It
   needs only the ROM set, Python and 7-Zip, none of step 2's folders. It decrypts the program from the ROM set
   (`tools/doa2rom.py`, the 315-5881 cipher) and writes the camera's, the storyboards' and the lights' data, stage 21's
   collision maps, two pictures and the meshes of the characters' moving parts as C, to `build/gen`. None of that data is
   in this repository, and everything goes in `build/` (git-ignored).
4. Run `build.bat` in the window that has step 2's settings (`./build.bat` in Git Bash), or `make`. `make` writes `build/gen` again when those tools or the headers
   they read change, `build.bat` each time; `make clean` removes it with the objects.
   Either takes under a minute from clean (`make -j4`; `build.bat` compiles one file at a time).

From Git Bash, the `make` found first may be another MSYS2's (devkitPro's, say), which doesn't get the shell's exported
variables and stops with "set SHC to the folder...". Give them on its command line, for `make clean` too:

    make -j4 SHC="$SHC" SDK_LIBS="$SDK_LIBS" SHC_5_1R04="$SHC_5_1R04" SHC_5_0R31="$SHC_5_0R31" SHC_5_0R28="$SHC_5_0R28"

## Layout

    src/              the game, a file for each of Tecmo's modules, and Sega's start-up code (strt1.src)
    src/lib/          the modules of Sega's libraries that no SDK has in the arcade's version, a folder for each library
    include/          the headers
    doa2.sub          the link: Tecmo's modules in their order, then the libraries
    symbols.txt       the address of every named thing in Tecmo's part (symbols_lib.txt: in Sega's)
    functions.tsv     where each routine of the program starts, and its size
    pointers.tsv      the words of the program that hold addresses, and those addresses, which a port needs
                      to load the program's data. Both lists are addresses only
    tools/            setup.sh, and what it and the build run
    ports/            the versions for Windows, Linux and the MiSTer
    roms/             your ROM set goes here
    build/            everything that's generated

The main groups in `src/`:

| Files | What |
|---|---|
| `main.c`, `task.src`, `file.c`, `sound.c`, `game.c` | the frame loop, the task switch (assembler), loading, sound, the game's flow |
| `select.c`, `fight.c`, `judge.c`, `ending.c`, `conte.c`, `attract.c`, `ranking.c` | what happens on the way through a game |
| `command.c`, `cmdmain.c`, `com.c` | the pads and the moves they ask for; the computer players |
| `plmain.c`, `plmove.c`, `plhit.c`, `plbody.c` | the fighters: what they do, what a move's records say, the hit test and the parts it tests |
| `plpos.c`, `plfly.c`, `ground.c`, `plturn.c` | where they stand and push each other, flights and falls, the ground, turning |
| `plbone.c`, `plmotion.c`, `plframe.c`, `plcurve.c`, `plmix.c`, `seq.c` | motions: their scripts, their frames, one mixed into the next |
| `plskel.c`, `pllimb.c`, `pllook.c`, `plreset.c` | the skeleton, how arms and legs bend, where the eyes look |
| `pldraw.c`, `plput.c`, `plset.c`, `plmorph.c`, `plsway.c`, `envpart.c`, `reloc.c` | drawing them: faces and hands, cloths and ropes, the skin over the joints |
| `partner.c`, `winpose.c` | the tag partner, the entrances and win poses |
| `movetbl.c`, `cmdlist.c`, `reacttbl.c`, `chrtbl.c`, `pldata.c` | the tables they run on |
| `camera.c`, `camkind.c` and other `cam*.c` | the camera |
| `stg00.c` to `stg29.c`, `stg.c`, `hitmap.c`, `water.c` | the stages, their floors and walls |
| `light.c`, `shadow.c`, `screen.c`, `poseeff.c` | light and effects |
| `hud.c`, `hudgame.c`, `font.c`, `staff.c` | what's drawn over the picture |
| `devmenu.c` | the test menus |

## Things that were learned on the way

- **The big routines were the hard ones.** Tecmo's are 345 bytes on average, three times Capcom's of the same time, and
  the more a routine holds, the more ways there are to give out its registers.
- **Tecmo compiled for speed.** Loops are unrolled everywhere. Capcom's games for the same board were built for size.
- **The developers' paths are still in there.** The program finds its files by names such as `c:/doa2/bin/kasumi.mot`,
  and one it doesn't know it tries to read from the developers' PC. That, and the texts on the screen, is all that's
  left of them: no routine or source file is named anywhere.
- **Files disagreed about each other's routines.** Some modules were compiled with another idea of what a routine takes
  or returns, and one of the camera's bugs comes from just that.
- **Most of Sega's libraries are older than in any SDK we found.** 201 modules still link straight from the SDKs. The
  other 113 are built from source in `src/lib`; NOTICE.md says where that comes from.
- **Some matches need a line that does nothing.** See the next section.

## What isn't certain

- **The names in the game's part are ours.** None of Tecmo's survived in the code. Characters, stages and data files have the game's own
  names. Some of them are guesses. What we don't understand yet is `unk_` and its
  place.
- **So are the file names, and some of the borders between files.**
- **39 routines match only with a line that has no effect**, each marked `/* forced */`. We don't think Tecmo wrote
  those lines.
- **How the source looked can't be proved**, only that this one gives the same bytes.

The two other sets, `doa2` and `doa2a`, are other builds of the game. About 2,090 of Tecmo's 2,401 routines are the same in
each. The tools can decrypt them, but nothing here builds them yet.

## Sega's libraries

This part is for anyone taking apart another game of 1999. Versions are from strings in the program.

| Library | Version | From an SDK's library | From source in `src/lib` |
|---|---|---|---|
| NAOMI library (libnaomi, libnaomik2, libnlobj, libindex, libline) | 0.9, Jun 1999 | 16 modules (NAOMI SDK, `libwin`) | the rest |
| libspr | not given | none | all |
| libjamma | `jamma.c` 1.44 | none | all |
| libintr | 1.03, Apr 1999 | none | all |
| libam | 1.232840, Jul 1999 | none | all |
| libsnd | 0.87, 8 Jun 1999 | none | all |
| Shinobi | 1.42, with the arcade's own modules | 15 modules (Katana R1.42J) | 5 modules |
| Kamui2 | 16.2.6, May 1999 | 121 modules (Katana R9's 16.3.2) | 43 modules |
| the compiler's run-time library | | 49 modules (Katana R1.42J, one from R9) | none |

They were built with other compiler releases and options than the game. The files `shc`, `options`, `MODULE.shc` and
`MODULE.options` in `src/lib` say which.

## Contributing

Found a mistake? Open an issue.

Everything has to keep matching. After a change, build and check that the SHA-1 is still the arcade's. The ports build from
the same files.

Most welcome are changes that make it easier to read: a better name with its reason, an `unk_` field worked out, or a
plain way to write one of the forced lines.

## License

GNU Affero General Public License v3.0 (`LICENSE`). [NOTICE.md](NOTICE.md) lists what the license doesn't cover,
Sega's and NEC's libraries among it, and [ports/NOTICE.md](ports/NOTICE.md) what the ports take from elsewhere.
