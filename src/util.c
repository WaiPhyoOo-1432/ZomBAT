//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu


#include "util.h"
#include "cprocessing.h"
#include "Entity.h"
#include "timer.h"
#include "score.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define PI 3.1416

float math_absolute(float num) {
	return (num < 0) ? -num : num;
}

int point2circle_intersect(float pointX, float pointY, float circleX, float circleY, float diameter) {
	float radius = diameter * 0.5f;
	float dx = pointX - circleX;
	float dy = pointY - circleY;
	float distanceSquared = (dx * dx + dy * dy);

	return (distanceSquared < radius * radius)? 1 : 0;
}

int point2rect_intersect(float rx, float ry, float w, float h, float px, float py) {
	float minX = rx - w * 0.5f;
	float maxX = rx + w * 0.5f;

	float minY = ry - h * 0.5f;
	float maxY = ry + h * 0.5f;
	
	return(minX <= px && px <= maxX && minY <= py && py <= maxY) ? 1 : 0;
}

int rect2rect_intersect(float r1X, float r1Y, float r1W, float r1H, float r2X, float r2Y, float r2W, float r2H) {
	float r1_minX = r1X - r1W * 0.5f;
	float r1_maxX = r1X + r1W * 0.5f;
	float r1_minY = r1Y - r1H * 0.5f;
	float r1_maxY = r1Y + r1H * 0.5f;

	float r2_minX = r2X - r2W * 0.5f;
	float r2_maxX = r2X + r2W * 0.5f;
	float r2_minY = r2Y - r2H * 0.5f;
	float r2_maxY = r2Y + r2H * 0.5f;

	return (r1_minX < r2_maxX && r1_maxX > r2_minX && r1_minY < r2_maxY && r1_maxY > r2_minY)? 1 : 0;
}

int circle2circle_intersect(float c1X, float c1Y, float c1D, float c2X, float c2Y, float c2D) {
	float r1 = c1D * 0.5f;
	float r2 = c2D * 0.5f;
	float radii = r1 + r2;

	float dx = c1X - c2X;
	float dy = c1Y - c2Y;
	float distanceSquared = dx * dx + dy * dy;

	return (distanceSquared <= radii * radii)? 1 : 0;
}

int rect2circle_intersect(float rX, float rY, float rW, float rH, float cX, float cY, float cD) {
	float minX = rX - rW * 0.5f;
	float maxX = rX + rW * 0.5f;

	float minY = rY - rH * 0.5f;
	float maxY = rY + rH * 0.5f;

	float nearestX = CP_Math_ClampFloat(cX, minX, maxX);
	float nearestY = CP_Math_ClampFloat(cY, minY, maxY);

	//if nearest point intersect with circle then it is intersecting.
	return (point2circle_intersect(nearestX, nearestY, cX, cY, cD))? 1 : 0;
}

int is_area_hovered(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y)
{
	return ((click_x >= area_center_x - area_width / 2 && click_x <= area_center_x + area_width / 2) &&
		(click_y >= area_center_y - area_height / 2 && click_y <= area_center_y + area_height / 2))
		? 1 : 0;
}

int is_slider_clicked(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y) {
	return (click_x <= right_x && click_x >= left_x && click_y <= right_y && click_y >= left_y)? 1 : 0;
}

float sliderDrag_return(float left_x, float right_x, float click_x)
{
	return (click_x - left_x) / (right_x - left_x);
}
int grid_find_i(float start_pos_y, int max_i, float grid_height, float point_y) {
	return CP_Math_ClampInt((int)((point_y - start_pos_y) / grid_height), 0, max_i - 1);
}
int grid_find_j(float start_pos_x, int max_j, float grid_width, float point_x) {
	return CP_Math_ClampInt((int)((point_x - start_pos_x) / grid_width), 0, max_j - 1);
}
int on_grid(float grid_center_x, float grid_center_y, float grid_width, float grid_height, float point_x, float point_y) {
	return is_area_hovered(grid_center_x, grid_center_y, grid_width, grid_height, point_x, point_y);
}

