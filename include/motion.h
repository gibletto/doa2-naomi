/* The players' motions: the script each motion comes with, and the mix from the pose before it. */
#ifndef MOTION_H
#define MOTION_H

#include "types.h"
#include "sega.h"
#include "matrix.h"
#include "player.h"
#include "joint.h"
#include "plwork.h"		/* pl_info, for mot_end_set */

/* a motion's number: which one of its set, and whether the set is the shared one */
#define MOTION_NO		0x3FF
#define MOTION_COMMON	0x2000

/* a motion script: 16-bit words, a command and what it takes. The commands up to the next MC_WAIT are
   done in the same frame */
enum {
	MC_SET,				/* 00: motion, frame: plays the motion from the frame */
	MC_WAIT,			/* 01: frame: the rest waits for it */
	MC_SPEED,			/* 02: speed, in tenths */
	MC_SE,				/* 03: sound */
	MC_ATT_ON,			/* 04: the attack can hit, with the parts of the first class */
	MC_ATT_OFF,			/* 05 */
	MC_SLAM,			/* 06: a throw drives the other into the floor (PL_INFO.slam) */
	MC_STOP,			/* 07 */
	MC_MIX,				/* 08: time: mixes into what follows */
	MC_CANCEL,			/* 09: another move may come out of it */
	MC_FOOT,			/* 0a: one word: the other foot is in front */
	MC_WAIST_HOLD,		/* 0b: waist_ang keeps still once the motion has ended */
	MC_HEAD_DOWN,		/* 0c: 1 for a body that is head down (PL_INFO.head_down) */
	MC_TURN,			/* 0d: degrees: turns the way it faces and the way it moves */
	MC_THROW_HIT,		/* 0e: a throw's next hit */
	MC_CUT,
	MC_CROUCH,			/* 10: into a crouch, or out of it */
	MC_JUMP_PART,		/* 11: part */
	MC_TURN_POSE,		/* 12: turn_pose: the pose mot_turn turns it by */
	MC_CAMERA_ON,		/* 13: shakes the camera, SHAKE_LONG */
	MC_FACE,			/* 14: face */
	MC_HOLD,			/* 15: time: holds the motion */
	MC_LOOP_ON,			/* 16 */
	MC_SLAM_WALL,		/* 17: or into a wall */
	MC_TURN_BACK,		/* 18: turns right round */
	MC_FREE,			/* 19: a move may come (PL_INFO.free) */
	MC_HOLD_OK_ON,		/* 1a: the attack can be held (PL_INFO.hold_ok), */
	MC_HOLD_OK_OFF,		/* 1b: and no longer */
	MC_LYING_ON,		/* 1c: it lies (PL_INFO.lying), */
	MC_LYING_OFF,		/* 1d: and no longer */
	MC_SET_FOOT,		/* 1e: a word, motion, frame: MC_SET as a script's first, leaving the foot as it is */
	MC_FALL,			/* 1f: PL_INFO.fall */
	MC_BODY_PART,		/* 20: class: where it can be hit */
	MC_ATT_PART,		/* 21: class: the attack can hit, with its parts */
	MC_HIT_SE,			/* 22: sound: for the other's MC_OPP_SE */
	MC_OPP_SE,			/* 23: the sound the other's move has set */
	MC_JUMP_PART2,		/* 24: part */
	MC_FRAME_MAX,		/* 25: frame: a mix goes no further */
	MC_MIX_TIMED,		/* 26: 0 for no mix in the move's own time */
	MC_TURN_MOVE,		/* 27: degrees: turns the way it moves */
	MC_TURN_DIR,		/* 28: degrees: turns the way it faces */
	MC_BOUNCE,			/* 29: 0 to 5: how fast the bust springs, 0 as usual (bounce_slow, bounce.c) */
	MC_TURN_ON,			/* 2a: it may turn to the other (PL_INFO.turn_on) */
	MC_TURN_OFF,		/* 2b */
	MC_MOT_TURN_OFF,	/* 2c: mot_turn does nothing for the motion */
	MC_COUNTER_SE,		/* 2d: sound: MC_HIT_SE for a counter hit */
	MC_HAND,			/* 2e: hand, shape */
	MC_NOP_2F,			/* 2f: one word */
	MC_END,				/* 30: the motion is over */
	MC_FACE_LOCK,		/* 31: frames: the face stays as it is for so many. No script has it */
	MC_TURN_ANG,		/* 32: degrees */
	MC_FOOT_SWAP,		/* 33: plays the motion with left and right the other way round */
	MC_TOUCH_PART,		/* 34: class */
	MC_CAMERA,			/* 35: kind: shakes the camera, by SHAKE_ */
	MC_MIX_ON,			/* 36: time */
	MC_ATT_PART_ON,		/* 37: class */
	MC_LOOK,			/* 38: LOOK_MOT_: what the head and eyes do (look_mot) */
	MC_CANCEL_KEEP,		/* 39 */
	MC_CANCEL_OFF,		/* 3a */
	MC_MIX_LEN,			/* 3b: time: how long the next motion takes to come in */
	MC_UNK_3C,			/* 3c: tenths; kept, never read */
	MC_UNK_3D,			/* 3d: the same, less than 0 */
	MC_NOP_3E,			/* 3e: one word */
	MC_CHR_SE,			/* 3f: which of the character's sounds of chr_se */
	MC_NOP_40,			/* 40: one word */
	MC_NOP_41,			/* 41: two words */
	MC_FACE_SET,		/* 42: which of face_tbl's faces */
	MC_WAIST_HOLD_CHG,	/* 43: MC_WAIST_HOLD turned over, */
	MC_SKEL_HOLD_CHG,	/* 44: and the same for skel_ang */
	MC_TURN_MIX,		/* 45: degrees, time: MC_TURN_DEG, mixed in over the time */
	MC_LOOP,			/* 46: frame it goes back to */
	MC_FIX_LIMB,		/* 47: limb: the one the waist keeps in place (fix_limb) */
	MC_MOVE_NEXT,		/* 48: counts as the move after it from here */
	MC_POSE_EFF,		/* 49: which effect goes with the pose (pose_eff_set) */
	MC_FADE_IN,			/* 4a: time */
	MC_FADE_OUT,		/* 4b: time */
	MC_HAND_TIME,		/* 4c: hand, shape, time */
	MC_POSE,			/* 4d: value, time: mixes in the pose of a shared motion, for the characters pose_chr marks */
	MC_THROWN_FREE,		/* 4e: the one thrown is let go of (thrown_free) */
	MC_THROWN_LAND,		/* 4f: the one thrown comes down here (thrown_land) */
	MC_TURN_BACK_NEXT,	/* 50: turns right round if a move is cancelled into */
	MC_CHR_SE2,			/* 51: which of chr_se2 */
	MC_CHR_SE1,			/* 52: which of chr_se1 */
	MC_WING,			/* 53: mode, time: what the wings do (wing_mode_set) */
	MC_CROUCH_ON,		/* 54 */
	MC_VOICE_OFF,		/* 55: frames: the character's voice is off for so many, 0 for on again */
	MC_AHEAD_SE,		/* 56: sound, unless the other has more life left */
	MC_POS_EASE,		/* 57: time: a jump to another place is spread over it (pos_ease), 0 for not */
	MC_CHR_VOICE,		/* 58: which of the character's sounds of chr_voice */
	MC_TURN_DEG,		/* 59: degrees: how far mot_turn turns it, -1 for the way its feet stand */
	MC_GAZE,			/* 5a: which script of targets to look at (gaze_start) */
	MC_LOOK_HOLD,		/* 5b: 1: the head turns with the body (look_hold) */
	MC_THROW_OK_ON,		/* 5c: a throw still takes it (PL_INFO.throw_ok) */
	MC_THROW_OK_OFF,	/* 5d */
	MC_AHEAD_FACE		/* 5e: MC_FACE_SET, unless the other has more life left */
} ;

