#pragma once
#ifndef MENU_HEADER
#define MENU_HEADER

#include "cprocessing.h"


//define a button object that can be clicked to actitvate
typedef struct Button {
	CP_Vector position;
	CP_Vector scale;
	CP_Color color;
	float lerp;
	CP_BOOL exit_activation;
}Button;

extern CP_Vector g_mouse_position;
extern float g_alpha;
extern float g_exit_timer;
extern CP_Font g_font;

void alpha_update(int* alpha, CP_BOOL alpha_up);
void rect_button_draw(struct Button* rect, CP_Vector mouse_position, void (*func)(void), const char* text, int alpha, CP_BOOL shadow);
void menu_init(void);
void menu_update(void);
void menu_start();
void menu_exit(void);
void menu_quit(void);
void menu_state_world(void);

#endif // MENU
