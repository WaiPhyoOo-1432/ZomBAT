#include "cprocessing.h"
#include "world.h"
#include <math.h>
#include "menu.h"
#include "ui.h"
#include "audio.h"
#include "options.h"
#include "load_level.h"
#include "leaderboard.h"
#include "tilemap.h"
#include "particle.h"
#include "level_editor.h"
#include "Global.h"
#include "ui.h"
#include "util.h"
#include "tutorial.h"
#include "play.h"
#include "credit.h"

Inputbox inputbox[10];


CP_Vector menu_background[64][64];
CP_Vector menu_foreground[64][64];
ParticleSystem particles;
ParticleSystem particles2;

//declare 2 rectangle with the type Rectange
Button start_button = { 0 };
Button option_button = { 0 };
Button exit_button = { 0 };
Button leaderboard_button = { 0 };
Button credit_button = { 0 };

//declare window size
CP_Vector window_size;

CP_Vector menu_offset;

Timer lightning_timer;
Timer lightning_duration_timer;
Timer lightning_timer2;

CP_BOOL g_option_menu;
CP_BOOL g_play_menu;
CP_BOOL g_load_level_menu;
CP_BOOL g_leaderboard_menu;
CP_BOOL g_credits_menu;

void initialize_inputboxes(Inputbox* _inputbox, int count) {
	for (int i = 0; i < count; ++i) {
		if (!_inputbox[i].is_active) {
			inputbox_rect_init(&_inputbox[i],g_font,(float)CP_Input_GetMouseX(),(float)CP_Input_GetMouseY(),100.0f,100.0f,10,256,1,blue);
			break;
		}
	}
}


void menu_state_leaderboard(void) {
	leaderboard_init();
	g_leaderboard_menu = TRUE;
}

void background_menu_init() {
	for (int i = 0; i < 64; i++) {
		for (int j = 0; j < 64; j++) {
			CP_Vector c = CP_Vector_Set(8.0f, 27.0f);
			CP_Vector a = CP_Vector_Set(7.0f, 23.0f);
			menu_background[i][j] = CP_Vector_Set(0.0f, (float)CP_Random_RangeInt(0, 4));
			menu_foreground[i][j] = (CP_Random_RangeInt(0, 50) == 50) ? a : c ;
		}
	}
}

void menu_exit(void)
{
	g_alpha = 255;
	g_alpha_flag = FALSE;
}



void menu_quit(void) {
	tile_free();
	CP_Font_Free(g_font);
	CP_Font_Free(g_font_bold);
	CP_Font_Free(g_font_ross);
	particleSystem_free(&particles);
	CP_Engine_Terminate();
}


void menu_state_play(void) {
	play_init();
	g_play_menu = TRUE;
}

void menu_state_option(void) {
	options_init();
	g_option_menu = TRUE;

}

void menu_state_credit(void) {
	credit_init();
	g_credits_menu = TRUE;
}


