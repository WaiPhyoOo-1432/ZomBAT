//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu

#include "cprocessing.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "audio.h"
/*CP_SOUND_GROUP_1 - Music
* CP_SOUND_GROUP_2 - SFX
* CP_SOUND_GROUP_3 - Ambience
* CP_SOUND_GROUP_4 - SPECIAL

*/

#define SFX_COUNT 3
#define AMBIENCE_COUNT 1

SoundObject g_SFX[25];
SoundObject g_music[10];
SoundObject g_ambience[10];
SoundObject g_voice_over[12];
SoundObject g_zombie[10];
SoundObject g_narrator[13];
float lerping;

AudioSetting g_au;

SoundObject soundobject_init(const char* filepath) {
	SoundObject so;
	so.sound = CP_Sound_Load(filepath);
	so.playing = FALSE;
	return so;
}

void load_music() {
	g_music[0] = soundobject_init("Assets/music/distill.mp3");
	g_music[1] = soundobject_init("Assets/music/zombat.mp3");
	g_music[2] = soundobject_init("Assets/music/die.mp3");
}

void load_narrator() {

	///GAME OVER
	g_narrator[0] = soundobject_init("Assets/sfx/narrator/narrator_dialogue.mp3");
	g_narrator[1] = soundobject_init("Assets/sfx/narrator/narrator_dialogue4.mp3");
	g_narrator[2] = soundobject_init("Assets/sfx/narrator/narrator_dialogue11.mp3");

	//STARTUP CHECK
	g_narrator[3] = soundobject_init("Assets/sfx/narrator/narrator_dialogue1.mp3");
	g_narrator[4] = soundobject_init("Assets/sfx/narrator/narrator_dialogue3.mp3");
	g_narrator[5] = soundobject_init("Assets/sfx/narrator/narrator_dialogue5.mp3");
	g_narrator[6] = soundobject_init("Assets/sfx/narrator/narrator_dialogue9.mp3");

	//RETURN CHECK
	g_narrator[7] = soundobject_init("Assets/sfx/narrator/narrator_dialogue6.mp3");
	g_narrator[8] = soundobject_init("Assets/sfx/narrator/narrator_dialogue7.mp3");
	g_narrator[9] = soundobject_init("Assets/sfx/narrator/narrator_dialogue8.mp3");
	g_narrator[10] = soundobject_init("Assets/sfx/narrator/narrator_dialogue10.mp3");

	g_narrator[11] = soundobject_init("Assets/sfx/narrator/narrator_dialogue2.mp3");
}

void load_vo() {
	//player hurt
	g_voice_over[0] = soundobject_init("Assets/sfx/player_hurt.mp3");
	g_voice_over[1] = soundobject_init("Assets/sfx/player_hurt1.mp3");
	g_voice_over[2] = soundobject_init("Assets/sfx/player_hurt2.mp3");
	//player attack
	g_voice_over[3] = soundobject_init("Assets/sfx/player_attack.mp3");
	g_voice_over[4] = soundobject_init("Assets/sfx/player_attack1.mp3");
	g_voice_over[5] = soundobject_init("Assets/sfx/player_attack2.mp3");
	g_voice_over[6] = soundobject_init("Assets/sfx/player_attack3.mp3");
	g_voice_over[7] = soundobject_init("Assets/sfx/player_attack4.mp3");
	g_voice_over[8] = soundobject_init("Assets/sfx/player_attack5.mp3");


	g_voice_over[9] = soundobject_init("Assets/sfx/frenzy.mp3");
	g_voice_over[10] = soundobject_init("Assets/sfx/frenzy1.mp3");
	g_voice_over[11] = soundobject_init("Assets/sfx/frenzy2.mp3");


}
void load_zombie() {
	
}