#define MC_END_ALL		-1			/* the script is over */
#define MC_MARK			0x6666		/* passed over */
#define MC_STEP			0x7777		/* a word, motion, a word: as a script's first, going down into a crouch or up out of it (step_set) */
#define MC_NOP_7781		0x7781		/* one word */
#define MC_NOP_7782		0x7782		/* two words */

/* how the frame goes on during a mix (mix_kind) */
#define MIX_PLAY		1		/* at mix_speed */
#define MIX_FRAMES		2		/* over the frames from mix_from to mix_to */
#define MIX_STEP		3		/* with the step */
#define MIX_JUMP		4

/* a hand or foot: where it is, and the way it turns */
typedef struct LIMB {
	Uint8	no;				/* 00: its own number */
	Uint8	upper, lower;	/* 01: its two bones */
	Uint8	joint;			/* 03: the joint its end turns with */
	Sint32	ang_x;			/* 04 */
	Sint32	ang_y;			/* 08 */
	Float	dist;			/* 0c: from where it hangs to its end, */
	Float	dist_sq;		/* 10: and that squared */
	Float	len_upper;		/* 14: how long its two bones are, */
	Float	len_lower;		/* 18 */
	Float	len;			/* 1c: both together, */
	Float	len_sq;			/* 20: and all three squared */
	Float	len_upper_sq;	/* 24 */
	Float	len_lower_sq;	/* 28 */
	VECTOR	root;			/* 2c: where it hangs from, */
	VECTOR	root_std;		/* 38: and where skeleton_std's does */
	VECTOR	to;				/* 44: its end in the world */
	VECTOR	end;			/* 50: the end of it, from its lower bone's joint */
	VECTOR	pos;			/* 5c: from the waist */
	VECTOR	dir;			/* 68: the way its end points */
} LIMB;

