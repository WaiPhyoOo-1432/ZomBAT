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
	button_init(&leaderboard_return_button, CP_Vector_Set(window_size.x / 6.0f, window_size.y * 0.9f), CP_Vector_Set(window_size.x / 6.0f, window_size.y / 8.0f));
}
void leaderboard_update() {
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	//draw 20 rects
	CP_Settings_Fill(CP_Color_CreateHex(white));
	CP_Graphics_DrawRectAdvanced(window_size.x * 0.5f, window_size.y * 0.5f,window_size.x * 0.7f, window_size.y * 0.7f,0,5.0f);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
	CP_Settings_TextSize(80);
	CP_Font_Set(g_font_ross);
	CP_Settings_Fill(CP_Color_CreateHex(white));
	CP_Font_DrawText("Leaderboard", (float)CP_System_GetWindowWidth() * 0.5f,
		(float)CP_System_GetWindowHeight() * 0.05f);

	timer_update(&leaderboard_return_button.timer);
	rect_button_draw(&leaderboard_return_button, g_mouse_position, leaderboard_return, "RETURN", g_alpha, TRUE);
}