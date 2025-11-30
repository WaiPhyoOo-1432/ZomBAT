//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu
//			 chen.z@digipen.edu


#include "cprocessing.h"
#include "timer.h"
#include "player.h"

CP_Vector g_mouse_position;
int g_alpha = 255;
CP_BOOL g_alpha_flag;

float g_exit_timer;

//camera

CP_Vector g_offset;
Timer g_shake_timer;

//freeze frame
Timer g_hit_timer;
CP_BOOL g_hit_bool;

//=========assets=========
//==========font==========
CP_Font g_font;
CP_Font g_font_ross;
CP_Font g_font_bold;
//==========image=========
CP_Image g_tilemap_map;
CP_Image g_tilemap_player;
CP_Image g_bat;
CP_Image g_bat_charged;
CP_Image g_zombie;
CP_Image g_zombie_hair;
CP_Image g_zombie_runner;
CP_Image g_fx_circle;
CP_Image g_tilemap_cursor;
CP_Image g_tilemap_player_hit;
CP_Image g_tilemap_keyboard;
CP_Image g_os;
CP_Image g_inv;
CP_Image g_fk;
CP_Image g_arm;
CP_Image g_med;
CP_Image g_pills;
CP_Image g_bottle;
CP_Image g_logo;

//=========================
int g_ai_status;
int g_Level;

int g_leaderboard_total_count;
//player
struct Player g_pl1;

//debug mode
int g_isDebug;

int g_start;
int g_JP_combo;