#define JOINT_MAX	15
#define MIX_JOINT_MAX	( BODY_JOINT_MAX + LIMB_MAX )

/* the lists of the shared motions; a character's own are its MD_MOTION */
#define mot_common	( ( MOT_DATA ** )0x0C3A0000 )

typedef struct CURVE {
	Sint32	time;			/* 00: the frames since the key */
	Sint32	len;			/* 04: and how many there are to the next */
	Float	a, b;			/* 08: ( ( a * time + b ) * time + slope ) * time + from */
	Float	slope;			/* 10 */
	Float	slope_to;		/* 14 */
	Float	from;			/* 18 */
	Float	to;				/* 1c */
	Sint16	last;			/* 20: the next key is the last */
} CURVE;

/* the curves of a motion: each limb's place, and the waist's */
#define CURVE_WAIST	LIMB_MAX
#define CURVE_MAX	( LIMB_MAX + 1 )

/* a jump from one place to another, made in steps (skel_set) */
typedef struct POS_EASE {
	Float	x, z;			/* 00: the place last frame */
	Float	dx, dz;			/* 08: this frame's step */
	Float	left_x, left_z;	/* 10: what is left of the way */
	Uint8	time;			/* 18: the frames it takes, */
	Uint8	count;			/* 19: and those gone */
	Uint8	on;				/* 1a: 1 when just asked for */
	Uint8	unk_1B;			/* not used */
} POS_EASE;

/* skel_set adds it up, and the next mix uses it (mix_set) */
typedef struct WAIST_CARRY {
	Float	x, y, z;
	Sint16	time;			/* 0c */
	Uint8	mode;			/* 0e: WC_ */
	Uint8	unk_0F;			/* not used */
} WAIST_CARRY;

#define WC_NONE		0
#define WC_ASK		2			/* a throw's script asks for it (MC_CANCEL_KEEP), */
#define WC_ON		3			/* and from the next frame it adds up */

#define LIMB_TURN( pl )	( joint_key[pl] + BODY_JOINT_MAX )	/* those of the limbs' joints */

/* whose body a side has */
typedef struct CHR_SHOWN {
	Uint8	chr;
	Uint8	costume;		/* PL_INFO.costume */
	Uint8	unk_2[2];		/* not used */
} CHR_SHOWN;

/* look_mot, what the script asks of them. 2 changes nothing */
#define LOOK_MOT_NONE	0
#define LOOK_MOT_ON		1		/* the head and the eyes at the target */
#define LOOK_MOT_KEEP	3		/* and here the head's joint stays as the motion set it */
#define LOOK_MOT_OWN	4		/* as the motion has them */

extern Sint16 *common_script[];			/* the scripts of the motions all share */