int load_level(char const* level_name, Entity* collidables, int collisionLayer[][MAXGRID_J], int grid_with_collision[], CP_Vector* grid_sprite) {
	char level_path[50];
	sprintf_s(level_path, 50, "Assets/maps/%s.txt", level_name);
	FILE* level_data_file;
	fopen_s(&level_data_file, level_path, "r");
	if (level_data_file == NULL) { return -1; }

	int counter = 0;

	char current_line[17];
	while (fgets(current_line, sizeof(current_line), level_data_file)) {
		//checks if the label is substring of the current line read from file
		if (strstr(current_line, "Collision_Layer")) {
			for (int i = 0; i < MAXGRID_I; ++i) {
				for (int j = 0; j < MAXGRID_J; ++j) {
					int value;
					fscanf_s(level_data_file, "%d,", &value);
					collisionLayer[i][j] = value;
					if (value != 0) {
						grid_with_collision[counter] = i * MAXGRID_I + j;
						counter++;
					}
				}
			}
		}
		if (strstr(current_line, "Collidables")) {
			for (int i = 0; i < (MAXGRID_I * MAXGRID_J * 2); ++i) {
				int a;
				float x, y, w, h;
				fscanf_s(level_data_file, "%d-%f-%f-%f-%f", &a, &x, &y, &w, &h);
				static_RectangleEntity_initialize(&collidables[i], CP_Vector_Set(x, y), CP_Vector_Set(w, h));
			}
		}
		if (strstr(current_line, "Sprite_Layer")) {
			for (int i = 0; i < (MAXGRID_I * MAXGRID_J); ++i) {
				int j = 0, k = 0;
				fscanf_s(level_data_file, "%d-%d,", &j, &k);
				grid_sprite[i].x = (float)j;
				grid_sprite[i].y = (float)k;
			}
		}
	}
	fclose(level_data_file);
	return counter;
}

void lerp_update(float* lerp, int amount, CP_BOOL increment) {
	if (increment == TRUE) {
		*lerp += (1.0f - *lerp) * (float)(1.0 - exp(-CP_System_GetDt() * amount));
		if (*lerp >= 1.0f) {
			*lerp = 1.0f;
		}
	}
	else {
		*lerp -= (1.0f - *lerp) * (float)(1.0 - exp(-CP_System_GetDt() * amount));
		if (*lerp < 0.0f) {
			*lerp = 0.0f;
		}
	}
}

int find_surrounding_tiles(float ex, float ey, int layer[][MAXGRID_J], int* final_array) {
	int entity_grid_i = grid_find_i(0.0f, MAXGRID_I, GRID_HEIGHT, ey);
	int entity_grid_j = grid_find_j(0.0f, MAXGRID_J, GRID_WIDTH, ex);
	//contains the value of collision layer
	int entity_grid_1i = (entity_grid_i - 1 < 0) ? 0 : entity_grid_i - 1;
	int entity_grid_i1 = (entity_grid_i + 1 > MAXGRID_I) ? MAXGRID_I - 1 : entity_grid_i + 1;

	int entity_grid_1j = (entity_grid_j - 1 < 0) ? 0 : entity_grid_j - 1;
	int entity_grid_j1 = (entity_grid_j + 1 > MAXGRID_J) ? MAXGRID_J - 1 : entity_grid_j + 1;

	int col_layer_index[9] = {
		//if player's i and j are 1,1 respectively then

		layer[entity_grid_1i][entity_grid_1j],
		layer[entity_grid_1i][entity_grid_j],
		layer[entity_grid_1i][entity_grid_j1],
		layer[entity_grid_i][entity_grid_1j],
		layer[entity_grid_i][entity_grid_j],
		layer[entity_grid_i][entity_grid_j1],
		layer[entity_grid_i1][entity_grid_1j],
		layer[entity_grid_i1][entity_grid_j],
		layer[entity_grid_i1][entity_grid_j1]
	};
	//contain the index of collisions within 8 tiles of colliding object
	int col_index[9] = {
		(entity_grid_1i)*MAXGRID_I + entity_grid_1j ,
		(entity_grid_1i)*MAXGRID_I + entity_grid_j,
		(entity_grid_1i)*MAXGRID_I + entity_grid_j1,
		(entity_grid_i)*MAXGRID_I + entity_grid_1j,
		(entity_grid_i)*MAXGRID_I + entity_grid_j,
		(entity_grid_i)*MAXGRID_I + entity_grid_j1,
		(entity_grid_i1)*MAXGRID_I + entity_grid_1j,
		(entity_grid_i1)*MAXGRID_I + entity_grid_j,
		(entity_grid_i1)*MAXGRID_I + entity_grid_j1
	};
	int total_check = 0;
	for (int a = 0; a < 9; ++a) {
		if (col_layer_index[a] != 0) {
			final_array[total_check] = col_index[a] * 2;
			//if collision is not flat piece then insert the second rect. if not ignore it
			if (col_layer_index[a] != 2) final_array[++total_check] = col_index[a] * 2 + 1;
			++total_check;
		}
	}
	return total_check;
}

