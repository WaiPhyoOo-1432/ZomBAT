//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu


#include "cprocessing.h"
#include "timer.h"
#include "anim.h"

AnimationPlayer animation_init(float frame_duration, int last_frame, CP_BOOL looping) {
	AnimationPlayer animation;
	animation.duration = frame_duration;
	animation.current_frame = 0;
	animation.last_frame = last_frame;
	animation.looping = looping;
	animation.animation_lerp = 0;
	animation.timer = timer_init(frame_duration, frame_duration);
	animation.start = FALSE;
	return animation;
}

void animation_play(AnimationPlayer* anim) {
	if (anim->start == FALSE) {
		anim->current_frame = 0;
		timer_reset(&anim->timer);
		anim->start = TRUE;
	}
}

void animation_update(AnimationPlayer* anim) {
	if (anim->looping == TRUE && anim->current_frame == anim->last_frame) {
		anim->animation_lerp = 0;
		animation_play(anim);
	}
	if (!timer_update(&anim->timer)) {//timer++
		anim->current_frame += 1;
		anim->start = FALSE;
	}
}


