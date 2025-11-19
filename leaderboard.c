#include "cprocessing.h"
#include "Global.h"
#include "menu.h"

Button leaderboard_return_button;

void leaderboard_return() {
	g_exit_timer = 0;
	g_leaderboard_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;
}
void leaderboard_init() {
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	g_alpha_flag = TRUE;
	g_exit_timer = 0;
	button_init(&leaderboard_return_button, CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300), CP_Vector_Set(window_size.x / 6, window_size.y / 8));
}
void leaderboard_update() {

	//draw 20 rects
	

	timer_update(&leaderboard_return_button.timer);
	rect_button_draw(&leaderboard_return_button, g_mouse_position, leaderboard_return, "RETURN", g_alpha, TRUE);
}