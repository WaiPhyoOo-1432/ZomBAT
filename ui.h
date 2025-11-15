#pragma once
typedef struct {
	float x, y, width, height;
}HP_BAR;
void init_HP_BAR(HP_BAR* hp_bar, float x, float y, float w, float h);
void update_HP_BAR(HP_BAR* hp_bar, float new_pos_x, float new_pos_y);
void render_HP_BAR(HP_BAR* hp_bar, float curHP, float maxHP);
void destroy_HP_BAR(HP_BAR* hp_bar);