#define MOT_HELD	0x7777
#define MOT_NONE	0xFFFF
#define POSE_OWN		0			/* the character's own, */
#define POSE_SHARED		1			/* stand_pose or crouch_pose, */
#define POSE_HOLD		2			/* or hold_pose */

extern Float touch_depth ;
#define BR_NONE		0			/* bone_reset: they go on, */
#define BR_NEXT		1			/* the next fight starts them afresh, */
#define BR_NOW		2			/* or the next frame does */
extern Sint8 bone_reset;
extern Sint8 bone_time;					/* frames since that, up to 64 */
extern Sint8 mot_ended[PL_MAX];
extern Sint8 body_shift_on[PL_MAX + 1] ;	/* when set; the last is the pair's */
extern VECTOR body_shift[PL_MAX + 1] ;		/* added to a player's place once, */
extern Sint32 touch_kind[PL_MAX];		/* what its body touches */
extern Sint32 edge_ang[PL_MAX];			/* and the way along it */
extern Uint16 face_lock[PL_MAX];
extern Sint8 scene_keep;				/* a fight that starts now goes on from the scene */
extern Sint8 thrown_free[PL_MAX];
extern Sint8 thrown_land[PL_MAX];		/* the one thrown has come down, by its script */
#define LF_NONE		0
#define LF_ON		1			/* the motion wants it, */
#define LF_READY	2			/* and a frame of it has run */
extern Sint8 limb_fit[PL_MAX];			/* the ends of its limbs are moved to fit its own body (LIMB_ROOT_SET) */
extern Sint8 tilt_on[PL_MAX];			/* body_tilt is on */
extern POS_EASE pos_ease[PL_MAX];
extern Sint16 mot_held[PL_MAX];		/* MOT_HELD while the curves are held at the motion's end */
extern Uint8 turn_back_next[PL_MAX];
extern WAIST_CARRY waist_carry[PL_MAX];	/* the hips' travel over a throw's cancel */
extern Sint16 foot_keep[PL_MAX];		/* PL_INFO.foot, as it was at the cancel */
#define FK_NONE		0			/* foot_keep_on: foot_keep isn't used, */
#define FK_ASK		2			/* the script asks for it (MC_CANCEL_KEEP), */
#define FK_KEPT		3			/* and it is taken: for the move cancelled into */
extern Uint8 foot_keep_on[PL_MAX];
extern Uint8 kasumi_put[PL_MAX];		/* KASUMI's motion 0x101 keeps her 1.3 from the other, on this side: */
extern Sint16 kasumi_put_ang[PL_MAX];
extern Sint16 *joint_key[PL_MAX][MIX_JOINT_MAX];		/* the motion's turns, at the frame shown */
extern Sint16 *limb_key[PL_MAX][LIMB_MAX];				/* the limbs', about x and y */
extern CURVE_KEY *curve_key[PL_MAX][CURVE_MAX][3];		/* the key each curve comes from */
extern Sint16 *mot_script[PL_MAX];		/* the script's next word */
extern Sint16 body_tilt[PL_MAX][2];		/* how a body that lies follows the slope under it, and the way from
										   its waist to its head */
