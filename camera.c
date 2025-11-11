#include "cprocessing.h"
#include "World.h"
#include "math.h"
#include "timer.h"
#include "global.h"



typedef struct Effect {
	CP_BOOL play;
	Timer duration;
	CP_BOOL looping;
};


void camera_init() {
	g_shake_timer = timer_init(0.2, 0.2);
	g_camera_offset.x = 1;
	g_camera_offset.y = 1;
}

void camera_shake(float magnitude) {
	if (timer_update(&g_shake_timer)) {
		g_camera_offset.x += CP_Random_RangeFloat(-1.0, 1.0) * magnitude;
		g_camera_offset.y += CP_Random_RangeFloat(-1.0, 1.0) * magnitude;
	}
}

//change offset base on the player position to keep player center
void camera_update(float px, float py, float max_x, float max_y) {
	CP_Vector screen_center = CP_Vector_Set((float)CP_System_GetWindowWidth() * 0.5f, (float)CP_System_GetWindowHeight() * 0.5f);
	g_camera_offset.x = CP_Math_ClampFloat(screen_center.x - px, -max_x + screen_center.x*2, 0 );
	g_camera_offset.y = CP_Math_ClampFloat(screen_center.y - py, -max_y + screen_center.y*2, 0);
	camera_shake(10.0);
}