float math_ease_out_elastic(float x) {
	double c4 = (2.0 * PI) / 3.0;

	return (x == 0.0f) ? 0.0f : (x == 1.0f ? 1.0f: 
		(float)(pow(2.0, -10.0 * (double)x) * sin(((double)x * 10.0 - 0.75) * c4) + 1.0) );
}

float math_ease_in_out_cubic(float x) {
	return (x < 0.5f) ? (4.0f * x * x * x) : (float)(1.0 - pow(-2.0 * (double)x + 2.0, 3.0) / 2.0);
}

float easeInExpo(float x){
return (x ==  0.0f) ? 0.0f : (float)pow(2.0, 10.0 * (double)x - 10.0);

}

float degree2radian(float degree) {
	const float pi = 3.14159265358979323846f;
	return pi / 180.0f * degree;
}

CP_Vector math_rotation_matrix(int x, int y, float angle) {
	double radian = PI / 180.0 * (double)angle;
	double new_x = (double)x * cos(radian) - y * sin(radian);
	double new_y = (double)x * sin(radian) + y * cos(radian);
	CP_Vector vector = CP_Vector_Set((float)new_x, (float)new_y);
	return vector;
}

CP_Vector math_cubic_bezier(float t, CP_Vector p0, CP_Vector p1, CP_Vector p2, CP_Vector p3) {
	CP_Vector vector = CP_Vector_Zero();
	double d_t = (double)t;

	vector.x = (float)(pow(1.0 - d_t, 3.0) * (double)p0.x + (3.0 * pow(1.0 - d_t, 2.0) * d_t * (double)p1.x) + (3.0 * (1.0 - d_t) * pow(d_t, 2.0) * (double)p2.x) + (pow(d_t, 3.0) * (double)p3.x));
	vector.y = (float)(pow(1.0 - d_t, 3.0) * (double)p0.y + (3.0 * pow(1.0 - d_t, 2.0) * d_t * (double)p1.y) + (3.0 * (1.0 - d_t) * pow(d_t, 2.0) * (double)p2.y) + (pow(d_t, 3.0) * (double)p3.y));

	return vector;
}

void alpha_update(int* alpha, CP_BOOL alpha_up, int speed_in, int speed_out) {
	if (alpha_up == TRUE) {
		*alpha = (int)(CP_Math_ClampFloat((float)(*alpha) + (255.0f) * (float)(1.0 - exp(-(double)CP_System_GetDt() * (double)speed_in)), 0.0f, 255.0f));
	}
	else {
		*alpha = (int)(CP_Math_ClampFloat((float)(*alpha) - (float)(*alpha) * (float)(1.0 - exp(-(double)CP_System_GetDt() * (double)speed_out)), 0.0f, 255.0f));

	}
}

int load_scoreboard(Leaderboard* leaderboard) {
	FILE* scoreboard = NULL;
	fopen_s(&scoreboard, "scoreboard.txt", "r");
	int count = 0;
	if (scoreboard == NULL) { 
		return -1; 
	}
	for (int i = 0; i < MAX_LEADERBOARD; ++i) {
		char name[256] = { 0 }; float time; int points;
		//check if all three were able to parse
		if (fscanf_s(scoreboard, "%255[^,],%f,%d\n", name, 256, &time, &points) < 3) {
			break;
		}
		strcpy_s(leaderboard->name[i], sizeof(leaderboard->name[i]), name);
		leaderboard->time[i] = time;
		leaderboard->points[i] = points;
		++count;
	}
	fclose(scoreboard);
	return count;
}

int save_scoreboard(Leaderboard* leaderboard, int count
	, char const* name, float curTime, int curScore) {
	FILE* scoreboard = NULL;
	if (count >= MAX_LEADERBOARD) {
		fopen_s(&scoreboard, "scoreboard.txt", "w");
	}
	else {
		fopen_s(&scoreboard, "scoreboard.txt", "a");
	}
	if (scoreboard == NULL) {
		return -1;
	}
	if (count >= MAX_LEADERBOARD) {
		for (int i = 1; i < count; ++i) {
			fprintf(scoreboard, "%s,%.2f,%d\n", leaderboard->name[i], leaderboard->time[i], leaderboard->points[i]);
		}
	}
	fprintf(scoreboard, "%s,%.2f,%d\n", name, curTime, curScore);
	fclose(scoreboard);
	return 1;
}