//draw a rectangle and check if its being clicked
void rect_button_draw(struct Button* rect, CP_Vector mouse_position, void (*func)(), const char* text, int alpha, CP_BOOL shadow) {
	if (rect->exit_activation == TRUE) {
		g_exit_timer += CP_System_GetDt();
		g_alpha_flag = FALSE;
		rect->position.y += CP_System_GetDt();
		//CP_Settings_Tint(CP_Color_Create(0, 0, 50, 255 - g_alpha));
		if (g_exit_timer >= 0.3) {
			rect->exit_activation = FALSE;
			func();
		}
	}

	if (is_area_hovered(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, mouse_position.x, mouse_position.y)) {
		rect->lerp = rect->lerp + CP_System_GetDt() * 10 >= (rect->timer.current_time / rect->timer.max_time) ? (rect->timer.current_time / rect->timer.max_time) : rect->lerp + CP_System_GetDt() * 10;
		
		if (!is_area_hovered(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, CP_Input_GetMousePreviousX(), CP_Input_GetMousePreviousY())) {
			sound_play_spam(3);
			timer_reset(&rect->timer);
		}
	}
	else {
		rect->lerp = (rect->lerp - CP_System_GetDt() * 10) <= ((rect->timer.max_time - rect->timer.current_time) / rect->timer.max_time) ? ((rect->timer.max_time - rect->timer.current_time) / rect->timer.max_time) : rect->lerp - CP_System_GetDt() * 10;
		if (is_area_hovered(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, CP_Input_GetMousePreviousX(), CP_Input_GetMousePreviousY())) {
			timer_reset(&rect->timer);
			}
	}

	CP_Vector draw_scale = CP_Vector_Set((CP_Math_LerpFloat(rect->scale.x, rect->scale.x * 1.05f, math_ease_out_elastic(rect->lerp))),
		(CP_Math_LerpFloat(rect->scale.y, rect->scale.y * 1.05f, math_ease_out_elastic(rect->lerp))));

	CP_Settings_RectMode(CP_POSITION_CENTER);


	float a = CP_Math_LerpFloat(50, 100, rect->lerp);
	float b = CP_Math_LerpFloat(10, 50, rect->lerp);

	rect->color = CP_Color_Create((int)b, (int)a, 100, alpha);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 0));
	CP_Settings_NoStroke();


	CP_Font_Set(g_font);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize((float)CP_Math_LerpInt(50, 60, rect->lerp));

	if (rect->exit_activation == TRUE) {
		if (shadow == TRUE) {
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha - 50));
			CP_Graphics_DrawRectAdvanced(rect->position.x, rect->position.y + 10, draw_scale.x, draw_scale.y, 0, 15);

		}
		CP_Settings_Fill(rect->color);
		CP_Graphics_DrawRectAdvanced(rect->position.x, rect->position.y + 10, draw_scale.x, draw_scale.y + 10, 0, 15);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
		CP_Font_DrawText(text, rect->position.x, rect->position.y + 15);
	}
	else {

		if (shadow == TRUE) {
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha - 50));
			CP_Graphics_DrawRectAdvanced(rect->position.x, rect->position.y + 10, draw_scale.x, draw_scale.y, 0, 15);

		}
		CP_Settings_Fill(rect->color);
		CP_Graphics_DrawRectAdvanced(rect->position.x, rect->position.y, draw_scale.x, draw_scale.y, 0, 15);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
		CP_Font_DrawText(text, rect->position.x, rect->position.y + 5);
	}



	if (CP_Input_MouseClicked()) {
		if (is_area_hovered(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, mouse_position.x, mouse_position.y)) {
			rect->exit_activation = TRUE;
			sound_play_spam(4);
		}
	}


}


void button_init(Button *button,CP_Vector position, CP_Vector scale) {
	button->position = position;
	button->scale = scale;
	button->lerp = 0;
	button->exit_activation = FALSE;
	button->timer = timer_init(0.2f,0.2f);
}

void menu_init(void)
{
	g_leaderboard_total_count = load_scoreboard(&leaderboard);

	lightning_timer = timer_init(0.0f, 2.0f);
	lightning_timer2 = timer_init(0.0f, 2.2f);
	lightning_duration_timer = timer_init(1.0f, 1.0f);
	//get window size
	menu_offset.x = 0;
	menu_offset.y = 0;
	window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());

	g_exit_timer = 0;
	g_option_menu = FALSE;
	g_play_menu = FALSE;
	g_credits_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;


	CP_Sound_StopGroup(CP_SOUND_GROUP_1);
	CP_Sound_StopGroup(CP_SOUND_GROUP_4);
	CP_Sound_StopGroup(CP_SOUND_GROUP_3);
	ambience_reset(0);
	ambience_play(0, TRUE);
	background_menu_init();

	button_init(&start_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 - 40), CP_Vector_Set(window_size.x / 5, window_size.y / 9));
	button_init(&leaderboard_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 80), CP_Vector_Set(window_size.x / 5, window_size.y / 9));

	button_init(&option_button, CP_Vector_Set(window_size.x / 10 + 25.0f, 5 * window_size.y / 10 + 200), CP_Vector_Set(window_size.x /11 + 5.0f, window_size.y / 9));
	button_init(&credit_button, CP_Vector_Set(window_size.x/ 10 + 190.0f, 5 * window_size.y / 10 + 200), CP_Vector_Set(window_size.x / 11 + 5.0f, window_size.y / 9));

	button_init(&exit_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 320), CP_Vector_Set(window_size.x / 5, window_size.y / 9));

}

void effects_thunder(void) {
	if (CP_Random_RangeInt(0, 250) == 100) {
		timer_reset(&lightning_duration_timer);
	}

	float a = CP_Math_LerpFloat(150, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);
	float b = CP_Math_LerpFloat(0, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);
	float c = CP_Math_LerpFloat(100, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);

	if (timer_update(&lightning_duration_timer)) {
		CP_Settings_Tint(CP_Color_Create((int)b, (int)b, (int)c, (int)a));
		timer_reset(&lightning_timer);
		ambience_play(2, FALSE);

	}
	else {
		ambience_reset(2);
		CP_Settings_Tint(CP_Color_Create(0, 0, 100, 150));
	}
}

