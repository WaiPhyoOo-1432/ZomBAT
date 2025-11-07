#include "cprocessing.h"
#include "timer.h"

typedef struct AnimPlayer {
	Timer timer;
	float duration;
	int current_frame;
	int last_frame;
	CP_BOOL looping;
}AnimPlayer;

AnimPlayer animPlayer_init(float frame_duration, int last_frame, CP_BOOL looping);

void animPlayer_reset(AnimPlayer* anim);

void animPlayer_update(AnimPlayer* anim);