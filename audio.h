#ifndef AUDIO_HEADER

#define AUDIO_HEADER
#include "cprocessing.h"

typedef struct SoundSetting {
	float volume;
	float pitch;
	CP_BOOL looping;
	CP_SOUND_GROUP group;
} SoundSetting;

typedef struct AudioSetting {
	struct SoundSetting sfx;
	struct SoundSetting ambience;
	struct SoundSetting music;
}AudioSetting;

extern AudioSetting g_au;

void sound_play(int index);

void music_exit();
void music_play();

void audio_init();
void audio_update();
void audio_free();

#endif // !AUDIO_HEADER
