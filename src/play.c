//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu
//			 chen.z@digipen.edu


#include "cprocessing.h"
#include "Global.h"
#include "util.h"
#include "menu.h"
#include "World.h"
#include "level_editor.h"
#include "load_level.h"
#include "ui.h"
#include "tutorial.h"
#include <stdio.h>

Button returning_menu_button = { 0 };
Button editor_button = { 0 };
Button loadlevel_button = { 0 };
Button tutorial_button = { 0 };
Button world_button = { 0 };

static char tips[19][512] = { 0 };
int current_tip, rnd_font;


void tips_init(char _tips[][512]) {
	sprintf_s(_tips[0], 512, "Use Charged, Heavy, or Knockback attacks to send zombies flying!");
	sprintf_s(_tips[1], 512, "Need breathing room ? Smash zombies into each other to create space.");
	sprintf_s(_tips[2], 512, "Careful! When in Frenzy Mode, all current power-ups are paused.");
	sprintf_s(_tips[3], 512, "Zombies get stronger each wave - consider taking some pills...");
	sprintf_s(_tips[4], 512, "Stay hydrated! H2O improves your stamina.");
	sprintf_s(_tips[5], 512, "FRENZY MODO SAIKYO!!!\nWhen your combo hits 6x or higher, press 'Q' to activate.");
	sprintf_s(_tips[6], 512, "Power - ups can stack.\nPress 'E' to activate all your slots."); 
	sprintf_s(_tips[7], 512, "Some power - ups work better on their own.\nChoose your activations wisely!");
	sprintf_s(_tips[8], 512, "Be careful! Some zombies are faster than they look.");
	sprintf_s(_tips[9], 512, "Zombies are decayed organisms - they aren't smart.\nTake advantage of indoor spaces.");
	sprintf_s(_tips[10], 512, "Planning to hide in a shelter all game ? \n Really ? ");
	sprintf_s(_tips[11], 512, "The Narrator is overworked. Please annoy him further. (He hates his job.)");
	sprintf_s(_tips[12], 512, "Chests have a higher chance of dropping better items. Open them when you can!");
	sprintf_s(_tips[13], 512, "Your trusty bat is your best friend.");
	sprintf_s(_tips[14], 512, "DASH to evade enemies.Don't forget to conserve your stamina!");
	sprintf_s(_tips[15], 512, "\"WHO THE HELL KEEP CHANGING MY FONT\" - God WITH CAPITAL G");
	sprintf_s(_tips[16], 512, "Note yourself! Reload is always faster than secondary... wait wrong line... wait wrong game");
	sprintf_s(_tips[17], 512, "Did you know? There is a fast zombie that can easily be wooped by doing yadiyada too long i do not want to read this");
	sprintf_s(_tips[18], 512, "Tip! Ignore the previous tips");

}

void draw_tips(int index, int font, int alpha) {
	float x = (float)CP_System_GetWindowWidth() /2.0f;
	float y = (float)CP_System_GetWindowHeight() / 3.0f;
	float size = (float)CP_System_GetWindowWidth() / 4.0f;


	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Font_Set((font) ? g_font : g_font_bold);
	CP_Settings_TextSize(40);

	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, ((alpha >= 100) ? 100 : alpha)));
	CP_Graphics_DrawRectAdvanced(CP_System_GetWindowWidth()* 0.75f, -300, x * 4, CP_System_GetWindowHeight() * 2.0f, 30.0f, 45.0f);

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha - 100));
	CP_Font_DrawTextBox(tips[index], x + 200.0f, y + 5.0f, size);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
	CP_Font_DrawTextBox(tips[index], x + 200.0f, y, size);
}

void menu_state_world(void) {
	CP_Engine_SetNextGameState((FunctionPtr)world_init, (FunctionPtr)world_update, (FunctionPtr)world_exit);
	// when player clicks "Tutorial"
	//CP_Engine_SetNextGameState(tutorial_init, tutorial_update, tutorial_exit);

}

void menu_state_editor(void) {
	CP_Engine_SetNextGameState((FunctionPtr)level_editor_init, (FunctionPtr)level_editor_update, (FunctionPtr)level_editor_exit);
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

	current_tip = CP_Random_RangeInt(0, 18);
	rnd_font = CP_Random_GetBool();
	tips_init(tips);


	button_init(&world_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 -40), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&loadlevel_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 80), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&editor_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 200), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&returning_menu_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 320), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
}

void play_update(void) {

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	ui_draw_text((float)CP_System_GetWindowWidth() / 4.0f + 40.0f, (float)CP_System_GetWindowHeight() / 4.0f, 200.0f, "PLAY AREA", g_alpha, TRUE);

	timer_update(&returning_menu_button.timer);
	timer_update(&editor_button.timer);
	timer_update(&loadlevel_button.timer);
	timer_update(&world_button.timer);

	rect_button_draw(&world_button, g_mouse_position, menu_state_world, "ENDLESS", g_alpha, TRUE);
	rect_button_draw(&editor_button, g_mouse_position, menu_state_editor, "EDITOR", g_alpha, TRUE);
	rect_button_draw(&loadlevel_button, g_mouse_position, menu_state_loadlevel, "TUTORIAL", g_alpha, TRUE);
	rect_button_draw(&returning_menu_button, g_mouse_position, play_return, "RETURN", g_alpha, TRUE);

	draw_tips(current_tip, rnd_font, g_alpha);

}