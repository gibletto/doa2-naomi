# MiSTer

The game runs as ARM software on the DE10-Nano and draws by the user's Pinedra GPU SPEC VR2 core, which we don't ship. Sound goes to `/dev/MrAudio`. MiSTer_DOA2, a Main_MiSTer build, starts the game in the Pinedra core's
place and keeps the OSD and the pads.

- Pads and pause: `/dev/shm/doa2-joy` (`agpl/wrapper/doa2_joy_shm.h`). The game runs as
  `/media/fat/games/doa2/doa2-pinedra`, logs in `games/doa2/logs/`.
- `build.sh` builds the game in `Dockerfile`'s toolchain, into `build/mister`.
- `build-hps.sh` builds MiSTer_DOA2 in Main_MiSTer's own toolchain container. It clones Main_MiSTer unless `MAIN_MISTER`
  names a clone, and makes the image unless `HPS_IMAGE` names one.
- `package.sh VERSION OUTDIR` makes the user's package, `doa2-mister-VERSION.tar.gz` (files below `/media/fat`, with a
  SHA-256 manifest), and `doa2_setup.sh`, which installs it from the Scripts menu (MISTER.md). `DOA2_FAT=DIR` installs
  into a scratch root for a test.
