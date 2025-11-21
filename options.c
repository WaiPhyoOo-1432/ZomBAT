#include "cprocessing.h"
#include "menu.h"
#include "world.h"
#include "options.h"
#include "audio.h"
#include "util.h"
#include "Global.h"
#include "ui.h"

Button returning_menu_button;

Slider music_slider;
Slider sfx_slider;
Slider ambience_slider;

Slider slider_init(float current, float max, float position_x, float position_y, float width, float height) {
	Slider slider;
	slider.current = current;
	slider.max = max;

	slider.current_bar.position.x = position_x;
	slider.current_bar.position.y = position_y;
	slider.current_bar.scale.x = width * (current/max);
	slider.current_bar.scale.y = height;
	slider.current_bar.color = CP_Color_Create(255,255,255,255);

	slider.max_bar.position.x = position_x;
	slider.max_bar.position.y = position_y;
	slider.max_bar.scale.x = width;
	slider.max_bar.scale.y = height;
	slider.max_bar.color = CP_Color_Create(0,0,0,255);
	slider.timer = timer_init(1,1);
	return slider;
}

void slider_update(Slider* slider, SoundSetting* setting) {

	float right_x = slider->max_bar.position.x + 300 + slider->max_bar.scale.x;
	float right_y = slider->max_bar.position.y + slider->max_bar.scale.y;
	/*if (is_area_hovered(slider->max_bar.position.x + 300, slider->max_bar.position.y, slider->max_bar.scale.x, slider->max_bar.scale.y, CP_Input_GetMouseX(), CP_Input_GetMouseY())) {
		timer_reset(&slider->timer);
	}*/
	if (CP_Input_MouseDown(MOUSE_BUTTON_1)) {
		if (is_slider_clicked(slider->max_bar.position.x + 300, slider->max_bar.position.y, right_x, right_y, CP_Input_GetMouseX(), CP_Input_GetMouseY())) {
			slider->current = sliderDrag_return(slider->max_bar.position.x + 300, slider->max_bar.position.y, right_x, right_y, CP_Input_GetMouseX(), CP_Input_GetMouseY());
			slider->current_bar.scale.x = slider->max_bar.scale.x * (slider->current/slider->max);
			setting->volume = slider->current;
		}
	}
}


void slider_render(Slider* slider, SoundSetting* setting, const char* text, int alpha) {

	slider_update(slider, setting);

	int lerp = (int)CP_Math_LerpFloat(200.0f, 255.0f, (slider->timer.max_time - slider->timer.current_time) / slider->timer.max_time);

	slider->current_bar.color = CP_Color_Create(255, 255, 255, alpha);
	slider->max_bar.color = CP_Color_Create(0, 0, 0, alpha);

	
	CP_Font_Set(g_font);
	CP_Settings_TextSize(75);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_BOTTOM);
	//shadow drop
	CP_Settings_Fill(CP_Color_Create(0, 0, 25, alpha));
	CP_Font_DrawText(text, slider->current_bar.position.x + 5, slider->current_bar.position.y + 70);

	CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
	CP_Font_DrawText(text, slider->current_bar.position.x, slider->current_bar.position.y + 65);


	//full bar render
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha));
	CP_Graphics_DrawRectAdvanced(slider->max_bar.position.x + 300, slider->max_bar.position.y + 10, slider->max_bar.scale.x, slider->max_bar.scale.y, 0, 5);
	CP_Settings_Fill(slider->max_bar.color);
	CP_Graphics_DrawRectAdvanced(slider->max_bar.position.x + 300, slider->max_bar.position.y, slider->max_bar.scale.x, slider->max_bar.scale.y, 0, 5);



	//current bar
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(slider->current_bar.color);
	CP_Graphics_DrawRectAdvanced(slider->current_bar.position.x + 300, slider->current_bar.position.y, slider->current_bar.scale.x, slider->current_bar.scale.y, 0, 5);

}
void options_return(void) {
	g_exit_timer = 0;
	g_option_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;
	save_audio_setting();
}

void options_init(void) {
	CP_Vector window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	g_alpha_flag = TRUE;
	g_exit_timer = 0;

	float slider_width = 5 * window_size.x / 8;
	float slider_height = window_size.y / 20;
	float slider_origin_x = window_size.x / 6 - window_size.x / 12;
	float slider_origin_y = window_size.y / 6;

	
	music_slider = slider_init(g_au.music.volume, 1, slider_origin_x, slider_origin_y, slider_width, slider_height);
	sfx_slider = slider_init(g_au.sfx.volume, 1, slider_origin_x, slider_origin_y + 150, slider_width, slider_height);
	ambience_slider = slider_init(g_au.ambience.volume, 1, slider_origin_x, slider_origin_y + 300, slider_width, slider_height);

	button_init(&returning_menu_button, CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300), CP_Vector_Set(window_size.x / 6, window_size.y / 8));

	//set position, width and height for exit button
	/*returning.position = CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300);
	returning.scale = CP_Vector_Set(window_size.x / 6, window_size.y / 8);
	returning.lerp = 0;
	returning.exit_activation = FALSE;*/


}

void options_update(void) {
	timer_update(&returning_menu_button.timer);
	rect_button_draw(&returning_menu_button, g_mouse_position, options_return, "RETURN", g_alpha, TRUE);


	slider_render(&music_slider, &g_au.music , "Music", g_alpha);
	slider_render(&sfx_slider, &g_au.sfx , "SFX", g_alpha);
	slider_render(&ambience_slider, &g_au.ambience  ,"Ambience", g_alpha);

	audio_update();
}

