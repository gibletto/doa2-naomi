/*
 * sh4_float.h  The SH-4's float instructions that a host has no equal of, each in one place: FMAC here, for the game's C
 * (port_prefix.h) too, and the rest in sh4_vec.h, for the port's own (nl_matrix.c, nl_obj.c)
 *
 * The profiles, chosen when the program is built (CMake's DOA2_FLOAT):
 *   board  FMAC's product and sum rounded once, as the SH-4 does. FIPR, FTRV, FSRRA and FSCA by MAME's model of its
 *          vector unit (port/ext/sh4fpu), rounded toward zero and with denormals as 0: a reset sets FPSCR so (0x40001),
 *          the program's start leaves it, and its interrupts set the same for theirs. In the tasks that only draw
 *          the first three are the host's, rounded once (sh4_vec.h).
 *   full   the same, in every task: ten times the work, to see that no drawing task's last digits reach the fight.
 *   dojo   what Flycast Dojo 6's recompiler does on a PC, for playing Fightcade's replays: FMAC as a multiply and an add,
 *          FSRRA as a root and a division, each rounded, FIPR and FTRV computed exactly and rounded once, FSCA's sines
 *          rounded to nearest. Agreeing with Flycast here says nothing about the board.
 * and two between board and dojo, to see which begins a difference: fmac and fsrra, dojo but for that one as board has it.
 * The game's thread rounds toward zero and takes denormals as 0 (host_float_mode), so that each cast here rounds so.
 * FSCA's sines are nl_matrix.c's table (nl_trig_init).
 */

#ifndef SH4_FLOAT_H
#define SH4_FLOAT_H

#ifdef DOA2_FLOAT_DOJO
#ifndef DOA2_FLOAT_FMAC
#define FMAC_TWICE
#endif
#ifndef DOA2_FLOAT_FSRRA
#define FSRRA_TWICE
#endif
#endif

/* c + a * b: a product of two floats is exact in a double */
static __inline__ float sh_fmac(float a, float b, float c) {
#ifdef FMAC_TWICE
    float p = a * b;
    return p + c;
#else
    return (float)((double)a * b + c);
#endif
}

#endif
