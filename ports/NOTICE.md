# Notices

## No game data

This repository holds source code, and the two pictures of the next section. The game's program, models, graphics and sound come from the user's own copy
of the arcade cartridge, read at start-up from MAME's set (`doa2m`, as a .zip or a .7z).

## port/data/art

`doa2_logo.png` (the game's logo) and `doa2_icon.png` (Kasumi) are the trademark and artwork of Tecmo, now Koei Tecmo, used only
to name the game: the program's icon, and the logo on its own screens before the game (`port/tools/art.py`).

## port/naomi: the cartridge's cipher

The program on the cartridge is enciphered by a 315-5881. The decoder follows MAME's `315-5881_crypt.cpp`
(BSD-3-Clause; copyright-holders: Andreas Naive, Olivier Galibert, David Haywood).
The game's key in it is the one MAME lists for the set. MAME's licence for that file:

> Copyright (c) Andreas Naive, Olivier Galibert, David Haywood. All rights reserved.
>
> Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are
> met:
>
> 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
> 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the
>    documentation and/or other materials provided with the distribution.
> 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this
>    software without specific prior written permission.
>
> THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
> LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
> HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
> LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
> THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
> THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## port/ext/sh4fpu: the SH-4's vector unit

FIPR, FTRV, FSRRA and FSCA to the bit, from MAME's `src/devices/cpu/sh/sh4fpu.cpp` and `sh4fpu.h` (commit a245d268, of
2026-10-15; MIT; copyright-holders: Stefanos Kornilios Mitsis Poiitidis, R. Belmont), turned into C. Its license is at the top of
`sh4fpu.c`, and in the packages as `licenses/sh4fpu.txt`.

## port/mister/vr2: Pinedra's port kit

`dev.c`, `dev.h`, `pnd_vr2.c` and `machine.h`, unchanged, from the source of Pinedra GPU SPEC VR2 (release beta-20261224,
source tree e3491bdc: `driver/src` and `tools/vr2/port_kit/port/runtime`), by Pinedra's author, with their permission and,
since 25 December 2026, under the GNU Lesser General Public License, version 3 (LGPL-3.0): `COPYING.LESSER`, `COPYING` and
their own `NOTICE.md` are beside them. Pinedra's names and logo are not under it; `NOTICE.md` there says how they may be
used. The core itself is not here.

## port/render/rd_gpu_shaders.h

Compiled from `rd_gpu.hlsl`, `rd_gpu_resolve.hlsl` and `rd_gpu_count.hlsl` by Microsoft's fxc and dxc
(`port/tools/gpu_shaders.sh`); nothing else.

## port/sdl/menu_font_ja.inc

The menus' Japanese letters are from M+ BITMAP FONTS 2.2.4, Copyright 2002-2005 COZ (Debian's
[xfonts-mplus](https://deb.debian.org/debian/pool/main/x/xfonts-mplus/), `mplus_j10r.bdf`). Its licence: "Unlimited
permission is granted to use, copy, and distribute it, with or without modification, either commercially and
noncommercially. THESE FONTS ARE PROVIDED "AS IS" WITHOUT WARRANTY." `tools/menu_font_ja.py` takes the letters the menus
use.

## port/sdl: the front end

The menus, their look and words, the pacing, the start screens, the log's crash notes and the updates come from the
Capcom vs. SNK 2 port, by the same author, as does much of the board, the sound, the drawing and netplay.

## Libraries

The PC build links [SDL](https://libsdl.org) (zlib license), and the Windows and Linux packages carry it. The Linux one's AppImage has
libxkbcommon (MIT) too, and starts by the [AppImage runtime](https://github.com/AppImage/type2-runtime) (MIT).

`port/ext/libchdr` is [libchdr](https://github.com/rtissera/libchdr) (BSD-3-Clause). Only the decoders it carries are
used, for the ROM set's .7z and .zip: the LZMA SDK's (public domain) and miniz (MIT), which also unpacks an update. Their licenses are in
their files there, and the packages have the texts of all these libraries in `licenses/`.

`port/ext/gekkonet` is [GekkoNet](https://github.com/HeatXD/GekkoNet) (BSD-2-Clause), with zpp_bits (MIT), for
netplay's sessions; it has local changes, listed in its `VERSION.txt`.

`port/ext/monocypher` is [Monocypher](https://monocypher.org) 4.0.3 (BSD-2-Clause or CC0-1.0), for netplay's sealed
packets.

The three programs, with netplay, have GCC's runtime libraries (libgcc, libstdc++) in them, under
the GPL 3 with the [GCC Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html), which lets a
program built by GCC carry them under its own terms.

Dead or Alive 2 is a trademark of its owner. This project is not affiliated with or endorsed by Tecmo, Koei Tecmo or
Sega.
