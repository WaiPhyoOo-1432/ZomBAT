#include "cprocessing.h"
#include "menu.h"
#include "World.h"

struct Button returning;

void options_return(void) {
	CP_Engine_SetNextGameState(Main_Menu_Init, Main_Menu_Update, Main_Menu_Exit);
}

void options_init(void) {
	CP_Vector window_size = CP_Vector_Set(CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	//set position, width and height for exit button
	returning.position = CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300);
	returning.scale = CP_Vector_Set(window_size.x / 6, window_size.y / 8);
	returning.lerp = 0;
	returning.exit_activation = FALSE;
	alpha = 255;
	exit_timer = 0;

}

void options_update(void) {
	CP_Graphics_ClearBackground(CP_Color_CreateHex(0x91ffff));
	mouse_position = CP_Vector_Set(CP_Input_GetMouseWorldX(), CP_Input_GetMouseWorldY());
	rect_button(&returning, mouse_position, options_return, "RETURN", &alpha);
}

void options_exit(void) {
}