void load_sfx() {
	g_SFX[0] = soundobject_init("Assets/sfx/bat_swing.mp3");
	g_SFX[1] = soundobject_init("Assets/sfx/bat_hit.mp3");
	g_SFX[2] = soundobject_init("Assets/sfx/body_hit2.mp3");
	g_SFX[3] = soundobject_init("Assets/sfx/select.mp3");
	g_SFX[4] = soundobject_init("Assets/sfx/click.mp3");
	g_SFX[5] = soundobject_init("Assets/sfx/body_hit.mp3");
	g_SFX[6] = soundobject_init("Assets/sfx/body_hit3.mp3");
	g_SFX[7] = soundobject_init("Assets/sfx/body_hit4.mp3");


	g_SFX[8] = soundobject_init("Assets/sfx/zombie_attack.mp3");
	g_SFX[9] = soundobject_init("Assets/sfx/zombie_attack1.mp3");

	g_SFX[10] = soundobject_init("Assets/sfx/player_collect.mp3");
	g_SFX[11] = soundobject_init("Assets/sfx/player_collect1.mp3");

	g_SFX[12] = soundobject_init("Assets/sfx/player_ability1.mp3");
	g_SFX[13] = soundobject_init("Assets/sfx/player_ability2.mp3");
	g_SFX[14] = soundobject_init("Assets/sfx/player_ability3.mp3");
	g_SFX[15] = soundobject_init("Assets/sfx/player_dash.mp3");
	g_SFX[16] = soundobject_init("Assets/sfx/player_charge.mp3");
	g_SFX[17] = soundobject_init("Assets/sfx/player_charge1.mp3");


	g_SFX[18] = soundobject_init("Assets/sfx/chest.mp3");
	g_SFX[19] = soundobject_init("Assets/sfx/consumable.mp3");

}

void load_amb() {
	g_ambience[0] = soundobject_init("Assets/sfx/rain.mp3");
	g_ambience[1] = soundobject_init("Assets/sfx/thunder.mp3");
	g_ambience[2] = soundobject_init("Assets/sfx/thunder1.mp3");
}

void audio_init() {
	load_amb();
	load_music();
	load_sfx();
	load_vo();
	load_zombie();
	load_narrator();
	int load_setting_success = load_audio_setting();
	if (load_setting_success == -1) {
		g_au.music.volume = 0.2f;
		g_au.music.pitch = 1.0f;
		g_au.music.looping = TRUE;
		g_au.music.group = CP_SOUND_GROUP_1;

		g_au.sfx.volume = 0.3f;
		g_au.sfx.pitch = 1.0f;
		g_au.sfx.looping = FALSE;
		g_au.sfx.group = CP_SOUND_GROUP_2;

		g_au.ambience.volume = 0.2f;
		g_au.ambience.pitch = 1.0f;
		g_au.ambience.looping = TRUE;
		g_au.ambience.group = CP_SOUND_GROUP_3;
	}
	lerping = 1.0f;
}




void music_play(int index) {
	if (g_music[index].playing == FALSE) {
		g_music[index].playing = TRUE;
		CP_Sound_PlayAdvanced(g_music[index].sound, g_au.music.volume, g_au.music.pitch, g_au.music.looping, g_au.music.group);

	}
}

void music_reset(int index) {
	g_music[index].playing = FALSE;
}

void sound_play_spam(int index) {
	float random = CP_Random_RangeFloat(0.8f, 1.2f);
	CP_Sound_PlayAdvanced(g_SFX[index].sound, g_au.sfx.volume, random, g_au.sfx.looping, g_au.sfx.group);
}

void special_play(int index) {
	if (g_SFX[index].playing == FALSE) {
		g_SFX[index].playing = TRUE;
		CP_Sound_PlayAdvanced(g_SFX[index].sound, g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, CP_SOUND_GROUP_4);
	}
}

void vo_play_spam(int index) {
	CP_Sound_PlayAdvanced(g_voice_over[index].sound, g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, g_au.sfx.group);
}

void narrator_play_spam(int index) {
	if (CP_Random_RangeInt(0, 200) == 200) {
		CP_Sound_PlayAdvanced(g_narrator[index].sound, g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, g_au.sfx.group);
	}
}

