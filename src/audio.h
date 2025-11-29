//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu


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

typedef struct SoundObject {
	CP_Sound sound;
	CP_BOOL playing;
}SoundObject;

extern AudioSetting g_au;


void ambience_play(int index, CP_BOOL looping);
void ambience_reset(int index);

void sound_play_spam(int index);
void sound_play(int index);
void special_play(int index);
void sound_reset(int index);

void vo_play_spam(int index);
void vo_play(int index);
void vo_reset(int index);

void narrator_play_spam(int index);

void music_exit(int index, float lerping);
void music_play(int index);
void music_reset(int index);

void audio_init();
void audio_update();
void music_free(int index);

int save_audio_setting();
int load_audio_setting();
#endif // !AUDIO_HEADER
