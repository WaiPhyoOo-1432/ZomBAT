//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu
//			 chen.z@digipen.edu

#ifndef GLOBAL_HEADER
#define GLOBAL_HEADER

#include "cprocessing.h"
#include "timer.h"

#define red	0xFF0000FF
#define yellow 0xFDFF00FF
#define green 0x00FF00FF
#define blue 0x0000FFFF
#define white 0xFFFFFFFF
#define black 0x000000FF
#define grey 0x808080FF
#define transparent 0x00000000

#define GRID_WIDTH 64
#define GRID_HEIGHT 64
#define MAXGRID_I 64
#define MAXGRID_J 64

#define MAX_ACCELERATION 2000
#define MAX_VELOCITY 2000
#define MAX_ENEMIES 30

#define MAX_LEADERBOARD 8
//global variable

extern CP_Font g_font;
extern CP_Font g_font_bold;
extern CP_Font g_font_ross;
extern CP_Vector g_mouse_position;
extern CP_BOOL g_alpha_flag;


//transition effect between state
extern int g_alpha;
extern float g_exit_timer;

extern Timer g_hit_timer;
extern CP_BOOL g_hit_bool;

extern struct Player g_pl1;

//camera

extern CP_Vector g_offset;
extern Timer g_shake_timer;
extern int g_isDebug;
//tilesheet

extern CP_Image g_tilemap_map;
extern CP_Image g_tilemap_player;
extern CP_Image g_bat;
extern CP_Image g_bat_charged;
extern CP_Image g_zombie;
extern CP_Image g_zombie_hair;
extern CP_Image g_zombie_runner;
extern CP_Image g_fx_circle;
extern CP_Image g_tilemap_cursor;
extern CP_Image g_tilemap_player_hit;
extern CP_Image g_tilemap_keyboard;
extern CP_Image g_os;
extern CP_Image g_inv;
extern CP_Image g_fk;
extern CP_Image g_arm;
extern CP_Image g_med;
extern CP_Image g_pills;
extern CP_Image g_logo;
extern CP_Image g_bottle;

extern int g_ai_status;
extern int g_Level;

extern int g_leaderboard_total_count;
extern int g_start;
extern int g_JP_combo;

#endif // !GLOBAL_HEADER