extern JOINT joint[PL_MAX][JOINT_MAX];
extern VECTOR waist_pos[PL_MAX];
extern VECTOR waist_to[PL_MAX];			/* where the mix takes the waist */
extern VECTOR waist_ofs[PL_MAX];
extern VECTOR foot_pos[PL_MAX];			/* the end of the foot an attack is made with */
extern JOINT joint_add[PL_MAX][JOINT_MAX];
extern VECTOR waist_add[PL_MAX];
extern Uint8 mix_on[PL_MAX];
extern VECTOR limb_add[PL_MAX][LIMB_MAX];
extern Sint16 limb_add_x[PL_MAX][LIMB_MAX];
extern Sint16 limb_add_y[PL_MAX][LIMB_MAX];
extern Sint16 pose_no[PL_MAX];		/* the shared motion whose pose is mixed in */
extern Uint16 pose_ang[PL_MAX];			/* the way its chest points */
#define PO_NONE		0
#define PO_ON		1
#define PO_NEW		2			/* just asked for */
extern Sint8 pose_on[PL_MAX];
extern Float pose_rate[PL_MAX];		/* how much of it, 0..1 */
extern Float pose_rate_add[PL_MAX];		/* and what that grows by a frame */
extern JOINT pose_joint_to[PL_MAX][JOINT_MAX];			/* the limbs' joints first, then the body's */
extern VECTOR pose_limb_pos[PL_MAX][LIMB_MAX];		/* where each limb ends */
extern Sint32 pose_limb_ang[PL_MAX][LIMB_MAX][2];		/* about x and y */
extern Float pose_waist_y[PL_MAX];
extern Sint16 mix_time[PL_MAX];			/* the frames the mix still takes */
extern Sint32 waist_ang[PL_MAX];		/* PL_INFO.ang, but for a motion with waist_ang_hold set */
extern Sint32 skel_ang[PL_MAX] ;		/* the way the skeleton is turned, a quarter from PL_INFO.ang */
extern Sint32 skel_ang_keep[PL_MAX];	/* skel_ang, while the motion holds it */
extern Sint16 ang_old[PL_MAX];			/* PL_INFO.ang last frame */
extern Uint8 turn_back_on[PL_MAX];		/* the motion turns it right round */
extern Float mot_speed[PL_MAX];
extern Float mot_time[PL_MAX];			/* the time it has run, in frames */
extern Sint32 mot_count[PL_MAX];		/* the frames it has run */
#define FRAME_LOOP	( -2 )		/* mot_frame: at the end, and back to mot_loop from here */
extern Sint16 mot_frame[PL_MAX];		/* the frame shown */
extern Sint16 mot_shown[PL_MAX];		/* the motion being played */
extern Uint16 mot_no[PL_MAX];			/* the motion to set, MOT_NONE for none */
extern Sint16 mot_wait[PL_MAX];			/* the frame the script waits for, -1 for none */
extern Sint16 mot_top[PL_MAX];			/* the frame the motion starts at */
extern Sint16 mot_stop[PL_MAX];
extern Uint8 step_kind[PL_MAX];			/* STEP_: going down into a crouch, or up; 0 for neither */
extern Uint8 step_kind_old[PL_MAX];
extern Sint16 step_time[PL_MAX];		/* the frames left of the step */
extern Float step_rate[PL_MAX];			/* the part of a frame the step is on by */
extern Uint8 throw_hit_no[PL_MAX];		/* the hits a throw has made */
extern Sint16 mot_turned[PL_MAX];		/* mot_turn has turned it */
extern Uint8 crouch_swap[PL_MAX];
extern Uint8 turn_pose[PL_MAX];
extern Sint16 mot_hold[PL_MAX];			/* the frames the motion is still held */
extern Uint8 free_set[PL_MAX];
extern Uint8 hold_ok_on[PL_MAX];		/* the script lets the attack be held: PL_INFO.hold_ok next */
extern Uint8 throw_ok_on[PL_MAX];
extern Uint8 att_on[PL_MAX];			/* the attack can hit */
extern Uint8 mot_restart[PL_MAX];
extern Sint32 hit_se[PL_MAX];			/* the sound the other makes when it is hit, */
extern Sint32 counter_se[PL_MAX];		/* and for a counter hit */
extern Float unk_0C258954[PL_MAX];		/* set, never read */
extern Sint16 bounce_slow[PL_MAX];		/* MC_BOUNCE's number */
extern Uint8 turn_set[PL_MAX];
extern Uint8 mot_turn_off[PL_MAX];
extern Uint8 fade_on[PL_MAX];
extern Float fade_rate[PL_MAX];			/* how wide the player is drawn, 1 as it is */
extern Float fade_add[PL_MAX];
extern Uint8 mot_waited[PL_MAX];		/* the frame the script waits for has come */
extern Uint16 mot_move_old[PL_MAX];		/* the move, */
extern Uint8 mot_act_old[PL_MAX];		/* and what it was doing, before this motion */
extern Uint8 waist_ang_hold[PL_MAX];
extern Uint8 skel_ang_hold[PL_MAX];
extern Uint8 hand_shape[PL_MAX][2];
extern Sint8 pose_kind[PL_MAX];			/* the pose its motion starts from: */
extern Sint16 face_no[PL_MAX];
extern Uint8 mot_skip;					/* the script is being run up to the frame it starts at */
extern Uint8 mix_kind[PL_MAX];			/* MIX_ */
extern Float mix_speed[PL_MAX];
extern Sint32 mix_to[PL_MAX];			/* the frame mixed into, */
extern Sint32 mix_time_max[PL_MAX];
extern Sint16 mix_from[PL_MAX];			/* and the one it starts from */
extern Sint32 mix_len[PL_MAX];
extern Uint8 shape_flip[PL_MAX] ;
#define LIMB_ARM2	0
#define LIMB_ARM	1
#define LIMB_LEG2	2
#define LIMB_LEG	3
extern LIMB limb[PL_MAX][LIMB_MAX];
extern Sint16 frame_max[PL_MAX];		/* a mix goes no further, 0 for any */
extern Sint8 mix_timed_on[PL_MAX];		/* MC_MIX_TIMED: 0 for no mix in the time its move gives (time_mix) */
extern Sint32 mot_turn_deg[PL_MAX];		/* the degrees the motion turns the player as it starts, -1 for as its feet stand */
/* fix_limb; for move_foot -1 each is the other side's */
#define FIX_LEG		1
#define FIX_LEG2	2
#define FIX_ARM		3
#define FIX_ARM2	4
extern Sint8 mix_fix_limb[PL_MAX];		/* and in the mix to it */
extern Sint8 next_fix_limb[PL_MAX];		/* the one the script asks for */
extern Sint8 fix_limb[PL_MAX];		/* the limb (FIX_) that stays in place along z as the motion starts */
extern Sint16 mix_time_new[PL_MAX];		/* the frames its script asks the mix to take, 0 for none */
#define LOOP_NONE	0
#define LOOP_ON		( -1 )		/* it has no end */
#define LOOP_STOP	( -2 )		/* the script stops it after this frame, */
#define LOOP_STOPPED	( -3 )	/* and it stands still */
extern Sint16 mot_loop[PL_MAX];			/* the frame it goes back to, or LOOP_ */
extern Uint8 mot_cut[PL_MAX];		/* the script ends the motion at once */
extern Sint8 look_mot[PL_MAX];
extern Sint8 look_hold[PL_MAX];
extern PL_POS body_front[PL_MAX];		/* a unit in front of each one's waist, the way its belly points, */
extern PL_POS body_up[PL_MAX];			/* and a unit above it, toward its head (body_front) */
extern MATRIX joint_mtx;
extern CURVE curve[PL_MAX][CURVE_MAX][3];				/* x, y and z */
extern Uint8 touch_part_on[PL_MAX];		/* the script has set them */
extern CHR_SHOWN chr_shown[PL_MAX];
extern Uint8 unk_0C259232[26];		/* never used */
extern Uint8 bone_mode_old;				/* fight_stat last frame */
extern Sint8 scene_link_on;				/* a scene that a fight goes on from is on, */
extern Uint8 scene_link_no;				/* its row in scene_link_tbl */

