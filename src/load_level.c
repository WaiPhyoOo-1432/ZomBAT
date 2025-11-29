//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu

#include "cprocessing.h"
#include "Global.h"
#include "menu.h"

Button load_level_return_button;

void load_level_return() {
	g_exit_timer = 0;
	g_load_level_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;
}

void load_level_init() {
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	g_alpha_flag = TRUE;
	g_exit_timer = 0;
	button_init(&load_level_return_button, CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300), CP_Vector_Set(window_size.x / 6, window_size.y / 8));
}
void load_level_update() {
	timer_update(&load_level_return_button.timer);
	rect_button_draw(&load_level_return_button, g_mouse_position, load_level_return, "RETURN", g_alpha, TRUE);
}
