//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#include "cprocessing.h"
#include "World.h"
#include "math.h"
#include "timer.h"
#include "global.h"
#include "stdlib.h"

//CP_Vector g_offset;
//Timer g_shake_timer;

typedef struct Effect {
	CP_BOOL play;
	Timer duration;
	CP_BOOL looping;
}Effect;


void camera_init() {
	g_shake_timer = timer_init(0.2f, 0.2f);
	g_offset.x = 1.0f;
	g_offset.y = 1.0f;
}


void camera_shake(float magnitude) {
	CP_Vector random = CP_Vector_Set(CP_Random_RangeFloat(-1.0, 1.0), CP_Random_RangeFloat(-1.0, 1.0));
	if (timer_update(&g_shake_timer)) {
		g_offset.x += random.x * magnitude ;
		g_offset.y += random.y * magnitude ;
	}
}

//change offset base on the player position to keep player center
void camera_update(float px, float py, float max_x, float max_y) {
	CP_Vector screen_center = CP_Vector_Set((float)CP_System_GetWindowWidth() * 0.5f, (float)CP_System_GetWindowHeight() * 0.5f);
		g_offset.x = CP_Math_ClampFloat(screen_center.x - px, -max_x + screen_center.x * 2.0f,0.0f);
		g_offset.y = CP_Math_ClampFloat( screen_center.y - py, -max_y + screen_center.y*2.0f,0.0f);
		camera_shake(10.0f);
}




