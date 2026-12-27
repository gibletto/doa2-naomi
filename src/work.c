/* The work that the whole game shares. Variables only: the headers at the end say what they are. SHC lays
   them out in the order it first sees their names, so those headers come last. */
#include "types.h"
#include "sega.h"
#include "player.h"
#include "model.h"
#include "hitmap.h"
#include "viewcol.h"
#include "view.h"
#include "backup.h"

Sint32 scroll_x, scroll_z ;
Uint8 unk_0C253220 ;
Uint8 stg_no[2] ;
Uint8 unk_0C253223[5] ;
MATRIX view_mtx ;
Uint8 unk_0C253268 ;
Uint8 unk_0C253269[163] ;
Uint8 game_mode ;
Uint8 pause_page ;
Uint8 unk_0C25330E[10] ;
STG_DISP stg_disp ;
Float replay_time ;
Uint8 pl_shine[CHR_SLOT_MAX] ;
Uint8 mlt_on ;
Float fog_table[129] ;
Float fog_density ;
Uint32 fog_color ;
VIEW_COLOR view_color ;
Uint8 intro_pl ;
Uint8 intro_done ;
Uint8 body_part_none[2] ;
Uint8 edge_drop_on ;
Uint8 stg_part ;
Float body_rate ;
Uint8 vs_cnt ;
Uint8 vs_stg02[2] ;
Uint8 costume_secret[2] ;
Uint8 vs_bgm ;
Uint8 vs_stg_sel ;
Uint8 stg_burst ;
Uint8 stg_part_now ;
Uint32 stg_bits ;
VECTOR blow_pos ;
Uint8 blow_on ;
Uint8 start_cont ;
Uint8 win_pose ;
Uint8 sel_step ;
Uint8 unk_0C25357C ;
Uint8 com_new[2] ;
Uint8 finish_blur ;
Uint8 morph_off ;
Uint8 mono_on ;
Uint8 screen_req ;
Uint8 poly_load ;
POLY_CUT poly_cut ;
Uint8 join_off ;
Uint8 pl_new ;
Uint8 stg_bank ;
Uint8 stg_reload ;
Uint16 tag_life[2][2] ;
Uint8 pl_new_cmd ;
Uint8 tag_next ;
Uint8 scene_first ;
Uint8 scene_now ;
Uint8 play_sec_on[2] ;
Uint8 bounce_ok[2] ;
Sint32 best_stage_time[BEST_MAX][REC_STG_MAX] ;
PL_WAIT pl_wait[2] ;
Uint8 row_pl ;
Uint8 row_next ;
Uint32 round_best[2] ;
Uint8 unk_0C25364C[9] ;
Uint8 start_1p ;
Uint8 start_2p ;
Uint32 play_sec_pl[2] ;
Uint8 unk_0C253660[8] ;
Sint32 surv_score ;
Uint8 cont_sel_on ;
Sint8 story_life[2] ;
Uint8 unk_0C25366F[11] ;
Uint16 cmd_trg[PL_MAX] ;
Uint8 unk_0C25367E[4] ;
Uint16 cmd_on[PL_MAX] ;
Uint16 cmd_old[PL_MAX] ;
Uint8 unk_0C25368A[22] ;
STG_SIDE stg_side ;
Uint8 att_hit_done[PL_MAX] ;
Sint16 move_foot[PL_MAX] ;
Uint8 unk_0C2536B2[6] ;
VECTOR bone_ball[PL_MAX][ATT_PART_MAX] ;
Float bone_ball_r[PL_MAX][ATT_PART_MAX] ;
VECTOR body_ball[PL_MAX][BODY_PART_MAX] ;
Float body_ball_r[PL_MAX][BODY_PART_MAX] ;
PART touch_part[PL_MAX][TOUCH_PART_MAX] ;
CAPSULE touch_capsule[PL_MAX][TOUCH_PART_MAX] ;
Float touch_capsule_r[PL_MAX][TOUCH_PART_MAX] ;
VECTOR touch_ball[PL_MAX][TOUCH_PART_MAX] ;
Float touch_ball_r[PL_MAX][TOUCH_PART_MAX] ;
CAPSULE body_capsule[PL_MAX][BODY_PART_MAX] ;
Float body_capsule_r[PL_MAX][BODY_PART_MAX] ;
VECTOR att_ball[PL_MAX][ATT_PART_MAX] ;
Float att_ball_r[PL_MAX][ATT_PART_MAX] ;
Uint8 hit_att_part[PL_MAX] ;
Uint8 hit_body_part[PL_MAX] ;
VECTOR bone_move[2][BONE_MAX][2] ;
PART att_part[PL_MAX][ATT_PART_MAX] ;
PART body_part[PL_MAX][BODY_PART_MAX] ;
PART bone_part[PL_MAX][ATT_PART_MAX] ;
PL_INFO pl_info[PL_MAX] ;
Uint8 unk_0C2545C4[4] ;
MATRIX pl_mtx[MODEL_MAX] ;
MATRIX bone_mtx[MODEL_MAX][BONE_MTX_MAX] ;
Float bone_pos[MODEL_MAX][BONE_POS_MAX][3] ;
Uint8 game_hold ;
Uint8 time_left ;
Uint8 time_frac ;
Uint8 time_full ;
Uint8 time_rate ;
Uint8 clock_min ;
Uint8 clock_sec ;
Uint8 clock_frm ;
Uint8 cam_side_now ;
Float pl_dist ;
Sint32 view_ang ;
Uint8 cam_kind_now ;
Sint8 cam_shake_now ;
Sint32 cam_ang_x ;
Sint32 cam_ang_y ;
Sint32 cam_ang_z ;
Float cam_x, cam_y, cam_z ;
Float cam_look_x ;
Float cam_look_y ;
Float cam_look_z ;
Float cam_fov ;
Uint8 unk_0C256138[12] ;
Float stg_box_w ;
Float stg_box_d ;
Float stg_out_w ;
Float stg_out_d ;
Uint8 unk_0C256154[4] ;
Uint8 stage_cnt ;
Uint8 round_no ;
Uint8 round_num ;
Uint8 vs_stg_no ;
Uint8 unk_0C25615C ;
Uint8 show_stg ;
Uint8 unk_0C25615E[3] ;
Uint8 com_level_no ;
Uint8 main_pl ;
Uint8 win_row ;
Uint8 sel_done ;
Uint8 game_end ;
Uint8 attract_on ;
Uint8 round_over ;
Uint8 match_ready ;
Uint8 join_1p ;
Uint8 join_2p ;
Uint8 game_state ;
Uint8 play_stat ;
Uint8 fight_stat ;
Uint8 cont_on ;
Uint8 cont_count ;
Uint8 win_pl ;
Uint8 win_need ;
Uint16 life_max[2] ;
Uint8 join_pl ;
Uint8 round_start ;
Uint8 unk_0C256178 ;
Uint8 unk_0C256179 ;
Uint8 unk_0C25617A ;
Uint8 announce_no ;
Uint8 unk_0C25617C ;
Uint8 result_no ;
Uint8 attract_scene ;
Uint8 unk_0C25617F ;
Uint16 replay_frame ;
Uint32 game_sec[2] ;
Uint8 unk_0C25618C[16] ;
Uint16 time_start ;
Uint16 time_active ;
Uint16 time_recover ;
Uint16 time_mix ;
Uint16 time_wall ;
Uint16 time_turn_end ;
Uint8 unk_0C2561A8[4] ;
Uint8 difficult ;
Uint8 unk_0C2561AD ;
Uint8 cont_ok ;
Uint8 unk_0C2561AF ;
Uint8 win_limit ;
Uint8 last_hit_kind ;
Uint16 last_hit_move ;
Uint8 joined[2] ;
Uint8 unk_0C2561B6 ;
Uint8 mode_pl[2] ;
Uint8 unk_0C2561B9[5] ;
Uint8 all_clear ;
Uint8 unk_0C2561BF ;
Uint8 unk_0C2561C0 ;
Uint8 unk_0C2561C1 ;
Uint8 unk_0C2561C2 ;
Uint8 unk_0C2561C3[5] ;
Uint8 mode_sel ;
Uint8 unk_0C2561C9[3] ;
Uint8 unk_0C2561CC ;
Uint8 last_chr[2] ;
Uint8 last_costume[2] ;
UNK_PAIRS unk_0C2561D1 ;
Uint8 unk_0C2561DF[514] ;
Uint8 opp_new ;
Uint8 opp_chr[OPP_MAX] ;
Uint8 scroll_cell ;
Uint8 continue_num ;
Uint8 continue_old ;
BACKUP backup[1] ;
Float pos_moved[2] ;
Sint16 team_chr[2][5] ;
Sint16 team_costume[2][5] ;
Sint16 sel_num[2] ;
Uint8 sel_pl_on[2] ;
Uint8 unk_0C257B1E[2] ;
Sint16 sel_chr[2][5] ;
Sint16 sel_costume[2][5] ;
Uint16 voice_off[PL_MAX] ;
Uint8 unk_0C257B4C[2] ;
Uint8 game_pl ;
Uint8 unk_0C257B4F ;
Uint8 time_no ;
Uint8 unk_0C257B51 ;
Uint8 fall_level ;
Uint8 drop_level ;
Uint8 life_dec[2] ;
Uint8 cont_sel_ok ;
Uint8 handicap_1p ;
Uint8 handicap_2p ;
Uint32 stage_time[STAGE_TIME_MAX] ;
Uint8 unk_0C257B78[68] ;

#include "attract.h"
#include "bounce.h"
#include "camera.h"
#include "command.h"
#include "fight.h"
#include "gamenow.h"
#include "announce.h"
#include "select.h"
#include "game.h"
#include "continue.h"
#include "judge.h"
#include "light.h"
#include "plbody.h"
#include "pldraw.h"
#include "plhit.h"
#include "plmain.h"
#include "plmorph.h"
#include "plpos.h"
#include "plwork.h"
#include "screen.h"
#include "scroll.h"
#include "sound.h"
#include "stg.h"
#include "stgnow.h"
#include "system.h"
#include "team.h"
#include "winpose.h"
