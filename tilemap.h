#pragma once

#ifndef TILE_HEADER
#define TILE_HEADER

#include "cprocessing.h"

typedef struct Sprite {
	CP_Image spritesheet;
	CP_Vector size;
	CP_Vector index;
	CP_BOOL flip;

};

extern CP_Image g_tilemap_map;
extern CP_Image g_tilemap_player;
extern CP_Image g_bat;
extern CP_Image g_zombie;
extern CP_Image g_fx_circle;

void tilesheet_init();

float angle_cal_return(float origin_x, float origin_y, float end1_x, float end1_y, float end2_x, float end2_y);

void sprite_init(struct Sprite* p, const char* filepath, int index_x, int index_y, int width, int height);

void sprite_draw(CP_Image tilemap, float position_x, float position_y, int index_row, int index_collumn, int row, int collumn, int scale, CP_BOOL flip, float rotation);

CP_Image sprite_update(CP_Image sprite, CP_Color color);

void player_sprite_init(struct Sprite* p, CP_Image sprite, int index_x, int index_y, int width, int height);

void tile_grid_init(CP_Vector* arr, int size_collumn, int size_row, int seed, int min_i, int min_j, int max_i, int max_j);
void tile_grid_render(CP_Vector* arr, CP_Image tilemap, int size_tile, int size_collumn, int size_row, CP_Vector* offset, CP_BOOL reset);
void tile_free(void);


#endif // !TILE_HEADER