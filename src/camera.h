//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#include "cprocessing.h"
#include "timer.h"



#ifndef CAMERA_H
#define CAMERA_H

void camera_init();
void camera_update(float px, float py, float max_x, float max_y);
void camera_shake(float magnitude);

#endif // !CAMERA_H