//to be used when game launch
void menu_start() {
	g_font = CP_Font_Load("Assets/PixelAE_Regular.ttf");
	g_font_bold = CP_Font_Load("Assets/BoldPixels.ttf");
	g_font_ross = CP_Font_Load("Assets/ROSSTEN.ttf");
	particles = particleSystem_initialized(-200.0f, -400.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight(), PARTICLE_FALLING, 400, 1.0f, 20.0f, 3.0f, 4.0f, 0.5f);
	particles2 = particleSystem_initialized(0.0f, 0.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight(), PARTICLE_IDLE, 400, 10.0f, 10.0f, 2.0f, 0.5f, 0.5f);
	menu_init();
	CP_Random_Seed(1);
}

void menu_update(void)

{

	if (CP_Input_KeyTriggered(KEY_ENTER)) {
		initialize_inputboxes(inputbox,10);
	}

	effects_thunder();
	CP_Settings_ResetMatrix();
	g_mouse_position = CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY());
	
	alpha_update(&g_alpha, g_alpha_flag, 10, 5);

	//level editor
	
	//specify how many particles to spawn
	particleSystem_spawn(&particles, 400, 0, 0);
	particleSystem_spawn(&particles2,400, menu_offset.x, menu_offset.y);

	//moving menu background
	menu_offset.x -= CP_System_GetDt() * 20;
	menu_offset.y -= CP_System_GetDt() * 20;

	//particle physics
	particleSystem_update(&particles);
	particleSystem_update(&particles2);

	//render on screen
	CP_Settings_RectMode(CP_POSITION_CORNER);
	tile_grid_render(menu_background, g_tilemap_map,0.0f ,0.0f, 128.0f, 128.0f, 64, 64, 64, &menu_offset, TRUE);
	tile_grid_render(menu_foreground, g_tilemap_map,0.0f ,0.0f, 128.0f, 128.0f, 64, 64, 64, &menu_offset, TRUE);

	timer_update(&start_button.timer);
	timer_update(&option_button.timer);
	timer_update(&exit_button.timer);
	timer_update(&leaderboard_button.timer);
	timer_update(&credit_button.timer);

	float a = CP_Math_LerpFloat(150, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);
	float b = CP_Math_LerpFloat(0, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);
	float c = CP_Math_LerpFloat(100, 255, (lightning_duration_timer.max_time - lightning_duration_timer.current_time) / lightning_duration_timer.max_time);

	CP_Settings_Tint(CP_Color_Create((int)b, (int)b, (int)c, (int)a));
	particleSystem_render(&particles, 0, 0);
	particleSystem_render(&particles2, menu_offset.x, menu_offset.y);

	CP_Settings_Tint(CP_Color_Create(0, 0, 0, 50));
	if (g_play_menu) {
		play_update();
	}
	else if (g_option_menu) {
		options_update();
	}
	else if (g_load_level_menu) {
		load_level_update();
	}
	else if (g_leaderboard_menu) {
		leaderboard_update();
	}
	else if (g_credits_menu) {
		credit_update();
	}
	else {
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
		ui_draw_text(window_size.x / 4 - 20, window_size.y / 4, 200, "ZomBAT", g_alpha, TRUE );

		rect_button_draw(&start_button, g_mouse_position, menu_state_play, "START", g_alpha, TRUE);
		rect_button_draw(&leaderboard_button, g_mouse_position, menu_state_leaderboard, "LEADERBOARD", g_alpha, TRUE);
		rect_button_draw(&option_button, g_mouse_position, menu_state_option, "OPTION", g_alpha, TRUE);
		rect_button_draw(&credit_button, g_mouse_position, menu_state_credit, "CREDIT", g_alpha, TRUE);
		rect_button_draw(&exit_button, g_mouse_position, menu_quit, "EXIT", g_alpha, TRUE);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_MIDDLE);
		ui_draw_text(15.0f * (float)CP_System_GetWindowWidth()/16.0f, (float)CP_System_GetWindowHeight() - 120.0f, 40.0f, "Made by", g_alpha, TRUE);
		ui_draw_text(15.0f * (float)CP_System_GetWindowWidth()/16.0f, (float)CP_System_GetWindowHeight() - 70.0f, 50.0f, "ILCHICKEN", g_alpha, TRUE);
	}


	//render inputboxes
	for (int i = 0; i < 10; ++i) {
		if (inputbox[i].is_active) {
			inputbox_update(&inputbox[i]);
			inputbox_render(&inputbox[i]);
		}
	}

	//CP_Settings_RectMode(CP_POSITION_CENTER);
	//CP_Settings_NoStroke();
	//CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255 - (g_alpha * 0.75f)));
	//CP_Graphics_DrawRect((float)CP_System_GetWindowWidth() * 0.5f, (float)CP_System_GetWindowHeight() * 0.5f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());

	audio_update();


}


