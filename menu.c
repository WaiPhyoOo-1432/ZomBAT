#include "cprocessing.h"
#include "util.h"
#include "world.h"
#include <math.h>
#include "menu.h"
#include "audio.h"
#include "options.h"
#include "tilemap.h"
#include "particle.h"
#include "camera.h"
#include "level_editor.h"
#include "Global.h"

CP_Vector menu_background[64][64];
ParticleSystem particles;
ParticleSystem particles2;

//declare 2 rectangle with the type Rectange
Button start_button = { 0 };
Button option_button = { 0 };
Button exit_button = { 0 };
Button editor_button = { 0 };


//declare window size
CP_Vector window_size;

CP_Vector menu_offset;

Timer lightning_timer;
Timer lightning_duration_timer;
Timer lightning_timer2;

void alpha_update(int* alpha, CP_BOOL alpha_up) {
	if (alpha_up == TRUE) {
		*alpha = CP_Math_ClampFloat( *alpha + (255) * (1 - exp(-CP_System_GetDt() * 10)), 0, 255);
	}
	else {
		*alpha = CP_Math_ClampFloat(*alpha - (*alpha) * (1 - exp(-CP_System_GetDt() * 10)), 0, 255);

	}
}

void background_menu_init() {
	CP_Random_Seed(2);
	for (int i = 0; i < 64; i++) {
		for (int j = 0; j < 64; j++) {
			menu_background[i][j] = CP_Vector_Set(0, CP_Random_RangeInt(0, 4));
		}
	}
}

void menu_exit(void)
{
	g_alpha = 255;
	g_alpha_flag = FALSE;
}

void draw_text(float position_x, float position_y, float size, const char* text, float alpha) {
	CP_Font_Set(g_font);
	CP_Settings_TextSize(size);



	CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha));
	CP_Font_DrawText(text, position_x + 5, position_y + 5);

	CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
	CP_Font_DrawText(text, position_x, position_y);
}



void menu_quit(void) {
	audio_free();
	tile_free();
	CP_Font_Free(g_font);
	particleSystem_free(&particles);
	CP_Engine_Terminate();
}

void menu_state_world(void) {
	CP_Engine_SetNextGameState(world_init, world_update, world_exit);
}

void menu_state_option(void) {
	CP_Engine_SetNextGameState(options_init, options_update, options_exit);
}

void menu_state_editor(void) {
	CP_Engine_SetNextGameState(level_editor_init, level_editor_update, level_editor_exit);
}


//draw a rectangle and check if its being clicked
void rect_button_draw(struct Button* rect, CP_Vector mouse_position, void (*func)(void), const char* text, int alpha, CP_BOOL shadow) {
	if (rect->exit_activation == TRUE) {
		g_exit_timer += CP_System_GetDt();
		g_alpha_flag = FALSE;
		rect->position.y += CP_System_GetDt();
		if (g_exit_timer >= 0.3) {
			rect->exit_activation = FALSE;
			func();
		}
	}

	if (is_area_hovered(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, mouse_position.x, mouse_position.y)) {
		rect->lerp += (1 - rect->lerp) * (1 - exp(-CP_System_GetDt() * 10));
		if (rect->lerp >= 1) {
			rect->lerp = 1;
		}
	}
	else {
		rect->lerp -= (1 - rect->lerp) * (1 - exp(-CP_System_GetDt() * 7));
		if (rect->lerp < 0) {
			rect->lerp = 0;
		}
	}

	CP_Vector draw_scale = CP_Vector_Set((CP_Math_LerpFloat(rect->scale.x, rect->scale.x * 1.05, rect->lerp)),
		(CP_Math_LerpFloat(rect->scale.y, rect->scale.y * 1.05, rect->lerp)));

	CP_Settings_RectMode(CP_POSITION_CENTER);


	rect->color = CP_Color_Create(10, 50, 100, alpha);
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 0));
	CP_Settings_NoStroke();


	CP_Font_Set(g_font);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(CP_Math_LerpInt(50, 60, rect->lerp));

	if (rect->exit_activation == TRUE) {
		if (shadow == TRUE) {
			CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha - 50));
			CP_Graphics_DrawRectAdvanced(rect->position.x, rect->position.y, draw_scale.x, draw_scale.y, 0, 15);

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
		}
	}


}


