//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu


#ifndef MENU_HEADER
#define MENU_HEADER

#include "cprocessing.h"
#include "score.h"
#include "timer.h"


//define a button object that can be clicked to actitvate
typedef struct Button {
	CP_Vector position;
	CP_Vector scale;
	CP_Color color;
	float lerp;
	CP_BOOL exit_activation;
	Timer timer;
}Button;

extern CP_BOOL g_option_menu;
extern CP_BOOL g_load_level_menu;
extern CP_BOOL g_leaderboard_menu;
extern CP_BOOL g_play_menu;
extern CP_BOOL g_credits_menu;

Leaderboard leaderboard;	// cannot make it global as max leaderboard is defined in global

void rect_button_draw(struct Button* rect, CP_Vector mouse_position, void (*func)(), const char* text, int alpha, CP_BOOL shadow);
void menu_init(void);
void button_init(Button* button, CP_Vector position, CP_Vector scale);
void menu_update(void);
void menu_start();
void menu_exit(void);
void menu_quit(void);
void menu_state_world(void);
void effects_thunder(void);

#endif // MENU
