# MiSTer wrapper

This folder is a derived work, under the GNU Affero General Public License 3.0 (LICENSE), kept apart from the rest of
the port.

- `wrapper/` builds MiSTer_DOA2 from MiSTer-devel/Main_MiSTer (GPL 3) at 3380931329b8acb442bd3d35a24d89f88641b7cf.
  `main-mister.patch` carries 3s-mister-arm's changes to fpga_io, input and user_io (child shutdown on core load, pad
  export, OSD trigger capture) and the Capcom vs. SNK 2 port's lines on the core's OSD page.
  `main-spd-quirk.patch` is Main's own `spd_quirk` option (upstream a33df4c9, without its block write, which upstream
  reverted in 342568f). `main-vrr.patch` is upstream's guard from 32958d2 in `video_set_mode`: without it a VRR setting
  hangs the wrapper at the core load. `main-reset.patch` is ours: the end of a core's reset while Main runs.
  `main-save.patch` is ours too: a message when the buttons couldn't be saved.
  `doa2_wrapper.cpp` is cut down from that port's cvs2_wrapper.cpp, itself cut down from 3s-mister-arm's
  thirdsarm_wrapper.cpp; `doa2_joy_shm.h` is its shared page, made smaller.
