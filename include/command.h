/* A fighter's input as commands: the moves it asks for, and the frame's work on both players
   (command.c). */
#ifndef COMMAND_H
#define COMMAND_H

#include "types.h"
#include "key.h"
#include "player.h"
#include "com.h"

#define CMD_QUEUE_MAX	4		/* moves that can wait */
#define CMD_TIME_MAX	999		/* where the counts of frames stop */

/* the command code's lever and buttons (pad_to_cmd) */
#define CMD_UP		0x20
#define CMD_DOWN	0x10
#define CMD_LEFT	0x80
#define CMD_RIGHT	0x40
#define CMD_B1		0x01
#define CMD_B2		0x02
#define CMD_B3		0x04
#define CMD_LEVER	( CMD_LEFT | CMD_RIGHT | CMD_UP | CMD_DOWN )

/* the ways to get up (getup_tbl's rows), as the player lies: to the other, away, or to a side */
enum {
	GETUP_PLACE, GETUP_FRONT, GETUP_BACK, GETUP_DOWN, GETUP_UP,
	GETUP_NONE = 0xFF		/* the move isn't one of them (getup_dir_get) */
};

/* how far one who lies is (down_step) */
#define DOWN_STEP_WAIT		0		/* cmd_wait to go */
#define DOWN_STEP_GETUP		1		/* it can get up */

#define CMD_LANE_ACROSS		0xFF	/* cmd_lane across the view */

/* a guard given by the lever's push (guard_trg_main) */
typedef struct GUARD_TRG {
	Uint8	guard;			/* PL_INFO.guard */
	Sint8	time;			/* frames it lasts */
	Sint8	wait;			/* frames until another counts */
} GUARD_TRG;

/* of the shared work (work.c) */
extern Uint8 com_new[2];
extern Uint16 cmd_trg[PL_MAX];		/* the pad's bits (CMD_) pressed now */
extern Uint16 cmd_on[PL_MAX];		/* held */
extern Uint16 cmd_old[PL_MAX];		/* held last frame */
extern Uint8 com_level_no;

