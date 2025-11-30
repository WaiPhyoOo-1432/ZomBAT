//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu

#include "Global.h"
#include "level_editor.h"
#include "tilepiece.h"
#include "Entity.h"
#include "util.h"
#include "cprocessing.h"
#include <stdio.h>
#include <direct.h>	//_mkdir
#include <stdlib.h>
#include "tilemap.h"
#include <math.h>
#include "global.h"
#include "ui.h"
#include "menu.h"

//int is_saving = 0;
Inputbox ipbox;

enum LE_MODES level_editor_mode;
struct Grid grid;
CP_Vector grid_start_position;

CP_Vector editor_offset;
CP_Vector editor_index_offset;
CP_Vector editor_buffer;
CP_BOOL editor_place_flag = TRUE;

int in_debug = 0;
int is_on_grid = 0;

int grid_collision_layer[MAXGRID_I][MAXGRID_J];
CP_Vector grid_sprite_layer[MAXGRID_I * MAXGRID_J];
int grid_layer_colors[MAXGRID_I * MAXGRID_J];
Entity collidables[MAXGRID_I * MAXGRID_J * 2];
struct TilePiece tile_piece[MAXGRID_I][MAXGRID_J];



int grid_max_i = MAXGRID_I;
int grid_max_j = MAXGRID_J;
float grid_width = (float)GRID_WIDTH;
float grid_height = (float)GRID_HEIGHT;

float padding = 1.0f;

//save level to the maps folder
int level_save(char const *filename,int collision_layer[][MAXGRID_J],Entity* collision_array, CP_Vector* _grid_sprite_layer) {

	char const folder[10] = "Levels";
	//if folder exists _mkdir returns -1
	int success_ = _mkdir(folder);
	const char filepath[50] = { 0 };
	sprintf_s(filepath, 50 , "Assets/maps/%s.txt", filename);
	FILE *save_file;
	int err = fopen_s(&save_file,filepath, "w");
	if (err < 0) {
		return -1;
	}

	if (!success_) {
		return -1;
	}

	if (save_file == NULL) {
		return -1;
	}
	fprintf_s(save_file, "Collision_Layer\n");
	for (int i = 0; i < grid_max_i; ++i) {
		for (int j = 0; j < grid_max_j; ++j) {
			char buffer[3];
			sprintf_s(buffer, 3, "%d,", collision_layer[i][j]);
			fputs(buffer, save_file);
		}
		fprintf_s(save_file, "\n");
	}
	fprintf_s(save_file, "Collidables\n");
	for (int o = 0; o < (grid_max_i * grid_max_j * 2); ++o) {
		int active = collision_array[o].is_active;
		float x = collision_array[o].pos.x;
		float y = collision_array[o].pos.y;
		float w = collision_array[o].area.x;
		float h = collision_array[o].area.y;

		char buf[50];
		sprintf_s(buf, 50, "%d-%.2f-%.2f-%.2f-%.2f\n", active, x, y, w, h);
		fputs(buf, save_file);
	}
	fprintf_s(save_file, "Sprite_Layer\n");
	for (int a = 0; a < (grid_max_i * grid_max_j); ++a) {
		char buffer[50];
		sprintf_s(buffer, 50, "%d-%d,", (int)_grid_sprite_layer[a].x, (int)_grid_sprite_layer[a].y);
		fputs(buffer, save_file);
		if ((a % grid_max_i) == 0) {
			fprintf_s(save_file, "\n");
		}
	}
	fclose(save_file);
	return 1;
}
//switch between pages of tile
void page_change(CP_Vector* offset, int collumn, int row, CP_BOOL next, CP_Vector pos, CP_Vector scale, CP_Vector mouse_position) {
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {

		if (is_area_hovered(pos.x, pos.y, scale.x, scale.y, mouse_position.x, mouse_position.y)) {
			if (next == TRUE) {
				if (offset->x > (27 - collumn)) {
					offset->x = 0;
					offset->y += 2;
				}
				if (offset->y > (float)(20 / row + 2)) {
					offset->x = 0.0f;
					offset->y = 0.0f;
				}
				offset->x += 1;
			}
			else {
				if (offset->x < 0) {
					offset->x = (float)(27 - collumn);
					offset->y -= 2.0f;
				}
				if (offset->y < 0) {
					offset->x = (float)(27 - collumn);
					offset->y = (float)(20 / row + 2);
				}
				offset->x -= 1;
			}
		}
	}
}

