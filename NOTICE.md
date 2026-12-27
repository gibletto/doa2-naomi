# Notice

*Dead or Alive*, *Dead or Alive 2*, their characters, names, game code, pictures, sound and other assets belong to
Tecmo (now Koei Tecmo). Sega, NAOMI and Dreamcast, and Sega's libraries for them, belong to Sega. Kamui2 belongs
to NEC, and the SH C compiler to Hitachi (now Renesas). All other trademarks belong to their owners. This is a project of
preservation and study. It isn't affiliated with any of them, and none of them has endorsed it.

## What isn't in this repository

- the game's ROMs, its decrypted program, or any of its pictures, models, motions, sound or other data files. The build
  reads what it needs from your own copy, and writes it to `build/`, which isn't part of the repository
- the program of the I/O controller (315-6149), the ID it answers with and the boot ROM's copyright text, which are
  taken from your copy in the same way
- the compiler, the linker, and Sega's SDKs and libraries

No rights to any of these are given here. You have to obtain and use them lawfully.

## Whose the source is

- **`src/` (without `src/lib/` and `src/strt1.src`) and `include/`** were written for this project from the arcade's
  machine code. What they do, and the tables that the game's rules are in, is Tecmo's work. The headers also declare
  Sega's library routines and constants, by Sega's names. Whose `src/matrix.src` and `src/vecouter.src` were isn't
  known: they lie among Sega's libraries, and are in none of them.
- **`src/lib/` and `src/strt1.src` are Sega's and NEC's**, and this repository's license doesn't cover them. They are
  the modules that no SDK we found has in the arcade's version. Not all of them were written from the arcade's program:
  - `strt1.src` goes back to the start-up source in Sega's SDK.
  - Of the assembler modules, those of `libindex` and most of `libnlobj`'s, with `nlltcalc`, `nlltcalc2` and `nlltchke`,
    were made from the arcade's program or from *Marvel vs. Capcom 2*'s. Their names come from the symbol tables of the
    SDK's objects.
  - `nlcmnPalette`, `nllight_trans`, `nlmatha`, `nlPaletteWork`, `nlSystemWork`, `nlobjcem` and `kmiAsmcallback` were
    disassembled from the SDK's objects, which have the same code as the arcade.
  - For `nlglobal` and `nllinef` we don't know, line by line, which of the two it was.
  - Of the C files, `libline`'s, `nlam.h`, `syIntCtrl_.c`, `nlobjtcb.c`, `nlobjtex.c`, `nlobjtex.h` and most of
    `libnaomi`'s are nearly as they stand in the *Marvel vs. Capcom 2* decomp. `libintr`'s and `libsnd`'s, `nlobj.h` and
    the rest of `libam`'s but `nlasrvdt.c` came the same way and were reworked here. Where that decomp's own text of them
    comes from wasn't traced.
  - `libjamma`'s other than `nlajold.c`, the rest of `shinobi`'s and (it seems) `kmyInitializePAL.c` came the
    same way at first, and were then written anew from the arcade's program.
  - The others were written here: the rest of `kamui2`, `libspr`'s, most of `libnlobj`'s, `nlajold.c`, `nlasrvdt.c`, and `libnaomi`'s
    `kmloadtexture_rom.c`, `nlcmnpal.c`, `nllight.c`, `nlprint.c`, `nlrendtx.c`, `nlsysver.c` and `nlxmtr.c`. We don't
    say that nothing but the arcade's program was read for them.
  - `libam/nlam.h` follows Sega's own header of that name: its structures, their fields and their order. Short passages
    of `libjamma`'s modules and of `libam/nlam.c` are the same as in Sega's source of `libjamma`.
  - Some names in `src/lib/kamui2` are NEC's own, most of them in `kmy.h` and `kmydisp.c`.
- **`tools/`** and the documents are this project's own, but for what follows.
- **`tools/doa2rom.py`** has a Python version of the 315-5881 decryption in MAME (`315-5881_crypt.cpp`), with its tables.
  That file is under the BSD 3-Clause license, copyright Andreas Naive, Olivier Galibert and David Haywood. Its terms
  are below.
- Many tools began as those of the *Capcom vs. SNK 2* decomp, which took some from the *Marvel vs. Capcom 2* decomp.

The repository's license, the GNU Affero General Public License v3.0 (`LICENSE`), covers only what its contributors wrote
and have the rights to. It doesn't cover Tecmo's, Sega's or NEC's work.

## BSD 3-Clause License (the 315-5881 decryption)

Copyright (c) Andreas Naive, Olivier Galibert, David Haywood

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
   disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
   disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
   derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
