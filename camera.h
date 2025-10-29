#pragma once
#ifndef CAMERA_HEADER
#define CAMERA_HEADER

#include "cprocessing.h"
#include "timer.h"


extern CP_Vector g_offset;
extern Timer g_shake_timer;


void camera_init();
void camera_update(float px, float py);
void camera_shake(float magnitude);

#endif // !CAMERA_HEADER