void grid_update() {
	int current_grid_i = grid_find_i(grid_start_position.y, grid_max_i, grid_height, CP_Input_GetMouseY() - editor_offset.y);
	int current_grid_j = grid_find_j(grid_start_position.x, grid_max_j, grid_width, CP_Input_GetMouseX() - editor_offset.x);

	if (CP_Input_KeyDown(KEY_LEFT_ALT) && CP_Input_KeyTriggered(KEY_S)) {
		/*is_saving = 1;
		inputbox_rect_init(&ipbox,g_font, (float)CP_System_GetWindowWidth() * 0.5f,
			(float)CP_System_GetWindowHeight() * 0.5f,250,100,20,10,1,white);*/

		int err = level_save("map", grid_collision_layer, collidables, grid_sprite_layer);
		if (!err) {
			return;
		}
	}

	if (editor_place_flag == TRUE && CP_Input_MouseDown(MOUSE_BUTTON_LEFT)) {
		grid_sprite_layer[current_grid_i * grid_max_i + current_grid_j] = editor_buffer;
	}
	if (editor_place_flag == TRUE && CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) {
		grid_sprite_layer[current_grid_i * grid_max_i + current_grid_j] = CP_Vector_Set(-1, -1);
	}


	//corner
	if (CP_Input_KeyDown(KEY_1)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 1;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = blue;
		tilepiece_destroy(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j, collidables);
		tilepiece_initialize_corner(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
	}

	//wall flat
	if (CP_Input_KeyDown(KEY_2)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 2;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = green;
		tilepiece_destroy(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j, collidables);
		tilepiece_initialize_flat(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
	}

	//door
	if (CP_Input_KeyDown(KEY_3)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 3;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = yellow;
		tilepiece_destroy(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j, collidables);
		tilepiece_initialize_door(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
	}

	//gone/erase
	if (CP_Input_KeyDown(KEY_E)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 0;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = red;
		tilepiece_destroy(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j, collidables);
	}


	if (CP_Input_KeyDown(KEY_LEFT)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_left(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_RIGHT)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_right(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_DOWN)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_bottom(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_UP)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_top(&tile_piece[current_grid_i][current_grid_j], current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
		}
	}
}

void editor_pickable_tile(CP_Image tilemap, float position_x, float position_y, float width, float height, int index_row, int index_collumn, int row, int collumn, CP_Vector mouse_position) {
	float w = width;
	float h = height;
	if (is_area_hovered(position_x + 20.0f, position_y + 20.0f, width + 10.0f, height + 10.0f, mouse_position.x, mouse_position.y)) {
		w *= 1.1f;
		h *= 1.1f;
		
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		editor_buffer = CP_Vector_Set((float)index_row, (float)index_collumn);
		}
	}

	CP_Graphics_DrawRect(position_x + 5.0f, position_y + 5.0f, w, h);
	sprite_draw(tilemap, position_x, position_y, w, h, index_row, index_collumn, row, collumn, 1.0f, FALSE, 0.0f, 255);
}

void editor_menu(int row, int collumn, CP_Vector* index_offset) {
	CP_Vector mouse_position = CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY());
	CP_Vector screen = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	float limit = 200;
	float local_padding = 20;
	if (is_area_hovered(screen.x/2, limit/2, screen.x - limit * 2, limit + 50 ,mouse_position.x ,mouse_position.y)) {
		editor_place_flag = FALSE;
	}
	else {
		editor_place_flag = TRUE;
	}

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 100));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Graphics_DrawRectAdvanced(limit, 0, screen.x - limit * 2, limit, 0 , 10);

	sprite_draw(g_tilemap_cursor, limit + local_padding, limit/2 - local_padding, 32, 32, 4, 13, 11, 20, 1, FALSE, 0, 255);
	page_change(index_offset,row,collumn, FALSE, CP_Vector_Set(limit + local_padding, 0), CP_Vector_Set(local_padding * 2,limit), mouse_position);

	for (int i = (int)index_offset->x; i < collumn + index_offset->x; i++) {
		for (int j = (int)index_offset->y; j < row + index_offset->y; j++) {
			//int x = i * (64 + padding) + limit + padding * 4;
			float x = (screen.x - limit * 2.0f - local_padding * 4.0f) / collumn * ((float)i - index_offset->x)+limit + local_padding * 2.0f + 20.0f;
			float y = ((float)j - index_offset->y) * (64.0f + local_padding) + local_padding;
			CP_Settings_Fill(CP_Color_Create(0,0,0,255));
			editor_pickable_tile(g_tilemap_map, x, y, 64.0f, 64.0f, j, i, 20, 27, mouse_position);
		}
	}

	sprite_draw(g_tilemap_cursor, screen.x - limit - local_padding * 2, limit/2 - local_padding, 32, 32, 4, 12, 11, 20, 1, FALSE, 0, 255);
	page_change(index_offset, collumn, row, TRUE, CP_Vector_Set(screen.x - limit - local_padding, 0), CP_Vector_Set(local_padding * 2, limit), mouse_position);
}




