#include "cprocessing.h"
#include "Global.h"
#include "util.h"
#include "menu.h"
#include "World.h"
#include "level_editor.h"
#include "load_level.h"
#include "ui.h"
#include "tutorial.h"

Button returning_menu_button = { 0 };
Button editor_button = { 0 };
Button loadlevel_button = { 0 };
Button tutorial_button = { 0 };
Button world_button = { 0 };

void menu_state_world(void) {
	CP_Engine_SetNextGameState(world_init, world_update, world_exit);
	// when player clicks "Tutorial"
	//CP_Engine_SetNextGameState(tutorial_init, tutorial_update, tutorial_exit);

}

void menu_state_editor(void) {
	CP_Engine_SetNextGameState(level_editor_init, level_editor_update, level_editor_exit);
}

//loadlevel option here
void menu_state_loadlevel(void) {
	CP_Engine_SetNextGameState(tutorial_init, tutorial_update, tutorial_exit);
	//g_load_level_menu = TRUE;
}


void play_return(void) {
	g_exit_timer = 0;
	g_play_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;
}

void play_init(void) {
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	g_alpha_flag = TRUE;
	g_exit_timer = 0;



	button_init(&world_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 -40), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&loadlevel_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 80), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&editor_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 200), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&returning_menu_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 320), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
}

void play_update(void) {

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	ui_draw_text(CP_System_GetWindowWidth() / 4 + 40, CP_System_GetWindowHeight() / 4, 200, "PLAY AREA", g_alpha, TRUE);

	timer_update(&returning_menu_button.timer);
	timer_update(&editor_button.timer);
	timer_update(&loadlevel_button.timer);
	timer_update(&world_button.timer);

	rect_button_draw(&world_button, g_mouse_position, menu_state_world, "ENDLESS", g_alpha, TRUE);
	rect_button_draw(&editor_button, g_mouse_position, menu_state_editor, "EDITOR", g_alpha, TRUE);
	rect_button_draw(&loadlevel_button, g_mouse_position, menu_state_loadlevel, "TUTORIAL", g_alpha, TRUE);
	rect_button_draw(&returning_menu_button, g_mouse_position, play_return, "RETURN", g_alpha, TRUE);


}