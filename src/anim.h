//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#ifndef ANIMATION_PLAYER_H
#define ANIMATION_PLAYER_H

#include "cprocessing.h"
#include "timer.h"
typedef struct Anim{
	Timer timer;
	float duration;
	int current_frame;
	int last_frame;
	float animation_lerp;
	CP_BOOL looping;
	CP_BOOL start;
}AnimationPlayer;

AnimationPlayer animation_init(float frame_duration, int last_frame, CP_BOOL looping);

void animation_play(AnimationPlayer* anim);

void animation_update(AnimationPlayer* anim);

#endif