//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#include "cprocessing.h"
#include "tilemap.h"
#include "math.h"
#include <stdlib.h>
#include "Global.h"


const float square(float x) {
	return x * x;
}

float angle_cal_return(float origin_x, float origin_y, float end1_x , float end1_y, float end2_x, float end2_y) {
	const double PI = 3.1415926;
	CP_Vector v1 = CP_Vector_Set(end1_x - origin_x, (end1_y - origin_y));
	CP_Vector v2 = CP_Vector_Set(end2_x - origin_x, (end2_y - origin_y));

	float x = (float)(((double)v1.x * (double)v2.x + (double)v1.y * (double)v2.y) / (sqrt((double)square(v1.x) + (double)square(-v1.y)) * (sqrt((double)square(v2.x) + (double)square(v2.y)))));

	if (v2.y > 0.0f) {
		return (float)(acos(x) * 180.0 / PI);
	}
	else {
		return (float)(360 - (acos(x) * 180.0 / PI));
	}
}


//initialize all of the assets to be used
void tilesheet_init() {
	g_tilemap_map = CP_Image_Load("Assets/sprite/tilesheet_complete_2X.png");
	g_tilemap_player = CP_Image_Load("Assets/sprite/hitman/baseball_guy.png");
	g_bat = CP_Image_Load("Assets/sprite/bat/bat.png");
	g_bat_charged = CP_Image_Load("Assets/sprite/bat/bat_charged.png");
	g_zombie = CP_Image_Load("Assets/sprite/zombie/zoimbie1_hold.png");
	g_zombie_hair = CP_Image_Load("Assets/sprite/zombie/zoimbie1_hair_hold.png");
	g_zombie_runner = CP_Image_Load("Assets/sprite/zombie/zoimbie1_runner_hold.png");
	g_fx_circle = CP_Image_Load("Assets/sprite/circle_05.png");
	g_tilemap_player_hit = sprite_update(CP_Image_Load("Assets/sprite/hitman/baseball_guy2.png"), CP_Color_Create(0,0,0,150));
	g_tilemap_cursor = CP_Image_Load("Assets/sprite/cursor.png");
	g_tilemap_keyboard = CP_Image_Load("Assets/sprite/keyboard.png");
	g_logo = CP_Image_Load("Assets/sprite/logo2.png");
	//powerups
	g_fk = CP_Image_Load("Assets/sprite/powerups/further_knockback.png");
	g_inv = CP_Image_Load("Assets/sprite/powerups/Invincible.png");
	g_os = CP_Image_Load("Assets/sprite/powerups/1_hit_wonder.png");
	g_arm = CP_Image_Load("Assets/sprite/powerups/arm.png");
	//items
	g_med	= CP_Image_Load("Assets/sprite/items/med.png");
	g_pills = CP_Image_Load("Assets/sprite/items/pills.png");
	g_bottle = CP_Image_Load("Assets/sprite/items/bottle.png");
}

//initialize the sprite details
void sprite_init(struct Sprite* p, CP_Image spritesheet, int index_x, int index_y, float width, float height) {
	p->spritesheet = spritesheet;
	p->index.x = (float)index_x;
	p->index.y = (float)index_y;
	p->size.x = width;
	p->size.y = height;
	p->flip = FALSE;
}

CP_Image sprite_update(CP_Image sprite, CP_Color color) {
	CP_Image re_sprite = sprite;
	int arraySize = CP_Image_GetWidth(re_sprite) * CP_Image_GetHeight(re_sprite);
	CP_Color* colorArray = malloc(arraySize * sizeof(CP_Color));
	CP_Image_GetPixelData(re_sprite, colorArray);

	for (int i = 0; i < arraySize; i++) {
		if (colorArray != NULL) {
			if (colorArray[i].a != 0) {
				colorArray[i].g += color.g;
				colorArray[i].b += color.b;
				colorArray[i].r += color.r;
				colorArray[i].a = color.a;

			}

		}
	}
	CP_Image_UpdatePixelData(re_sprite, colorArray);
	free(colorArray);
	return re_sprite;
}

void sprite_draw(CP_Image tilemap, float position_x, float position_y, float width, float height, int index_row, int index_collumn, int row, int collumn, float scale, CP_BOOL flip, float rotation, int alpha) {
	float tm_width = (float)CP_Image_GetWidth(tilemap);
	float tm_height = (float)CP_Image_GetHeight(tilemap);

	float s0 = index_collumn * tm_width / (float)collumn;
	float t0 = index_row * tm_height / (float)row;

	float s1 = (float)(index_collumn + 1) * tm_width / (float)collumn;
	float t1 = (float)(index_row + 1) * tm_height / (float)row;

	CP_Settings_ImageFilterMode(CP_IMAGE_FILTER_NEAREST);
	if (flip == FALSE) {
		CP_Image_DrawSubImageAdvanced(tilemap, position_x, position_y, width * scale, height * scale, s0, t0, s1, t1, alpha, rotation);
	}
	else {
		CP_Image_DrawSubImageAdvanced(tilemap, position_x, position_y, -width * scale, height * scale, s0, t0, s1, t1, alpha, rotation);
	}
}


void tile_grid_init(CP_Vector* arr, int size_collumn, int size_row, int min_i, int min_j, int max_i, int max_j) {
	for (int i = 0; i < size_row; i++) {
		for (int j = 0; j < size_collumn; j++) {
			arr[i * size_row + j] = CP_Vector_Set((float)CP_Random_RangeInt(min_i, max_i), (float)CP_Random_RangeInt(min_j, max_j));
		}
	}
}


void tile_grid_render(CP_Vector* arr, CP_Image tilemap, float position_x, float position_y, float width, float height, int size_tile, int size_collumn, int size_row, CP_Vector* offset, CP_BOOL reset) {

	for (int i = 0; i < size_row; i++) {
		for (int j = 0; j < size_collumn; j++) {
			int current_x = (int)((position_x + (float)i * (float)size_tile + offset->x));
			int current_y = (int)((position_y + (float)j * (float)size_tile + offset->y));
			if (current_x >= -128 && current_x  <= CP_System_GetWindowWidth() + 128 && current_y >= -128 && current_y <= CP_System_GetWindowHeight() + 128) {
				CP_Settings_ImageMode(CP_POSITION_CENTER);
				sprite_draw(tilemap, (float)current_x, (float)current_y, width, height, (int)arr[j * MAXGRID_J + i].x, (int)arr[j * MAXGRID_J + i].y, 20, 27, 1.0f, FALSE, 0.0f, 255);
			}
			if (reset == TRUE && i == size_row - 1 && j == size_collumn - 1 && (current_x <= CP_System_GetWindowWidth() || current_y <= CP_System_GetWindowHeight())) {
				offset->x = 0;
				offset->y = 0;
			}
		}
	}
}

void tile_free(void) {
	CP_Image_Free(g_bat);
	CP_Image_Free(g_bat_charged);
	CP_Image_Free(g_tilemap_map);
	CP_Image_Free(g_tilemap_player);
	CP_Image_Free(g_zombie);
	CP_Image_Free(g_zombie_hair);
	CP_Image_Free(g_zombie_runner);
	CP_Image_Free(g_fx_circle);
}