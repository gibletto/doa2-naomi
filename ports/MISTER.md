# Dead or Alive 2 on the MiSTer

This runs the arcade game (Millennium) on the MiSTer's ARM CPU, with Pinedra GPU's PowerVR core, SPEC VR2, drawing the
picture. Install Pinedra GPU first, a release that has `pinedra/vr2core/Pinedra SPEC VR2.rbf`. It isn't part of this
package, and you don't need any other core.

See "What to expect" below for what isn't right yet.

- Pinedra GPU: [download and install it](https://www.patreon.com/pinedragpu/posts/pinedra-gpu-for-175129847) as its author
  describes on [Patreon](https://www.patreon.com/pinedragpu). This was tried with Pinedra GPU
  20261221c (core SPEC VR2 0.2.0) only.

## Installing

Copy `doa2-mister-VERSION.tar.gz` and `doa2_setup.sh` into `/media/fat/Scripts`, then run `doa2_setup` from the MiSTer's
Scripts menu. It tells you which Pinedra it found, puts the game's files in place, adds a `[DOA2 Pinedra]` section to
MiSTer.ini and tells you whether it found the game's data. It saves a dated copy of MiSTer.ini first.

- Run `doa2_setup` again to update from a newer package, and after you update Pinedra.
- `doa2_setup.sh --uninstall` takes the game's files, its menu entry and its section of MiSTer.ini away again. What stays: your game
  data, saves, `doa2.cfg`, `env.txt` and the logs in `games/doa2`, the dated copies of MiSTer.ini (`MiSTer.ini.doa2-DATE`, also one from the
  uninstall itself) and the package in Scripts. Delete those by hand if you don't want them.

Apart from MiSTer.ini and its dated copies, it only writes these:

    /media/fat/MiSTer_DOA2                  the MiSTer main that starts the game on Pinedra's core
    /media/fat/_Other/DOA2 (Pinedra).mgl    the menu entry
    /media/fat/Scripts/doa2_setup.sh
    /media/fat/games/doa2/                  the game (doa2-pinedra, bin/), this README, licenses/, logs/

## The game's data

No game data comes with it. Put MAME's `doa2m` set, `doa2m.zip` or `doa2m.7z`, in `games/doa2/roms`, on the SD card, a
USB drive or a network share. To use some other folder, set `DOA2_ROM=` in `games/doa2/env.txt`.

In the menu, "DOA2 (Pinedra)" under _Other starts the game. A bar shows how far it is with reading the set: a 7z takes
about half a minute, a zip without compression about twelve seconds. To leave, hold Start and Coin (Select on
a new pad) for two seconds, or go back to the menu from the OSD (F12). In a match online that leaves the match only. If something's missing, the game says so and goes back to
the menu, and `games/doa2/logs/last-run.log` has the details.

## Controls

Set the buttons once in the OSD (System, Define DOA2 Pinedra buttons), like for any core. It asks for the game's
own buttons in order: Free, Punch, Kick, Coin, Start, Test, Service, Pause. A pad you haven't set up yet plays like this:

| Button | |
|--------|-------|
| D-pad  | move  |
| Y      | free  |
| X      | punch |
| A      | kick  |
| Select | coin  |
| Start  | start |

Go through the whole list: the buttons are saved once it's done. A short press of the pad's OSD button skips one you don't need,
and Enter on a keyboard finishes early. Holding the OSD button cancels, and nothing you set is kept.

Free is the game's own name for its third button: it guards, and with a direction it holds, which turns the other's blow against them.
Test, Service and Pause aren't on any button until you set them. Test opens the arcade's test menu. The first pad is
player 1's, the second player 2's.

## The OSD

F12 (or your pad's OSD button) opens it. The game adds these lines at the end of its page:

- **Pause** stops the game, with PAUSED on screen and the sound off, until you pick **Resume** (the same line). A pad's
  Pause button, if you set one, does the same. Not in online play.
- **Netplay** and **Game settings**, below.
- **Restart the game** starts just the game again, not the MiSTer. In online play it leaves the match.

The **Video** page is Pinedra's own: 15 or 31 kHz, the picture's place on a CRT, and the CRT flicker filter. MiSTer keeps
its settings for this game apart from Pinedra Collection's.

## Netplay

Two players over a LAN or the internet, against another MiSTer or a PC with the same version. [NETPLAY.md](https://github.com/gibletto/doa2-naomi/blob/main/ports/NETPLAY.md) has
the lobby, relays and codes. Open the OSD, then its Netplay page:

- **Play online** opens the lobby at decomp-lobby.com on the game's own screen, worked with the pad. It's contacted only once you
  open it.
- **Host a game** waits for the other player and shows a code to give them.
- **Join on this network** joins a game hosted on your network.
- **Join with a code**: the host's code, set letter by letter on the page. The last one is kept.
- **On screen**: what a match shows at the top: nothing, names, names and ping, or all.
- **Mode** and **Input delay**: leave them on Rollback and Auto.

In a match the page shows its ping and delay, and has **Leave the game**; Start and Coin held for two seconds leave it too.

A frame played again to correct a wrong guess costs time, so on the heaviest stages a match over a long ping can fall a
little below its rate. **Input delay** at Auto (prefer delay) has more delay and few corrections, and suits a long or
uneven ping better.

## Game settings

Four pages of the OSD (left and right turn them where a line has no value):

- **Story** and **Time attack**, **Tag battle** and **Survival**, **Versus** and the **Language**: the arcade's own settings, with
  its own values, as its test menu has them. The next fight takes a change; "Finish" (how many versus matches in a row a player
  may win), marked with a star, waits for a restart.
- **Volume** is the whole game's, 0 to 100. The speaker, music, effects and voices are the arcade's own, from -64 to 63.
- **Textures** (a star too), **K.O. blur** and **Free play** are kept in `doa2.cfg`, as is the volume. For the first see "The
  backgrounds' sharpness".
- **Test menu** starts the arcade's own, for the rest of its settings; its "EXIT" starts the game again.
- **Default settings** puts the arcade's settings back as they come.

In online play the pages are off but for the volume: a match there has the arcade's settings as they come.

## Settings

Both files are plain text. The game writes `games/doa2/doa2.cfg` the first time you change a setting in the OSD, with every setting and a note on
each; you can also make it yourself, a `name = value` a line. Without the file everything is as it comes:

- `startup = full`: the arcade's own start-up, with its half minute's check of the I/O board. As it comes, the game
  begins at once.
- `frameskip = off`: draw every frame. As it comes, when the game falls behind it leaves up to two frames in a row
  undrawn, so that it plays at its speed.
- `rate`, `screen`: see "Speed and the screen".
- `catch_up = hold`: when finished frames wait in a row for the screen, the game stands still for one refresh to make the row
  shorter. As it comes (`leave`), one picture isn't shown instead, where the view changes anyway, and the game itself goes on.
- `ko_blur = arcade`: the arcade's own blur at the blow that ends a match, which draws the scene twice a frame. As it comes
  (`clear`), the scene is drawn once, the fighters stay sharp and the picture streaks outward.
- `second_core = off`: all the work on one processor. As it comes, the drawing's work is on the ARM's second one, and fewer frames are late.
- `net_mode`, `net_delay`, `net_prediction`, `net_stats`, `net_direct`: netplay's, most of them on its page too.
- `log = off`: no logs, and the old ones stay as they are.
- `profile = log`: times each frame's parts, for finding out why something is slow (see "The logs").

In `games/doa2/env.txt`, which only you make, a `NAME=value` a line without spaces round the `=`:

- `DOA2_CPU_MHZ=800`: for a board that doesn't take 1000 MHz. The game sets the ARM's clock while it runs, and puts back
  what it was.
- `PND_VR2_SHOW=auto`: fields on an interlaced screen (below).
- `DOA2_CORE_RESET=0`: no reset of a core that stands still (next).

**A graphics core that stands still** in the middle of a frame is a known fault whose cause isn't found; it came about
once in two and a half hours of play. MiSTer_DOA2 then resets the core alone, and the game goes on: the picture stands for
about a quarter of a second, and the sound may skip once. If the core isn't back within a second, or stands still again
within ten, the game ends with a line on the screen. The log has the core's own words each time.

The sound is made in three quicker ways that give the same samples. If it ever sounds wrong, turn them off one at a
time in `env.txt` and say in your report which one it was:

- `DOA2_ARMJIT2=0`: the sound CPU's program is interpreted, not translated into the ARM's own code.
- `DOA2_SNDLAZY=0`: each channel is made a few samples at a time as the sound CPU runs, not in long stretches.
- `DOA2_SNDDEFER=0`: a sound asked for while a frame of sound is being made waits for that frame, and isn't kept for after it.

## Speed and the screen

The arcade board runs at 59.79 frames a second on a 31 kHz monitor, and at 59.01 on a 15 kHz one. The game runs at 59.79 as it comes,
whichever of the two the analog output is set to: it sets the core's refresh to that, and makes one frame for each refresh. For the 15 kHz
board's own speed, set `rate = arcade15`. The log says which rate the output has, in a line that begins `vr2: the analog output:`. In
`doa2.cfg`:

- `rate`: `arcade` (59.79, as it comes) or `arcade15` (59.01), in either mode; `dc` (59.94); or a number from 57 to 61.
- `screen = hdmi`: the game keeps to HDMI's refresh, not the analog output's. `screen = osd`: as the core's "VSync
  follows" has it.

**A CRT** needs none of this. At 15 kHz each field of the screen is a frame of its own, as in the arcade. The core
draws whole frames as it comes, and the screen takes the field's lines from each. With `PND_VR2_SHOW=auto` in `env.txt`
it draws the field's lines only, which takes it less time; but where the game runs behind, a field can come a refresh
late and then stands a line off. In the heaviest stretch measured (stage 12) that was every other frame, elsewhere one in
a hundred to one in five.

**The backgrounds' sharpness.** On the five stages that take the core longest the background's textures are drawn a step softer than the
arcade's, so that a fight there keeps its rate; the fighters and the ground are as they were. In `doa2.cfg`, `stage_textures =
arcade` leaves them all sharp, `all` softens every stage, `smaller` is as it comes.

An interlaced picture shimmers where a detail is one line high. Pinedra's **CRT flicker filter** (F12, Video: Off, Light
or Full) mixes each line with the one below it: steadier, and a little softer. It is off for this game until you set it
here, whatever Pinedra Collection has.

The game was tried on a 15 kHz CRT and over HDMI, not on a 31 kHz monitor.

**HDMI** runs at MiSTer.ini's `video_mode`, mostly 60 Hz. As it comes, the game keeps the arcade's speed, and the TV shows
a frame twice about every five seconds. Two ways round that:

- `vsync_adjust=1` or `2` in MiSTer.ini, under its `[DOA2 Pinedra]` for this game alone: HDMI then runs at the game's rate, and every
  frame is shown once. Most TVs take it.
- `screen = hdmi` in `doa2.cfg`: every frame is shown once, at 60 a second, so the game runs a third of a percent fast.

FreeSync (`vrr`) isn't there with this core.

## The logs

`games/doa2/logs/last-run.log` is the run's log: the version, the core, your settings, how it ended and what went wrong; `prev-run.log` is the
one before, and `wrapper.log` is MiSTer_DOA2's. Send those with a report. They have no code, no address and no player's name in them, yours or
the other player's. While a match is on, nothing is written to the card unless something goes wrong; saves and
settings are written outside one, by a thread of their own.

Don't share these, also in `games/doa2`: `lobby.key` (your sign-in to the lobby, like a password), `lobby.games` (results not yet sent) and
`netcode.txt` (the last code you typed, which holds the other player's address).

With `profile = log`, `games/doa2/doa2-profile.txt` says how long each part of the last minute's frames took and which frames were slowest; it is
written when the game ends. As it comes, nothing is measured.

## What to expect

At 15 kHz, with the ARM at 1000 MHz (the game sets that itself), fights keep the arcade's rate but for single frames. A tag
battle with everything on the screen is the heaviest: there about one frame in 18 comes late. While a stage loads, the
picture can stand for up to a tenth of a second or so; the sound goes on.

## Licences

The game's port is under the licence in `licenses/LICENSE.txt`. MiSTer_DOA2 is built from Main_MiSTer and is under the GNU AGPL 3.0; its
source is in `licenses/MiSTer_DOA2`. Pinedra GPU is its author's and is not included; the port kit that the game talks to it by is in the
game, under the LGPL 3.0 (`licenses/pinedra-port-kit`). `licenses/NOTICE.md` lists the rest.
