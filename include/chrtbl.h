/* What the characters' motions need by character: sounds, faces, mixes and stances (chrtbl.c). */
#ifndef CHRTBL_H
#define CHRTBL_H

#include "types.h"

/* one entry of a character's table of sounds */
typedef struct {
	Uint16 se ;
} CHR_SE ;

extern Uint16 joint_turn_tbl[];
extern Sint8 pose_chr[];
extern CHR_SE *chr_se1[];				/* the numbers of a character's sounds, by strength */
extern CHR_SE *chr_se2[];
extern Uint32 chr_se[][3];
extern Uint32 chr_voice[][3];
extern Sint16 face_tbl[];
extern Sint8 mix_time_tbl[][20];		/* the mix from one of the first moves to another */

/* the stances the two lists below have an angle for */
#define SA_STAND		0
#define SA_CROUCH		1
#define SA_LIE			2		/* on the back, */
#define SA_LIE_FACE		3		/* and on the face */
#define SA_FIT			4		/* the same in a motion fitted to the body (limb_fit), */
#define SA_FIT_FACE		5
#define SA_HELENA		6		/* her low stance */
#define SA_TURN2		8		/* on the back as turn_pose 2 asks, */
#define SA_TURN2_FACE	9		/* and on the face */
#define SA_BACK			10		/* the guard with the back turned, */
#define SA_BACK_CROUCH	11		/* and the low one */
#define SA_MAX			12
extern Sint16 chr_stance_ang[][SA_MAX];	/* how far the body is turned in each stance */
extern Uint16 pose_stance_ang[SA_MAX];	/* the same in the poses all share */

extern Uint8 bone_swap[];				/* a bone's other side; plhit.c has it signed */

#endif
