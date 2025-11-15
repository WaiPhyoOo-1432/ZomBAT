#pragma once
#ifndef UI_HEADER
#define UI_HEADER

typedef struct {
	float x, y, width, height;
}HP_BAR;
void init_HP_BAR(HP_BAR* hp_bar, float x, float y, float w, float h);
void update_HP_BAR(HP_BAR* hp_bar, float new_pos_x, float new_pos_y);
void render_HP_BAR(HP_BAR* hp_bar, float curHP, float maxHP);
void destroy_HP_BAR(HP_BAR* hp_bar);

// Simple clickable button helper
static int ui_button(float x, float y, float w, float h, const char* label)
{
	float mx = CP_Input_GetMouseX();
	float my = CP_Input_GetMouseY();
	int hovered = (mx >= x && mx <= x + w && my >= y && my <= y + h);

	// Draw button background
	CP_Settings_Fill(hovered ? CP_Color_Create(100, 100, 100, 255)
		: CP_Color_Create(60, 60, 60, 255));
	CP_Graphics_DrawRect(x + w * 0.5f, y + h * 0.5f, w, h);

	// Border
	CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
	CP_Settings_StrokeWeight(2.0f);
	CP_Graphics_DrawRect(x + w * 0.5f, y + h * 0.5f, w, h);

	// Label text
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(24);
	CP_Font_DrawText(label, x + w * 0.5f, y + h * 0.5f);

	// Return click
	return hovered && CP_Input_MouseTriggered(MOUSE_BUTTON_1);
}

#endif // !UI_HEADER
