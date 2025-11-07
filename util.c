#include "util.h"
#include "cprocessing.h"

float absolute_return(float num) {
	return (num < 0) ? -num : num;
}

int point2circle_intersect(float pointX, float pointY, float circleX, float circleY, float diameter) {
	float radius = diameter * 0.5f;
	float dx = pointX - circleX;
	float dy = pointY - circleY;
	float distanceSquared = (dx*dx+dy*dy);

	if (distanceSquared < radius * radius)
	{
		return 1;
	}
	else {
		return 0; 
	}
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

	if (r1_minX < r2_maxX && r1_maxX > r2_minX &&
		r1_minY < r2_maxY && r1_maxY > r2_minY)
	{
		return 1;
	}
	else return 0;
}

int circle2circle_intersect(float c1X, float c1Y, float c1D, float c2X, float c2Y, float c2D) {
	float r1 = c1D * 0.5f;
	float r2 = c2D * 0.5f;
	float radii = r1 + r2;

	float dx = c1X - c2X;
	float dy = c1Y - c2Y;
	float distanceSquared = dx * dx + dy * dy;

	if (distanceSquared < radii * radii) return 1;
	else return 0;
}

int rect2circle_intersect(float rX, float rY, float rW, float rH, float cX, float cY, float cD) {
	float minX = rX - rW * 0.5f;
	float maxX = rX + rW * 0.5f;

	float minY = rY - rH * 0.5f;
	float maxY = rY + rH * 0.5f;

	float nearestX = CP_Math_ClampFloat(cX, minX, maxX);
	float nearestY = CP_Math_ClampFloat(cY, minY, maxY);

	//if nearest point intersect with circle then it is intersecting.
	if (point2circle_intersect(nearestX, nearestY, cX, cY, cD)) return 1;
	else return 0;
}

int is_area_clicked(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y)
{
	return ((click_x >= area_center_x - area_width / 2 && click_x <= area_center_x + area_width / 2) &&
		(click_y >= area_center_y - area_height / 2 && click_y <= area_center_y + area_height / 2))
		? 1 : 0;
}

int is_slider_clicked(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y) {
	if (click_x <= right_x && click_x >= left_x && click_y <= right_y && click_y >= left_y) {
		return 1;
	}
	else {
		return 0;
	}
}

float sliderDrag_return(float left_x, float left_y, float right_x, float right_y, float click_x, float click_y)
{
		return (click_x - left_x) / (right_x - left_x);
}
int grid_find_i(float start_pos_y, int max_i, float grid_height, float point_y) {
	return CP_Math_ClampInt((int)((point_y - start_pos_y) / grid_height),0,max_i - 1);
}
int grid_find_j(float start_pos_x, int max_j, float grid_width, float point_x) {
	return CP_Math_ClampInt((int)((point_x - start_pos_x) / grid_width),0,max_j - 1);
}
int on_grid(float grid_center_x, float grid_center_y, float grid_start_x, float grid_start_y, float grid_width, float grid_height , float point_x, float point_y) {
	return is_area_clicked(grid_center_x + grid_start_x, grid_center_y + grid_start_y, grid_width, grid_height, point_x, point_y);
}
