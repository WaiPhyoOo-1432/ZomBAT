#include "cprocessing.h"
#include "timer.h"
#include "anim.h"

AnimPlayer animPlayer_init(float frame_duration, int last_frame, CP_BOOL looping) {
	AnimPlayer animation;
	animation.duration = frame_duration;
	animation.current_frame = 0;
	animation.last_frame = last_frame;
	animation.looping = looping;
	timer_init(0, frame_duration);
	return animation;
}

void animPlayer_reset(AnimPlayer* anim) {
	anim->current_frame = 0;
	timer_reset(&anim->timer);
}

void animPlayer_update(AnimPlayer* anim) {
	if (anim->current_frame == anim->last_frame && anim->looping == TRUE) {
		animPlayer_reset(anim);
	}
	if (!timer_update(&anim->timer)) {
		timer_reset(&anim->timer);
		anim->current_frame += 1;
	}
}

