#include "cprocessing.h"
#include "World.h"
#include "math.h"

CP_Vector offset;

void camera_init() {
	offset.x = 1;
	offset.y = 1;
}

//change offset base on the player position to keep player center
void camera_update(float px, float py) {
	CP_Vector screen_center = CP_Vector_Set(CP_System_GetWindowWidth()/2, CP_System_GetWindowHeight()/2);
		offset.x = screen_center.x - px;
		offset.y = screen_center.y - py;
}

void camera_shake() {
	float x = CP_Random_Gaussian();
}