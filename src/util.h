//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu


#ifndef UTIL_HEADER
#define UTIL_HEADER

#include "Global.h"
#include "Entity.h"
#include "score.h"

//intersect between shapes
int point2circle_intersect(float pointX, float pointY, float circleX, float circleY, float diameter);
int point2rect_intersect(float rx,float ry,float w,float h, float px,float py);
int rect2rect_intersect(float r1X, float r1Y, float r1W, float r1H, float r2X, float r2Y, float r2W, float r2H);
int circle2circle_intersect(float c1X, float c1Y, float c1D, float c2X, float c2Y, float c2D);
int rect2circle_intersect(float rX, float rY, float rW, float rH, float cX, float cY, float cD);

//check mouse click
int is_area_hovered(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y);
int is_slider_clicked(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y);
float sliderDrag_return(float left_x, float right_x, float click_x);

//grid related
int grid_find_i(float start_pos_y, int max_i, float grid_height, float point_y);
int grid_find_j(float start_pos_x, int max_j ,float grid_width, float point_x);
int on_grid(float grid_center_x, float grid_center_y, float grid_width, float grid_height, float point_x, float point_y);

int load_level(char const* level_name, Entity* collidables, int collisionLayer[][MAXGRID_J], int grid_with_collision[], CP_Vector* grid_sprite);
int find_surrounding_tiles(float ex, float ey, int layer[][MAXGRID_J], int* final_array);


//math
void lerp_update(float* lerp, int amount, CP_BOOL increment);
float math_absolute(float num);
float math_ease_out_elastic(float x);
float easeInExpo(float x);
float math_ease_in_out_cubic(float x);
float degree2radian(float degree);
CP_Vector math_rotation_matrix(int x, int y, float angle);
CP_Vector math_cubic_bezier(float t, CP_Vector p0, CP_Vector p1, CP_Vector p2, CP_Vector p3);

void alpha_update(int* alpha, CP_BOOL alpha_up, int speed_in, int speed_out);

int load_scoreboard(Leaderboard* leaderboard);
int save_scoreboard(Leaderboard* leaderboard, int count
	, char const* name, float curTime, int curScore);
#endif // !UTIL_HEADER
