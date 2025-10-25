#include "cprocessing.h"
#include "util.h"
#include "World.h"
#include <math.h>
#include "menu.h"
//#include "audio.h"
#include "options.h"



//declare 2 rectangle with the type Rectange
struct Button start_button = {0};
struct Button option_button = {0};
struct Button exit_button = {0};

//declare window size
CP_Vector window_size;
CP_Font font_menu;

CP_Vector mouse_position;


int alpha;

float exit_timer;


void Main_Menu_Exit(void)
{

}

void draw_text(float position_x, float position_y, float size, const char* text, float* alpha) {
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, *alpha));
	CP_Font_Set(font_menu);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(size);
	CP_Font_DrawText(text, position_x, position_y);
}



void exit_menu(void) {
	//CP_Font_Free(font);
	//free_audio();
	CP_Font_Free(font_menu);
	CP_Engine_Terminate();
}

void nextState(void) {
	CP_Engine_SetNextGameState(world_init, world_update, world_exit);
}

void options_menu(void) {
	CP_Engine_SetNextGameState(options_init, options_update, options_exit);
}

//draw a rectangle and check if its being clicked
void rect_button(struct Button* rect, CP_Vector mouse_position, void (*func)(void), const char* text, float* alpha) {
	if (rect->exit_activation == TRUE) {
		exit_timer += CP_System_GetDt();
		*alpha -= (*alpha) * (1 - exp(-CP_System_GetDt() * 5));
		if (exit_timer >= 0.5) {
			func();
		}
	}

	if (IsAreaClicked(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, mouse_position.x, mouse_position.y)) {
		rect->lerp += (1 - rect->lerp) * (1 - exp(-CP_System_GetDt() * 5));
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

	rect->color = CP_Color_Create(10, 10, 100, *alpha);
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, *alpha));
	CP_Settings_Fill(rect->color);
	CP_Graphics_DrawRect(rect->position.x, rect->position.y, draw_scale.x, draw_scale.y);


	CP_Settings_Fill(CP_Color_Create(255, 255, 255, *alpha));
	CP_Font_Set(font_menu);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(CP_Math_LerpInt(50, 60, rect->lerp));
	CP_Font_DrawText(text, rect->position.x, rect->position.y);


	if (CP_Input_MouseClicked()) {
		if (IsAreaClicked(rect->position.x, rect->position.y, rect->scale.x, rect->scale.y, mouse_position.x, mouse_position.y)) {
			rect->exit_activation = TRUE;
		}
	}

}


void Main_Menu_Init(void)
{
	//get window size
	window_size = CP_Vector_Set(CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	exit_timer = 0;

	alpha = 255;

	//set position, width and height for start button
	start_button.position = CP_Vector_Set(window_size.x / 6, window_size.y / 2);
	start_button.scale = CP_Vector_Set(window_size.x / 6, window_size.y / 8);
	start_button.lerp = 0;
	start_button.exit_activation = FALSE;

	//set position, width and height for option button
	option_button.position = CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 150);
	option_button.scale = CP_Vector_Set(window_size.x / 6, window_size.y / 8);
	option_button.lerp = 0;
	option_button.exit_activation = FALSE;

	//set position, width and height for exit button
	exit_button.position = CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300);
	exit_button.scale = CP_Vector_Set(window_size.x / 6, window_size.y / 8);
	exit_button.lerp = 0;
	exit_button.exit_activation = FALSE;
	font_menu = CP_Font_Load("Assets/PixelAE_Regular.ttf");

	//init_audio();
	//play_music();
}

void Main_Menu_Update(void)
{
	mouse_position = CP_Vector_Set(CP_Input_GetMouseWorldX(), CP_Input_GetMouseWorldY());

	CP_Graphics_ClearBackground(CP_Color_CreateHex(0x91ffff));
	CP_Settings_RectMode(CP_POSITION_CENTER);

	draw_text(window_size.x / 4, window_size.y / 4, 200, "ZomBAT", &alpha);

	rect_button(&start_button, mouse_position, nextState, "START", &alpha);
	rect_button(&option_button, mouse_position, options_menu, "OPTION", &alpha);
	rect_button(&exit_button, mouse_position, exit_menu, "EXIT", &alpha);

}