void vo_play(int index) {
	if (g_voice_over[index].playing == FALSE) {
		g_voice_over[index].playing = TRUE;
		CP_Sound_PlayAdvanced(g_voice_over[index].sound, g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, g_au.sfx.group);
	}
}

void vo_reset(int index) {
	g_voice_over[index].playing = FALSE;
}


void sound_play(int index) {
	if (g_SFX[index].playing == FALSE) {
		g_SFX[index].playing = TRUE;
		CP_Sound_PlayAdvanced(g_SFX[index].sound, g_au.sfx.volume, g_au.sfx.pitch, g_au.sfx.looping, g_au.sfx.group);
	}
}

void ambience_play(int index, CP_BOOL looping) {
	if (g_ambience[index].playing == FALSE) {
		g_ambience[index].playing = TRUE;
		CP_Sound_PlayAdvanced(g_ambience[index].sound, g_au.ambience.volume, g_au.ambience.pitch + CP_Random_RangeFloat(-0.5, 0.5), looping, g_au.ambience.group);
	}
}

void ambience_reset(int index) {
	g_ambience[index].playing = FALSE;
}

void sound_reset(int index) {
	g_SFX[index].playing = FALSE;
}



void music_free(int index) {
	CP_Sound_Free(g_music[index].sound);
}

void sound_free() {
	for (int i = 0; i < SFX_COUNT; i++) {
		CP_Sound_Free(g_SFX[i].sound);
	}
}

void ambience_free() {
	for (int i = 0; i < AMBIENCE_COUNT; i++) {
		CP_Sound_Free(g_ambience[i].sound);
	}
}


void music_exit(int index, float _lerping) {
	
	float current_volume = CP_Math_LerpFloat(0, g_au.music.volume, (1 - _lerping));
	CP_Sound_SetGroupVolume(g_au.music.group, current_volume);
	if (_lerping == 1) {
		music_free(index);
	}
}

void audio_update() {
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_1, g_au.music.volume);
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_2, g_au.sfx.volume);
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_3, g_au.ambience.volume);
}

int save_audio_setting() {
	FILE* config_file = NULL;
	fopen_s(&config_file, "Assets/config.txt", "w");
	if (config_file == NULL) {
		return -1;
	}
	fprintf_s(config_file, "Music\n");
	fprintf_s(config_file, "%.2f,%.2f,%i,%i", g_au.music.volume, g_au.music.pitch, g_au.music.looping, g_au.music.group);

	fprintf_s(config_file, "\nSFX\n");
	fprintf_s(config_file, "%.2f,%.2f,%i,%i", g_au.sfx.volume,g_au.sfx.pitch,g_au.sfx.looping,g_au.sfx.group);

	fprintf_s(config_file, "\nAmbience\n");
	fprintf_s(config_file, "%.2f,%.2f,%i,%i", g_au.ambience.volume, g_au.ambience.pitch, g_au.ambience.looping, g_au.ambience.group);
	
	fclose(config_file);
	return 1;
}

int load_audio_setting() {
	FILE* config_file = NULL;
	fopen_s(&config_file, "Assets/config.txt", "r");
	if (config_file == NULL) {
		return -1;
	}
	char current_line[17];
	while (fgets(current_line, sizeof(current_line), config_file)) {

		//checks if the label is substring of the current line read from file
		if (strstr(current_line, "Music")) {
			fscanf_s(config_file, "%f,%f,%i,%i", &g_au.music.volume, &g_au.music.pitch, &g_au.music.looping, &g_au.music.group);
		}
		if (strstr(current_line, "SFX")) {
			fscanf_s(config_file, "%f,%f,%i,%i", &g_au.sfx.volume, &g_au.sfx.pitch, &g_au.sfx.looping, &g_au.sfx.group);
		}
		if (strstr(current_line, "Ambience")) {
			fscanf_s(config_file, "%f,%f,%i,%i", &g_au.ambience.volume, &g_au.ambience.pitch, &g_au.ambience.looping, &g_au.ambience.group);
		}
	}
	fclose(config_file);
	return 1;
}