/* only plmotion.c uses step_kind_old, mix_timed_on and unk_0C259232: they stand here for the order */

/* the motion is over: another may be set once it is no longer held */
#pragma inline( mot_end_set )
static void mot_end_set( Sint32 pl )
{
	if( mot_loop[pl] >= 0 ) {
		if( mot_hold[pl] == 0 ) pl_info[pl].move_stat = MV_END ;
		mot_frame[pl] = 0 ;
	}
}

/* plmotion.c */
extern void mot_start( Sint32 pl ) ;
extern Uint8 step_set( Sint32 pl ) ;
extern void mot_script_set( Sint32 pl ) ;
extern void joint_turn( Sint32 pl, Sint32 ang ) ;
extern void joint_ang_get( JOINT *j ) ;
extern void limb_turn( Sint32 pl, Sint32 ang ) ;
extern void mot_voice( Sint32 pl ) ;
extern void chr_se1_set( Sint32 pl, Sint16 no ) ;
extern void chr_se2_set( Sint32 pl, Sint16 no ) ;
extern void mot_work_clr( Sint32 pl ) ;
extern Sint32 mix_timed_ck( Sint32 pl ) ;
extern Sint32 mix_time_get( Sint32 pl ) ;
extern void mot_se( Sint32 pl, Sint32 no ) ;
extern void mot_se_ch( Sint32 pl, Uint32 no ) ;
extern Sint32 life_ahead_ck( Sint32 pl ) ;
extern void hand_set( Sint32 pl, Sint32 hand, Sint32 shape, Sint32 time ) ;
extern void mot_script_skip( Sint32 pl ) ;
extern void mot_script_run( Sint32 pl ) ;

