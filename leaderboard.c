#include "cprocessing.h"
#include <stdio.h>
#include "Global.h"
#include "menu.h"
#include "util.h"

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
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight() + 200);

	float seg_width = window_size.x * 0.5f - 300.0f;
	float seg_height = window_size.y * 0.05f;	//window_size * 0.7 / 6

	float seg_y_start = window_size.y * 0.1f;
	float seg_word_y_start = window_size.y * 0.2f + seg_height;
	float padding_betwen = seg_height * 0.1f;
	//background rect
	CP_Settings_Fill(CP_Color_Create(0,0,0,g_alpha >= 150 ? 150 : g_alpha));
	CP_Graphics_DrawRectAdvanced(window_size.x * 0.5f, (window_size.y - 200.0f) * 0.5f, window_size.x * 0.8f, window_size.y * 2, 10, 5.0f);


	//draw 20 rects
	for (int l = 0; l < MAX_LEADERBOARD; ++l) {
		float step = (float)(l) * (seg_height + padding_betwen);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_MIDDLE);
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Settings_Fill(CP_Color_Create(255,255,255,g_alpha));
		CP_Font_DrawText(leaderboard.name[l], window_size.x * 0.22f, seg_word_y_start + step);

		char l_time[100] = { 0 };
		if(leaderboard.time[l]) { sprintf_s(l_time, sizeof(l_time), "%.2f", leaderboard.time[l]); } //if there is value print
		else { sprintf_s(l_time, sizeof(l_time), ""); }
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
		CP_Font_DrawText(l_time, window_size.x * 0.495f, seg_word_y_start + step);

		char l_score[100] = { 0 };
		if(leaderboard.points[l]) { sprintf_s(l_score, sizeof(l_score), "%d", leaderboard.points[l]); }	//if there is value print
		else { sprintf_s(l_score, sizeof(l_time), ""); }
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
		CP_Font_DrawText(l_score, window_size.x * 0.72f, seg_word_y_start + step);
	}

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(100);
	CP_Font_Set(g_font);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, g_alpha));
	CP_Font_DrawText("Leaderboard", window_size.x * 0.5f, window_size.y * 0.1f + 5);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
	CP_Font_DrawText("Leaderboard", window_size.x * 0.5f, window_size.y * 0.1f);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(50);
	CP_Font_Set(g_font);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, g_alpha));
	CP_Font_DrawText("NAME", window_size.x * 0.22f, window_size.y * 0.184f + 5);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
	CP_Font_DrawText("NAME", window_size.x * 0.22f, window_size.y * 0.184f);

	CP_Settings_TextSize(50);
	CP_Font_Set(g_font);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, g_alpha));
	CP_Font_DrawText("TIME", window_size.x * 0.495f, window_size.y * 0.184f + 5);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
	CP_Font_DrawText("TIME", window_size.x * 0.495f, window_size.y * 0.184f);

	CP_Settings_TextSize(50);
	CP_Font_Set(g_font);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, g_alpha));
	CP_Font_DrawText("POINTS", window_size.x * 0.72f, window_size.y * 0.184f + 5);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, g_alpha));
	CP_Font_DrawText("POINTS", window_size.x * 0.72f, window_size.y * 0.184f);

	//debug
	char mousepos[50] = { 0 };
	sprintf_s(mousepos, sizeof(mousepos),
		"Mouse: %d,%d",
		(int)CP_Input_GetMouseX(),(int)CP_Input_GetMouseY());
	CP_Font_Set(g_font);
	CP_Settings_TextSize(20);
	CP_Settings_Fill(CP_Color_CreateHex(black));
	CP_Font_DrawText(mousepos,100.0f,100.0f);

	timer_update(&leaderboard_return_button.timer);
	rect_button_draw(&leaderboard_return_button, g_mouse_position, leaderboard_return, "RETURN", g_alpha, TRUE);
}