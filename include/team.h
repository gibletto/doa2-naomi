/* Who fights and where: what each side has chosen, whom it meets next, and versus's stage and music. */
#ifndef TEAM_H
#define TEAM_H

#include "types.h"
#include "player.h"

/* of the shared work (work.c) */
extern Uint8 vs_cnt;
extern Uint8 vs_stg02[2];
extern Uint8 costume_secret[2];
extern Uint8 vs_bgm;
extern Uint8 vs_stg_sel ;
extern Uint8 vs_stg_no;
extern Uint8 show_stg ;		/* the stage shown */
extern Uint8 sel_done;
extern Uint8 mode_pl[2];
extern Uint8 last_chr[2];		/* the fighter each side had last */
extern Uint8 last_costume[2];	/* and its costume */
extern UNK_PAIRS unk_0C2561D1;
extern Uint8 opp_new;
extern Uint8 opp_chr[OPP_MAX] ;				/* who each match is against */
extern Sint16 team_chr[2][5];		/* what each side has chosen (sel_chr), in an order a tag team can change */
extern Sint16 team_costume[2][5];
extern Sint16 sel_num[2];		/* how many each side has chosen */
extern Uint8 sel_pl_on[2] ;		/* the sides that chose at the last select; never read */
extern Uint8 unk_0C257B1E[2] ;		/* cleared, never read */
extern Sint16 sel_chr[2][5];
extern Sint16 sel_costume[2][5];

#endif