/* plmix.c */
extern void mix_main( Sint32 pl ) ;
extern void mix_step( Sint32 pl ) ;
extern void stand_pose_set( Sint32 pl ) ;
extern void mix_set( Sint32 pl ) ;
extern void joint_mix_set( Sint32 pl, Sint32 no, JOINT *to ) ;
extern void limb_mix_set( Sint32 pl, Sint32 no, Sint16 *to ) ;

/* plcurve.c */
extern void waist_ofs_get( Sint32 pl, Sint32 frame ) ;
extern void curve_start( Sint32 pl ) ;
extern Sint32 curve_hold_ck( Sint32 pl ) ;
extern Sint32 curve_step( Sint32 pl, Sint32 on ) ;
extern void curve_next( CURVE *c, CURVE_KEY *key ) ;
extern void curve_set( CURVE *c, CURVE_KEY *key ) ;
extern void curve_to_set( CURVE *c, CURVE_KEY *key ) ;
extern void curve_len_set( CURVE *c, CURVE_KEY *key ) ;

/* plbone.c */
extern void pl_bone_task( void ) ;
extern void pl_bone_init( void ) ;
extern void pl_bone_start( void ) ;
extern void pl_bone_end( void ) ;
extern void pl_motion_main( Sint32 pl ) ;
extern void scene_link_ck( void ) ;
extern void scene_link_set( void ) ;
extern void pl_show( Sint32 pl ) ;
extern void pl_show_main( Sint32 pl ) ;
extern void pl_show_pose( Sint32 pl ) ;
extern void pl_show_draw( Sint32 pl ) ;
extern void pl_show_set( Sint32 pl ) ;
extern void pl_show_start( void ) ;
extern void pl_show_end( void ) ;
extern void pl_show_init( void ) ;
extern Sint32 guard_step_ck( Sint32 pl ) ;

/* plturn.c */
extern void script_mark_set( Sint32 pl ) ;
extern void mot_frame_end( Sint32 pl ) ;
extern void wall_push_main( void ) ;

/* plreset.c */
extern void mot_init( void ) ;
extern void mot_pl_init( Sint32 pl ) ;
extern void limb_init( Sint32 pl, Sint32 chr ) ;
extern void mot_old_clear( Sint32 pl ) ;

/* plframe.c */
extern void mot_play( Sint32 pl ) ;
extern Sint32 mot_time_run( Sint32 pl ) ;
extern void mot_pos_set( Sint32 pl ) ;
extern void mot_ang_set( Sint32 pl, Sint32 n ) ;
extern void pose_mix( Sint32 pl, Sint32 n ) ;
extern void pose_get( Sint32 pl, Sint32 no ) ;
extern void pose_pos_mix( VECTOR *p, VECTOR *to, Sint32 ang, Float rate ) ;
extern void pose_joint_get( JOINT *j ) ;
extern void pose_joint_mix( JOINT *j, JOINT *to, Sint32 ang, Float rate ) ;
extern void pose_ang_mix( Sint32 *a, Sint32 *to, Sint32 ang, Float rate ) ;
extern void mot_set( Sint32 pl, Sint32 no ) ;
extern void mot_data_set( Sint32 pl, MOT_DATA *list ) ;

/* plskel.c */
extern void waist_step( Sint32 pl ) ;
extern void skel_set( Sint32 pl ) ;
extern void limb_to_set( Sint32 pl ) ;
extern void limb_dir_set( Sint32 pl ) ;
extern void trunk_set( Sint32 pl ) ;

/* pllimb.c */
extern void limb_bone_set( Sint32 pl ) ;

#endif
