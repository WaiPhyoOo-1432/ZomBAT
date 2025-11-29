//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu


#include "cprocessing.h"
#include "Global.h"
#include "util.h"
#include "timer.h"
#include "menu.h"
#include "audio.h"
#include "tilemap.h"

CP_Image logo;
Timer logo_timer;
Timer leave_timer;


void logo_init() {
	CP_System_SetWindowSize(1600, 900);
	logo = CP_Image_Load("Assets/sprite/logo.png");
	logo_timer = timer_init(0.0f, 7.0f);
	leave_timer = timer_init(0.0f, 1.0f);
	g_alpha_flag = TRUE;
	g_alpha = 0;
	audio_init();
	tilesheet_init();
}
void logo_update() {
	if (!timer_update(&logo_timer)) {
		g_alpha_flag = FALSE;
		if (!timer_update(&leave_timer)) {
			CP_Engine_SetNextGameState((FunctionPtr)menu_start, (FunctionPtr)menu_update, (FunctionPtr)menu_exit);
		}
	}
	
	if (CP_Input_KeyDown(KEY_ESCAPE)) {
		CP_Engine_SetNextGameState((FunctionPtr)menu_start, (FunctionPtr)menu_update, (FunctionPtr)menu_exit);
	}
	
	CP_Graphics_ClearBackground(CP_Color_Create(0,0, 0, 255));
	CP_Image_Draw(logo, (float)CP_System_GetWindowWidth() * 0.5f, (float)CP_System_GetWindowHeight() * 0.5f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight(), g_alpha);
	alpha_update(&g_alpha, g_alpha_flag, 2,2);
}
void logo_exit() {
	CP_Image_Free(logo);
}



