#include "cprocessing.h"
#include "ui.h"
#include "Global.h"


void init_HP_BAR(HP_BAR* hp_bar,float x, float y, float w, float h) {
	hp_bar->x = x;
	hp_bar->y = y;
	hp_bar->width = w;
	hp_bar->height = h;
}

void update_HP_BAR(HP_BAR* hp_bar, float new_pos_x, float new_pos_y) {
	hp_bar->x = new_pos_x;
	hp_bar->y = new_pos_y;
}

void render_HP_BAR(HP_BAR* hp_bar,float curHP,float maxHP) {
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(CP_Color_CreateHex(0x8B0000FF));
	CP_Graphics_DrawRect(hp_bar->x + g_offset.x, hp_bar->y + g_offset.y, hp_bar->width, hp_bar->height);

	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(CP_Color_CreateHex(0xFF0000FF));
	CP_Graphics_DrawRect(hp_bar->x + g_offset.x, hp_bar->y+ g_offset.y, hp_bar->width * (curHP / maxHP), hp_bar->height);
}

void destroy_HP_BAR(HP_BAR* hp_bar) {
	hp_bar->x = 0.0f;
	hp_bar->y = 0.0f;
	hp_bar->width  =  0.0f;
	hp_bar->height =  0.0f;
}