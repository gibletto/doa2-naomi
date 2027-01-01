# Dead or Alive 2: playing on Windows and Linux

No game data comes with it. You need your own copy of MAME's set `doa2m` (Millennium), as `doa2m.zip` or `doa2m.7z`.

Put it in the folder `roms` beside the game and start `doa2.exe`, or on Linux `DoA2-i686.AppImage`. Reading the set takes some seconds each
time. The set can also be somewhere else: `rom = FOLDER` in `doa2.cfg`, or the folder or the file on the command line. If it's missing, the
game says so in its own window.

- **Windows**: the program isn't signed, so SmartScreen may warn at the first start (More info, then Run anyway). The first time you play online
  the firewall may ask: allow the game, at least on private networks.
- **Linux**: it is a 32-bit program, so it needs your graphics card's driver for 32-bit programs too (`mesa-vulkan-drivers:i386` and
  `libgl1-mesa-dri:i386` on Debian and Ubuntu, `lib32-` packages on Arch). Without one, `renderer = soft` in `doa2.cfg` draws with the processor.
  If it says that the AppImage needs FUSE, start it with `--appimage-extract-and-run`.

## Keys

| | Player 1 | Player 2 |
|---|---|---|
| move | arrows | I J K L |
| free, punch, kick | A S D | R T Y |
| start | 1 | 2 |
| coin | 5 | |

| Pad | |
|---|---|
| D-pad, left stick | move |
| West (X), North (Y), East (B) | free, punch, kick |
| Start, Back | start, coin |

Free is the game's own name for its third button: it guards, and with a direction it holds, which turns the other's blow against them.
The first pad is player 1's, the second player 2's.

- **F1**: the menus, over the paused game. On a pad, hold the right shoulder and press Back, or press both sticks in. Tab or a shoulder
  button changes the page, Escape closes it. The mouse works too.
- **F2**: the arcade's own test menu, with its settings. Its EXIT goes back to the game.
- **F3**: the frame's times; in a match online, what stands at the top.
- **F5** in the menus, or Y on a pad: English or Japanese.
- **F10**: the picture's scaling. **F11** or Alt+Enter: full screen.
- **P** or Pause: pause, not online. **Escape**: quit; in a match online, leave the match.

## The menus

- **CONTROLS**: press Enter on a control, then the key or button you want for it, and so on down the list. F2 skips one, Escape
  finishes, Delete puts one back.
- **SETTINGS**: the menus' language, free play, the region, the arcade's start-up check, the test menu, and a restart.
- **DISPLAY**: what draws the picture, its size, scaling, full screen, the game's speed, vsync and VRR.
- **SOUND**: the volume, the output, and a limit for loud moments.
- **NETPLAY**: [NETPLAY.md](https://github.com/gibletto/doa2-naomi/blob/main/ports/NETPLAY.md) shows how to play online.

## Settings: `doa2.cfg`

A plain text file. The game writes it beside itself at its first start, with every setting commented out at its default and a note on each. To change one,
take the `#` off the start of its line and set the value. Some of them:

- `renderer`: `gpu` (Vulkan or Direct3D 12, the default), `gl` (OpenGL, for an older card) or `soft` (the processor, at the arcade's 640 by
  480). If one can't start, the game takes the next by itself.
- `resolution`: `auto` (as large as it's shown) or 1 to 12 times 640 by 480; `aa`: 1 to 4 times that again, for smoother edges.
- `sprites`: `sharp`, `smooth`, `pixel` or `arcade`; `hud`: `arcade` (the arcade's own pixels, the default), `smooth` or `sharp`.
- `ko_blur`: the blur of the blow that ends a match, `arcade` (the default) or `clear`: the fighters stay sharp and the picture
  streaks outward.
- `scale`: `integer` (whole multiples, the default), `fit` or `stretch`. `pillars = off`: plain black around the picture.
- `fullscreen`: `off`, `desktop` or `exclusive`, which has the least delay. `vsync`: `auto`, `on` or `off`. `vrr`: `auto`, `on` or `off`.
- `rate`: `arcade` (59.79 frames a second, the default), `arcade15` (59.01, the board at 15 kHz), `dc` (59.94), or a number from 57 to 61.
- `volume`: 0 to 100. `audio_exclusive = on` (Windows): the sound's output to itself, for the least delay.
- `startup = full`: the arcade's own half minute's check of its boards.
- `log = off`: no log.
- `update_check = off`: no look for a newer version (below).

## Saves

`backup.bin` has the arcade's settings, records and book-keeping, `doa2.cfg` your settings and controls, and `lobby.key` your sign-in to the
lobby. Don't share `lobby.key`, which is like a password, nor `lobby.games`, the results and how matches ended, not yet sent. They are beside the game, or, where that folder can't be written to, in your user
folder's own place for programs' data.

## The log

`last-run.log`, beside `doa2.cfg`, says what the last run found (the version, the PC, its card, displays and controllers, your settings), how it
ended and what went wrong; `last-run.log.1` is the run before. Send `last-run.log` with a report. It has no code, no address and no player's name
in it, yours or the other player's. Nothing is written to the disk while a match is on, unless the game stops.

## Updates

On PC and Linux, the game checks GitHub for a newer release each time it starts. If there is one, it asks: UPDATE NOW, LATER, or DON'T
REMIND ME. F1 also shows it at the top right on every tab, with UPDATE NOW, whatever you picked. Press up from a tab's top row to reach
it, or click it.

UPDATE NOW downloads the release, checks its signature, installs it over this copy, and restarts the game. Your settings, saves and
ROM set stay as they are. If anything goes wrong, nothing is changed. The signature is made with a key that only the maintainer holds, not
GitHub, so a package changed on GitHub after it was signed won't install.

The game can't update itself in a folder it can't write to, or on Linux when it isn't run from its AppImage. Then UPDATE NOW offers the
releases page instead.

- F1's CHECK NOW, under SETTINGS, looks for a newer release straight away.
- F1's REMIND ME (or `update_remind = off` in `doa2.cfg`) turns off the question at the start. F1 still shows a new release.
- `update_check = off` stops the check at the start. CHECK NOW still works. A check asks GitHub over HTTPS, so GitHub sees your IP
  address, as with any web page.

Version 0.1 can't install an update yet: get the next one by hand, once, and unpack it over the old one. It has none of your files in it.
To play online, you both need the same version.
