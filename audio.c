#include "cprocessing.h"
#include <math.h>
#include "audio.h"
/*CP_SOUND_GROUP_1 - Music
* CP_SOUND_GROUP_2 - SFX
* CP_SOUND_GROUP_3 - Ambience

*/

CP_Sound g_SFX[10];
CP_Sound g_music;
float lerping;

AudioSetting g_au;


void load_music() {
	g_music = CP_Sound_Load("Assets/distill.wav");
}

void load_sfx() {
	g_SFX[0] = CP_Sound_Load("Assets/sfx/bat_swing.wav");
	g_SFX[1] = CP_Sound_Load("Assets/sfx/bat_hit.wav");
	g_SFX[2] = CP_Sound_Load("Assets/sfx/body_hit.wav");
}

void audio_init() {
	load_music();
	load_sfx();
	g_au.music.volume = 0.1f;
	g_au.music.pitch = 1.0f;
	g_au.music.looping = TRUE;
	g_au.music.group = CP_SOUND_GROUP_1;

	g_au.sfx.volume = 0.3f;
	g_au.sfx.pitch = 1.0f;
	g_au.sfx.looping = FALSE;
	g_au.sfx.group = CP_SOUND_GROUP_2;

	g_au.ambience.volume = 0.5f;
	g_au.ambience.pitch = 1.0f;
	g_au.ambience.looping = TRUE;
	g_au.ambience.group = CP_SOUND_GROUP_3;

	lerping = 1.0f;
}





void music_play() {
	CP_Sound_PlayAdvanced(g_music, g_au.music.volume, g_au.music.pitch, g_au.music.looping, g_au.music.group);
}

void sound_play(int index) {
	CP_Sound_PlayAdvanced(g_SFX[index], g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, g_au.sfx.group);
}

void audio_free() {
	CP_Sound_Free(g_music);
}

void music_exit() {
	lerping -= (1 - lerping) * (1 - exp(-CP_System_GetDt() * 7));
	if (lerping < 0) {
		lerping = 0;
	}
	float current_volume = CP_Math_LerpFloat(0, g_au.music.volume, lerping);
	CP_Sound_SetGroupVolume(g_au.music.group, current_volume);
	
	if (lerping == 0) {
		audio_free();
	}
}

void audio_update() {
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_1, g_au.music.volume);
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_2, g_au.sfx.volume);
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_3, g_au.ambience.volume);
}