void button_init(Button *button,CP_Vector position, CP_Vector scale) {
	button->position = position;
	button->scale = scale;
	button->lerp = 0;
	button->exit_activation = FALSE;
}

void menu_init(void)
{

	lightning_timer = timer_init(0,2);
	lightning_timer2 = timer_init(0,2.2);
	lightning_duration_timer = timer_init(0.1,0.1);
	//get window size
	menu_offset.x = 0;
	menu_offset.y = 0;
	window_size = CP_Vector_Set(CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	g_exit_timer = 0;

	g_alpha = 0;
	g_alpha_flag = TRUE;

	background_menu_init();


	button_init(&start_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 - 20), CP_Vector_Set(window_size.x / 5, window_size.y / 7));

	button_init(&editor_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 130 - 20), CP_Vector_Set(window_size.x / 5, window_size.y / 10));

	button_init(&option_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 250 - 20), CP_Vector_Set(window_size.x / 5, window_size.y / 10));

	button_init(&exit_button, CP_Vector_Set(window_size.x / 6, 5 * window_size.y / 10 + 370 - 20), CP_Vector_Set(window_size.x / 5, window_size.y / 10));

}


//to be used when game launch
void menu_start() {
	tilesheet_init();
	g_font = CP_Font_Load("Assets/PixelAE_Regular.ttf");
	particles = particleSystem_initialized(0, -200, CP_System_GetWindowWidth(), CP_System_GetWindowHeight(), PARTICLE_FALLING, 200, 2, 10, 3, 2, 0.5);
	particles2 = particleSystem_initialized(0, 0, CP_System_GetWindowWidth(), CP_System_GetWindowHeight(), PARTICLE_IDLE, 200, 10, 10, 2, 1, 0.5);
	menu_init();
	audio_init();
	music_play();
}

void menu_update(void)

{


	if (!timer_update(&lightning_timer) || !timer_update(&lightning_timer2)) {
		timer_reset(&lightning_duration_timer);
	}
	if (timer_update(&lightning_timer) && timer_update(&lightning_timer2)) {
		timer_reset(&lightning_timer);
		timer_reset(&lightning_timer2);
	}


	if (timer_update(&lightning_duration_timer)) {
		CP_Settings_Tint(CP_Color_Create(255, 255, 255, 0));
		
	}
	else {

		CP_Settings_Tint(CP_Color_Create(0, 0, 100, 75));
	}
	CP_Settings_ResetMatrix();
	g_mouse_position = CP_Vector_Set(CP_Input_GetMouseWorldX(), CP_Input_GetMouseWorldY());
	
	alpha_update(&g_alpha, g_alpha_flag);

	//level editor
	
	//specify how many particles to spawn
	particleSystem_spawn(&particles, 400);
	particleSystem_spawn(&particles2, 400);

	//moving menu background
	menu_offset.x -= CP_System_GetDt() * 20;
	menu_offset.y -= CP_System_GetDt() * 20;

	//particle physics
	particleSystem_update(&particles);
	particleSystem_update(&particles2);

	//background colorr
	CP_Graphics_ClearBackground(CP_Color_CreateHex(0x91ffff));

	//render on screen
	CP_Settings_RectMode(CP_POSITION_CORNER);
	tile_grid_render(&menu_background, g_tilemap_map,0 ,0, 128, 128, 64, 64, 64, &menu_offset, TRUE);


	particleSystem_render(&particles, 0, 0);
	particleSystem_render(&particles2, menu_offset.x, menu_offset.y);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	draw_text(window_size.x / 4 - 20, window_size.y / 4, 200, "ZomBAT", g_alpha);

	rect_button_draw(&start_button, g_mouse_position, menu_state_world, "START", g_alpha, TRUE);
	rect_button_draw(&option_button, g_mouse_position, menu_state_option, "OPTION", g_alpha, TRUE);
	rect_button_draw(&exit_button, g_mouse_position, menu_quit, "EXIT", g_alpha, TRUE);

	rect_button_draw(&editor_button, g_mouse_position, menu_state_editor, "EDITOR", g_alpha, TRUE);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_MIDDLE);
	draw_text(15 * CP_System_GetWindowWidth()/16, CP_System_GetWindowHeight() - 120, 40, "Made by", g_alpha);
	draw_text(15 * CP_System_GetWindowWidth()/16, CP_System_GetWindowHeight() - 70, 50, "ILCHICKEN", g_alpha);

	audio_update();


}