void offset_update() {
	editor_offset.x = CP_Math_ClampFloat(editor_offset.x, -((float)CP_System_GetWindowWidth()*2), (float)CP_System_GetWindowWidth()/2);
	editor_offset.y = CP_Math_ClampFloat(editor_offset.y, -((float)CP_System_GetWindowHeight()*4), (float)CP_System_GetWindowHeight()/2);
	CP_Vector mouse_position = CP_Vector_Set((float)CP_Input_GetMouseX(), (float)CP_Input_GetMouseY());
	CP_Vector screen = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	float limit = 100.0f;
	if (CP_Input_KeyDown(KEY_LEFT_SHIFT)) {
		if (mouse_position.x > screen.x - limit) {
			editor_offset.x -= math_absolute(100.0f - (screen.x - mouse_position.x)) / 5.0f;
		}
		if (mouse_position.y > screen.y - limit) {
			editor_offset.y -= math_absolute(100.0f - (screen.y - mouse_position.y)) / 5.0f;
		}
		if (mouse_position.x < limit) {
			editor_offset.x += math_absolute(limit - mouse_position.x) / 5.0f;
		}
		if (mouse_position.y < limit) {
			editor_offset.y += math_absolute(limit - mouse_position.y) / 5.0f;
		}
	}
}

void grid_render() {
	for (int i = 0; i < grid_max_i; ++i) {
		for (int j = 0; j < grid_max_j; ++j) {
			int current_x = (int)((float)j * grid_width + editor_offset.x);
			int current_y = (int)((float)i * grid_height + editor_offset.y);
			if (current_x + 128 >= 0 && current_x - 128 <= CP_System_GetWindowWidth() && current_y + 128 >= 0 && current_y - 128 <= CP_System_GetWindowHeight()) {
				CP_Settings_Fill(CP_Color_CreateHex(grid_layer_colors[i * grid_max_i + j]));
				CP_Settings_RectMode(CP_POSITION_CORNER);
				CP_Settings_Stroke(CP_Color_CreateHex(black));
				CP_Graphics_DrawRect(grid_start_position.x + (float)j * grid_width + editor_offset.x, grid_start_position.y + (float)i * grid_height + editor_offset.y, grid_width, grid_height);
				CP_Settings_ImageMode(CP_POSITION_CORNER);
				sprite_draw(g_tilemap_map,  (float)j * grid_width + editor_offset.x, (float)i * grid_height + editor_offset.y, grid_width, grid_height, (int)grid_sprite_layer[i * grid_max_i + j].x, (int)grid_sprite_layer[i * grid_max_i + j].y, 20, 27, 1.0f, FALSE, 0.0f, 255);
			}
			if (is_area_hovered(j * grid_width + grid_width/2 + editor_offset.x, (float)i * grid_height + grid_height/2.0f + editor_offset.y, grid_width, grid_height, (float)CP_Input_GetMouseX(), (float)CP_Input_GetMouseY()) && editor_place_flag == TRUE ) {
				sprite_draw(g_tilemap_map, (float)j * grid_width + editor_offset.x, (float)i * grid_height + editor_offset.y, grid_width, grid_height, (int)editor_buffer.x, (int)editor_buffer.y, 20, 27, 1.0f, FALSE, 0.0f, 255);
			}

		}
	}
	if (in_debug) {
		if (is_on_grid) {
			int cur_grid_i = grid_find_i(grid_start_position.y, grid_max_i, grid_height, CP_Input_GetMouseY());
			int cur_grid_j = grid_find_j(grid_start_position.x, grid_max_j, grid_width, CP_Input_GetMouseX());

			char _grid[50] = { 0 };
			sprintf_s(_grid, 50, "Current Grid: I:%d,J:%d", cur_grid_i , cur_grid_j);
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Settings_TextSize(20);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(_grid, 1300, 30, 300);

			char type_grid[50] = { 0 };
			char grid_type[10];
			switch (grid_collision_layer[cur_grid_i][cur_grid_j])
			{
			case 0: sprintf_s(grid_type, 10, "EMPTY"); break;
			case 1: sprintf_s(grid_type, 10, "CORNER"); break;
			case 2: sprintf_s(grid_type, 10, "FLAT");  break;
			case 3: sprintf_s(grid_type, 10, "DOOR"); break;
			default: break;
			}
			sprintf_s(type_grid, 50, "Grid Type: %s",grid_type);
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Settings_TextSize(20);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(type_grid, 1300, 50, 300);

			sprintf_s(type_grid, 50, "Selected Tile: %.1f %.1f", editor_buffer.x, editor_buffer.y);
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Settings_TextSize(20);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(type_grid, 1300, 70, 300);


			sprintf_s(type_grid, 50, "Disable place tile: %d", editor_place_flag);
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Settings_TextSize(20);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(type_grid, 1300, 90, 300);
		}
	}

}

