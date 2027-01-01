/*
 * nl_mip.h  Smaller levels for textures the game has none of: an option, as they change the picture where a texture is
 * drawn smaller than it is
 */

#ifndef NL_MIP_H
#define NL_MIP_H

#include <stdint.h>

/* doa2.cfg's mipmaps, or DOA2_MIPS: on or off; not set, on where the core draws (MiSTer), off on the PC, as the arcade. Each level drawn is one larger than the chip would take of its own */
int nl_mip_on(void);
int nl_mip_can(int format, int width, int height);
/* a stage whose textures, all but its ground's, are drawn one level smaller. doa2.cfg's stage_textures, or
   DOA2_STAGE_TEXTURES: smaller, those stages that take the core longest (nl_mip.c); all; arcade, none. Not set, smaller
   where the core draws (MiSTer), arcade on the PC */
int nl_mip_stage(int stage);
/* the texture DATA with its levels, as a file of the game's has them, valid until the next call; VQ: its texels by a code book */
const uint8_t* nl_mip_make(int vq, int format, int width, const uint8_t* data);
/* the same a piece at a time: once the texture is in *BOOK (a code book's 2,048 bytes, VQ only) and *TEXELS (the rest),
   steps until one gives 1; it is then at *BOOK, as the chip reads it. Its bytes */
uint32_t nl_mip_begin(int vq, int format, int width, uint8_t** book, uint8_t** texels);
int nl_mip_step(void);

#endif