/* the work of the commands and of the computer player, in its order in memory: command.c takes it from here */
extern Uint8 com_level_row;
extern Sint32 com_run_cnt;
extern Sint32 cmd_off;
extern Uint8 unk_0C252DFC[24];		/* never used */
extern Sint32 unk_0C252E14;		/* cleared, never read */
extern Sint32 down_held[PL_MAX];
extern Sint32 free_way[PL_MAX];		/* 1 while the player walks round the other (the "FREE WAY") */
extern Uint8 free_way_on[PL_MAX];	/* the lever that gave the way it goes */
extern Uint8 unk_0C252E2A[10];		/* never used */
extern Sint32 free_way_now[PL_MAX];	/* the way it goes, as on a keypad, -1 for none */
extern Sint32 cmd_list_no;
extern Sint32 cmd_list_kind;
extern Sint32 cmd_list_common;
extern Sint32 stance_now;		/* cmd_info->stance as the frame begins; never read */
extern Sint32 down_keys[PL_MAX];
extern Sint32 down_max[PL_MAX];
extern Float front_y;			/* how much higher the other's body_front is; never read */
extern Float unk_0C252E60;		/* set, never read */
extern Sint32 free_way_time[PL_MAX];
extern Uint16 unk_0C252E6C;		/* never but MOVE_NONE */
extern Uint8 unk_0C252E6E;		/* cleared, never read */
extern Uint8 unk_0C252E6F;		/* cleared, never read */
extern Uint8 unk_0C252E70;		/* cleared, never read */
extern Uint8 unk_0C252E71;		/* cleared, never read */
extern Sint8 com_stage;
extern Uint8 com_kind_old[PL_MAX];
extern Sint8 com_ready_step[PL_MAX];
extern Sint8 com_ready_on[PL_MAX][3];
extern Uint8 unk_0C252E7D[4];		/* never used */
extern Uint8 dummy_no;			/* DUMMY_ */
extern Uint8 dummy_no_old;		/* dummy_no as last used; never read */
extern Uint8 unk_0C252E83;		/* never used */
extern Uint8 unk_0C252E84;		/* cleared, never read */
extern Uint8 unk_0C252E85[13];		/* never used */
extern Uint8 cmd_pl;				/* the player being looked at */
extern Uint8 cmd_opp;				/* and the other */
extern Uint8 unk_0C252E94[4];		/* never used */
extern Uint16 cmd_move;				/* the move found, 0xFFFF for none */
extern PL_INFO *cmd_info;			/* their pl_info */
extern PL_INFO *cmd_opp_info;
extern Uint8 throw_next_ok[PL_MAX];
extern Uint8 att_next_ok[PL_MAX];
extern Uint16 move_time[PL_MAX];	/* frames into the move */
extern Uint16 move_time_old[PL_MAX];	/* and how long the one before went on */
extern Uint8 cmd_act[PL_MAX];	/* what the player's command code is doing, now, */
extern Uint8 cmd_act_old[PL_MAX];	/* last frame, */
extern Uint8 cmd_act_old2[PL_MAX];	/* and the one before */
extern Uint16 cmd_req[PL_MAX];		/* the move each asks for this frame */
extern Uint8 unk_0C252EBA[2];		/* never used */
extern Uint16 move_now[PL_MAX];
extern Uint16 cmd_req_old[PL_MAX];	/* the last one asked for */
extern Uint8 cmd_first;
extern Uint8 unk_0C252EC5[2];		/* never used */
extern Uint8 unk_0C252EC7;		/* set, never read */
extern Uint8 unk_0C252EC8[2];		/* never used */
extern Sint16 crouch_time[PL_MAX];
extern Sint16 cmd_req_time[PL_MAX];	/* frames since */
extern Uint8 cmd_back[PL_MAX];		/* 1 with the back turned */
extern Uint8 cmd_mirror[PL_MAX];	/* left and right change places */
extern Uint8 cmd_lane[PL_MAX];		/* 0 or 1 facing along the view, or CMD_LANE_ACROSS */
extern Sint16 cmd_wait[PL_MAX];		/* frames until it can move */
extern Sint16 down_cnt[PL_MAX];
extern Uint8 down_step[PL_MAX];	/* DOWN_STEP_ */
extern Uint8 opp_move_last[PL_MAX];
extern Uint16 cmd_queue[PL_MAX][CMD_QUEUE_MAX];	/* the moves waiting, 0xFFFF for none */
extern Sint8 cmd_queue_num[PL_MAX];
extern Uint8 unk_0C252EF6[14];		/* never used */
extern COM_LEVEL *com_level;
extern COM_WORK com_work[PL_MAX];
extern COM_WORK *com_wk;			/* cmd_pl's */
extern COM_PARAM *com_param;		/* its COM_WORK.param */
extern Uint8 com_list_done;
extern Uint8 unk_0C253101[5];		/* never used */
extern Sint16 unk_0C253106;		/* set, never read */
extern Sint16 att_start[PL_MAX];
extern Sint16 att_active[PL_MAX];
extern Sint16 att_recover[PL_MAX];
extern Sint16 att_left[PL_MAX];
extern Uint8 unk_0C253118[4];		/* never used */
extern Uint8 act_old[PL_MAX];		/* the _old are pl_info as the last frame left it */
extern Uint8 part_old[PL_MAX];
extern Uint16 move_old[PL_MAX];
extern Uint16 move_next_old[PL_MAX];
extern Uint8 cmd_stat_old;
extern Sint16 life_old[PL_MAX];
extern Uint8 match_ready_old;
extern Uint8 free_old[PL_MAX];
extern Uint8 move_stat_old[PL_MAX];
extern Uint8 crouch_old[PL_MAX];
extern Uint8 fall_old[PL_MAX];
extern Uint8 act_last[PL_MAX];
extern Sint8 cmd_init_wait;
extern Sint8 com_init_wait;
extern Sint16 cancel_cnt;		/* frames a throw's or hold's move has been in MV_CANCEL; never read */
extern Sint16 throw_next_lock[PL_MAX];
extern Uint8 auto_guard;			/* the debug menu's; nothing reads it */
extern Uint8 unk_0C253143[3];		/* never used */
extern KEY_HIST key_hist[PL_MAX];
extern KEY_HIST *cmd_hist;			/* cmd_pl's */
extern Uint8 unk_0C2531D0[5];		/* never used */
extern Uint8 hist_past;
extern Uint8 hist_past_on;
extern Sint16 throw_next_from[PL_MAX];
extern Uint8 throw_next_miss[PL_MAX];	/* 1 as the player asks too soon, or for no move there is */
extern Sint16 throw_next_to;
extern Sint16 throw_next_len;
extern Uint8 hold_disp_old[PL_MAX];
extern Sint16 att_view_ang[PL_MAX];
extern GUARD_TRG guard_trg[PL_MAX];
extern Uint8 unk_0C2531EE[2];		/* never used */
extern Uint16 move_last[PL_MAX];
extern Uint8 com_log_ans;
extern Uint8 com_log_on;
extern Sint16 hold_cnt[PL_MAX][3];
extern Float mash_speed[PL_MAX];		/* a move's speed, raised by working the lever and buttons */
extern Sint32 com_hold_easy[PL_MAX];
extern Uint8 unk_0C253214[4];		/* never used */

/* command.c */
extern Uint16 pad_to_cmd( Uint16 pad ) ;
extern void cmd_task( void ) ;
extern void cmd_init_check( void ) ;
extern void cmd_dir_set_all( void ) ;
extern void cmd_dir_set( Uint8 pl, Sint32 ang, Sint32 dir ) ;
extern void cmd_wait_set( void ) ;
extern Uint8 cmd_ok( Sint16 no ) ;
extern void cmd_guard_set( void ) ;
extern Uint8 move_getup_ck( Uint16 move ) ;
extern Uint8 move_getup_att_ck( Uint16 move ) ;
extern Uint8 move_hold_ck( Uint16 move ) ;
extern Sint32 move_3e_ck( Uint8 move ) ;
extern Sint32 opp_att_even_ck( void ) ;
extern Sint32 opp_att_odd_ck( void ) ;
extern Uint8 act_free_ck( void ) ;
extern Uint8 act_free_ck2( void ) ;
extern Uint8 ryu_move_ck( Uint8 pl ) ;
extern Uint8 wall_ck( Uint8 pl, Float dist, Sint32 ang ) ;
extern Sint32 stage_out_ck( Float x, Float z ) ;
extern Uint16 cmd_rand( Uint16 n ) ;
extern Sint32 hit_side_move_get( Uint8 pl, Uint8 no ) ;
extern Sint32 getup_move_get( Uint8 pl, Uint8 no ) ;
extern Uint8 getup_dir_get( Uint16 move ) ;
extern Uint8 opp_move_ck( Uint8 pl ) ;
extern Uint8 move_list_ck( Uint16 move, Uint16 *list ) ;
extern Sint32 cmd_same( Sint32 a ) ;
extern void hold_disp( void ) ;
extern void cmd_place_end( void ) ;
extern void cmd_place_main( void ) ;
extern void cmd_place_set( void ) ;
extern Sint32 cmd_down_ck( Sint32 pl ) ;
extern Sint32 cmd_b1_ck( Sint32 pl ) ;

#endif