void render_collisions() {
	for (int i = 0; i < grid_max_i * grid_max_j * 2; ++i) {
		CP_Settings_Fill(CP_Color_CreateHex(white));
		CP_Settings_RectMode(CP_POSITION_CENTER);
		CP_Settings_NoStroke();
		CP_Graphics_DrawRect(collidables[i].pos.x + editor_offset.x, collidables[i].pos.y + padding + editor_offset.y, collidables[i].area.x, collidables[i].area.y);
	}
}

void level_editor_init() {
	inputbox_destroy(&ipbox);

	grid_start_position = CP_Vector_Set(0.0f, 0.0f);
	editor_index_offset = CP_Vector_Set(0.0f, 0.0f);

	editor_offset = CP_Vector_Zero();
	editor_buffer = CP_Vector_Zero();

	//claculate git struct variables
	grid.total_width = grid_max_j * grid_width;
	grid.total_height = grid_max_i * grid_height;
	grid.width = grid_width;
	grid.height = grid_height;
	float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	float grid_pos_Y = grid_start_position.y + grid.total_height * 0.5f;
	grid.pos = CP_Vector_Set(grid_pos_X,grid_pos_Y);

	//set colors of grid to all red
	if(!load_level("map", collidables, grid_collision_layer, grid_layer_colors, grid_sprite_layer)){
		for (int a = 0; a < (grid_max_i * grid_max_j); ++a) {
			if (a % 64 == 0 || a < 64 || (a + 1) % 64 == 0 || ( 4032 <= a && a <= 4096)) {
				grid_layer_colors[a] = red;
				grid_sprite_layer[a].y = 0;
				grid_sprite_layer[a].x = 12;
			}
			else {
				grid_sprite_layer[a].y = (float)CP_Random_RangeInt(0, 4);
				grid_sprite_layer[a].x = 0.0f;
			}
		}

		for (int i = 0; i < grid_max_i; ++i) {
			for (int j = 0; j < grid_max_j; ++j) {
				if (i == 0 || j == 0 || i == 63 || j == 63) {
					grid_collision_layer[i][j] = 2;
					tilepiece_initialize_flat(&tile_piece[i][j], i, j, grid_max_i, grid_max_j
						, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
					if (j == 0){
						turn_right(&tile_piece[i][j], i, j, grid_max_i, grid_max_j
							, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
					}
					if (i == 0){
						turn_bottom(&tile_piece[i][j], i, j, grid_max_i, grid_max_j
							, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
					}
					if (j == 63){
						turn_top(&tile_piece[i][j], i, j, grid_max_i, grid_max_j
							, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
					}
					if (j == 63){
						turn_left(&tile_piece[i][j], i, j, grid_max_i, grid_max_j
							, grid_width, grid_height, grid_start_position.x, grid_start_position.y, collidables);
					}
			 
				}
			
				else {
					grid_collision_layer[i][j] = 0;

				}
			}
		}
	}
}
void level_editor_update() {
	CP_Graphics_ClearBackground(CP_Color_CreateHex(yellow));
	//check if the mouse is on grid
	if (on_grid(grid_start_position.x, grid_start_position.y
		, grid.total_width, grid.total_height,
		CP_Input_GetMouseX(), CP_Input_GetMouseY())) {
		is_on_grid = 1;
	}
	else {
		is_on_grid = 0;
	}
	if (CP_Input_KeyTriggered(KEY_F1)) { in_debug = !in_debug; }
	if (CP_Input_KeyTriggered(KEY_ESCAPE)) { CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit); }
	offset_update();
	grid_update();
	grid_render();
	render_collisions();
	editor_menu(2, 12, &editor_index_offset);
	//if (!is_saving) {
	//	CP_Graphics_ClearBackground(CP_Color_CreateHex(yellow));
	//	//check if the mouse is on grid
	//	if (on_grid(grid_start_position.x, grid_start_position.y
	//		, grid.total_width, grid.total_height,
	//		CP_Input_GetMouseX(), CP_Input_GetMouseY())) {
	//		is_on_grid = 1;
	//	}
	//	else {
	//		is_on_grid = 0;
	//	}
	//	if (CP_Input_KeyTriggered(KEY_F1)) { in_debug = !in_debug; }
	//	if (CP_Input_KeyTriggered(KEY_ESCAPE)) { CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit); }
	//	offset_update();
	//	grid_update();
	//	grid_render();
	//	render_collisions();
	//	editor_menu(2, 12, &editor_index_offset);
	//}
	/*else if (is_saving) {
		CP_Graphics_ClearBackground(CP_Color_CreateHex(grey));

		inputbox_update(&ipbox);
		if (ipbox.activated && CP_Input_KeyTriggered(KEY_ENTER)) {
			int s_error = level_save(ipbox.text, grid_collision_layer, collidables, grid_sprite_layer);
			if (s_error < 0) {
				return;
			}
			is_saving = 0;
		}
		if (CP_Input_KeyTriggered(KEY_ESCAPE)) {
			is_saving = 0;
		}
		inputbox_render(&ipbox);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER,CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(80);
		CP_Font_Set(g_font_ross);
		CP_Font_DrawText("Saving in progress", (float)CP_System_GetWindowWidth() * 0.5f,
			(float)CP_System_GetWindowHeight() * 0.15f);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(80);
		CP_Font_DrawText("Enter map name and press enter to save", (float)CP_System_GetWindowWidth() * 0.5f,
			(float)CP_System_GetWindowHeight() * 0.8f);
	}*/
}
void level_editor_exit() {

}