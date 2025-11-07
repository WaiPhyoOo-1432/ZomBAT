#include "Global.h"
#include "level_editor.h"
#include "tilepiece.h"
#include "Entity.h"
#include "util.h"
#include "cprocessing.h"
#include <stdio.h>
#include <direct.h>	//_mkdir
#include <stdlib.h>

enum LE_MODES level_editor_mode;
struct Grid grid;
extern font;
CP_Vector grid_start_position;

int in_debug = 0;
int is_on_grid = 0;

int grid_collision_layer[MAXGRID_I][MAXGRID_J];
int grid_layer_colors[MAXGRID_I * MAXGRID_J];
struct Entity collidables[MAXGRID_I * MAXGRID_J * 2];
struct TilePiece tile_piece[MAXGRID_I][MAXGRID_J];

int grid_max_i = MAXGRID_I;
int grid_max_j = MAXGRID_J;
int grid_width = GRID_WIDTH;
int grid_height = GRID_HEIGHT;

float padding = 1.0f;

int save_level(char const *filename,int collision_layer[][MAXGRID_J],struct Entity* collision_array) {
	char const folder[10] = "Levels";
	//if folder exists _mkdir returns -1
	_mkdir(folder);
	char filepath[50] = { 0 };
	sprintf_s(filepath, 50 , "Levels/%s.txt", filename);
	FILE* save_file;
	fopen_s(&save_file,filepath, "w");
	if (save_file == NULL) {
		return -1;
	}
	else {
		fprintf_s(save_file, "Collision_Layer\n");
		for (int i = 0; i < grid_max_i; ++i) {
			for (int j = 0; j < grid_max_j; ++j) {
				char buffer[3];
				sprintf_s(buffer, 3, "%d,", collision_layer[i][j]);
				fputs(buffer,save_file);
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
			sprintf_s(buf, 50, "%d-%.2f-%.2f-%.2f-%.2f\n",active,x,y,w,h);
			fputs(buf,save_file);
		}
		fclose(save_file);
		return 1;
	}
}

void update_grid() {
	int current_grid_i = grid_find_i(grid_start_position.y, grid_max_i, grid_height, CP_Input_GetMouseY());
	int current_grid_j = grid_find_j(grid_start_position.x, grid_max_j, grid_width, CP_Input_GetMouseX());

	if (CP_Input_KeyTriggered(KEY_0)) {
		int s_error = save_level("Hello",grid_collision_layer, &collidables);
		if (s_error < 0) {
			fprintf(stderr,"Error opening file!!");
		}
	}

	if (CP_Input_KeyDown(KEY_1)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 1;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = blue;
		tilepiece_destroy(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j, &collidables);
		tilepiece_initialize_corner(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
	}
	if (CP_Input_KeyDown(KEY_2)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 2;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = green;
		tilepiece_destroy(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j, &collidables);
		tilepiece_initialize_flat(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
	}
	if (CP_Input_KeyDown(KEY_3)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 3;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = yellow;
		tilepiece_destroy(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j, &collidables);
		tilepiece_initialize_door(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
			, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
	}
	if (CP_Input_KeyDown(KEY_E)) {
		grid_collision_layer[current_grid_i][current_grid_j] = 0;
		//grid_layer_colors[current_grid_i * grid_max_i + current_grid_j] = red;
		tilepiece_destroy(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j, &collidables);
	}
	if (CP_Input_KeyDown(KEY_LEFT)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_left(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_RIGHT)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_right(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_DOWN)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_bottom(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
		}
	}
	if (CP_Input_KeyDown(KEY_UP)) {
		if (grid_collision_layer[current_grid_i][current_grid_j] != 0) {
			turn_top(&tile_piece, current_grid_i, current_grid_j, grid_max_i, grid_max_j
				, grid_width, grid_height, grid_start_position.x, grid_start_position.y, &collidables);
		}
	}
}

void render_grid() {
	for (int i = 0; i < grid_max_i; ++i) {
		for (int j = 0; j < grid_max_j; ++j) {
			CP_Settings_Fill(CP_Color_CreateHex(grid_layer_colors[i * grid_max_i + j]));
			CP_Settings_RectMode(CP_POSITION_CORNER);
			CP_Settings_Stroke(CP_Color_CreateHex(black));
			//CP_Graphics_DrawRect( grid_start_position.x + j * ( grid_width + padding ) , grid_start_position.y + i * (grid_height + padding),grid_width,grid_height);
			CP_Graphics_DrawRect(grid_start_position.x + j * grid_width, grid_start_position.y + i * grid_height, grid_width, grid_height);
		}
	}
	if (in_debug) {
		if (is_on_grid) {
			int cur_grid_i = grid_find_i(grid_start_position.y, grid_max_i, grid_height, CP_Input_GetMouseY());
			int cur_grid_j = grid_find_j(grid_start_position.x, grid_max_j, grid_width, CP_Input_GetMouseX());

			char grid[50] = { 0 };
			sprintf_s(grid, 50, "Current Grid: I:%d,J:%d", cur_grid_i , cur_grid_j);
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Settings_TextSize(20);
			CP_Font_Set(font);
			CP_Font_DrawTextBox(grid, 1300, 30, 300);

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
			CP_Font_Set(font);
			CP_Font_DrawTextBox(type_grid, 1300, 50, 300);
		}
	}

}

void render_collisions() {
	for (int i = 0; i < grid_max_i * grid_max_j * 2; ++i) {
		CP_Settings_Fill(CP_Color_CreateHex(white));
		CP_Settings_RectMode(CP_POSITION_CENTER);
		CP_Settings_NoStroke();
		CP_Graphics_DrawRect(collidables[i].pos.x, collidables[i].pos.y + padding, collidables[i].area.x, collidables[i].area.y);
	}
}

void level_editor_init() {
	grid_start_position = CP_Vector_Set(0.0f, 0.0f);
	//claculate git struct variables
	grid.total_width = grid_max_j * grid_width;
	grid.total_height = grid_max_i * grid_height;
	grid.width = grid_width;
	grid.height = grid_height;
	float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	float grid_pos_Y = grid_start_position.y + grid.total_height * 0.5f;
	grid.pos = CP_Vector_Set(grid_pos_X,grid_pos_Y);

	//set colors of grid to all red
	for (int a = 0; a < (grid_max_i * grid_max_j); ++a) {
		grid_layer_colors[a] = red;
	}

	for (int i = 0; i < grid_max_i; ++i) {
		for (int j = 0; j < grid_max_j; ++j) {
			grid_collision_layer[i][j] = 0;
		}
	}
}
void level_editor_update() {
	CP_Graphics_ClearBackground(CP_Color_CreateHex(yellow));
	//check if the mouse is on grid
	if (on_grid(grid.pos.x, grid.pos.y, grid_start_position.x, grid_start_position.y
		, grid.total_width, grid.total_height, 
		CP_Input_GetMouseX(), CP_Input_GetMouseY())) {
		is_on_grid = 1;
	}
	else {
		is_on_grid = 0;
	}
	if(CP_Input_KeyTriggered(KEY_F1)) { in_debug = !in_debug; }
	update_grid();
	render_grid();
	render_collisions();
}
void level_editor_exit() {

}