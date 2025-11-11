#pragma once
#ifndef CAMERA_HEADER
#define CAMERA_HEADER

#include "cprocessing.h"
#include "timer.h"

void camera_init();
void camera_update(float px, float py, float max_x, float max_y);
void camera_shake(float magnitude);

#endif // !CAMERA_HEADER
