#pragma once
#ifndef UTIL_HEADER
#define UTIL_HEADER

#include "Global.h"
#include "Entity.h"

float absolute_return(float num);

//intersect between shapes
int point2circle_intersect(float pointX, float pointY, float circleX, float circleY, float diameter);
int rect2rect_intersect(float r1X, float r1Y, float r1W, float r1H, float r2X, float r2Y, float r2W, float r2H);
int circle2circle_intersect(float c1X, float c1Y, float c1D, float c2X, float c2Y, float c2D);
int rect2circle_intersect(float rX, float rY, float rW, float rH, float cX, float cY, float cD);

//check mouse click
int is_area_hovered(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y);
int is_slider_clicked(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y);
float sliderDrag_return(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y);

int grid_find_i(float start_pos_y, int max_i, float grid_height, float point_y);
int grid_find_j(float start_pos_x, int max_j ,float grid_width, float point_x);
int on_grid(float grid_center_x, float grid_center_y, float grid_width, float grid_height, float point_x, float point_y);

int load_level(char const* level_name, Entity* collidables, int collisionLayer[][MAXGRID_J], int grid_with_collision[], CP_Vector* grid_sprite);
void lerp_update(float* lerp, int amount, CP_BOOL increment);
int find_surrounding_tiles(float ex, float ey, int layer[][MAXGRID_J], int* final_array);
#endif // !UTIL_HEADER
