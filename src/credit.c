//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#include "cprocessing.h"
#include "Global.h"
#include "ui.h"
#include "menu.h"
#include "timer.h"
#include "util.h"
#include "tilemap.h"

Button returning_menu_button;
CP_Vector window_size;
Timer scene_transition_timer;
int scene_index;

int credit_alpha;
CP_BOOL credit_alpha_flag;


void credit_init(void) {
	window_size = CP_Vector_Set((float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
	g_alpha_flag = TRUE;
	g_exit_timer = 0;

	credit_alpha_flag = TRUE;
	
	credit_alpha = 0;

	scene_index = 0;


	scene_transition_timer = timer_init(0.0f, 5.0f);
	button_init(&returning_menu_button, CP_Vector_Set(window_size.x / 6, window_size.y / 2 + 300), CP_Vector_Set(window_size.x / 8, window_size.y / 10));

}
void credit_return(void) {
	g_exit_timer = 0;
	g_credits_menu = FALSE;
	g_alpha = 0;
	g_alpha_flag = TRUE;
	credit_alpha_flag = FALSE;
}

void credit_update(void) {
	timer_update(&returning_menu_button.timer);
	alpha_update(&credit_alpha, credit_alpha_flag, 5,5);
	if (!timer_update(&scene_transition_timer)) {
		credit_alpha_flag = FALSE;
		if (credit_alpha == 0) {
			scene_index++;
			credit_alpha_flag = TRUE;
			timer_reset(&scene_transition_timer);
		}
	}

	rect_button_draw(&returning_menu_button, g_mouse_position, credit_return, "RETURN", g_alpha, TRUE);
	if (CP_Input_KeyTriggered(KEY_ESCAPE) || CP_Input_KeyTriggered(KEY_SPACE) || CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT)) {
		scene_index++;
		timer_reset(&scene_transition_timer);
	}

	//switch between scene
	switch (scene_index) {
	case 0:
		ui_draw_text(window_size.x/2, window_size.y/2 - 50, 200, "ZOMBAT", credit_alpha, TRUE);
		ui_draw_text(window_size.x/2, window_size.y/2 + 50, 100, "by ILChicken", credit_alpha, TRUE);
		break;
	case 1:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 220, 100, "Team Members:", credit_alpha, TRUE);

		ui_draw_text(window_size.x / 2, window_size.y / 2 - 90, 50, "Audio/Visual Programmer", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 40, 80, "Pham Minh Tuan", credit_alpha, TRUE);

		ui_draw_text(window_size.x / 2, window_size.y / 2 + 30, 50, "Physics/System Programmer ", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 80, 80, "Wai Pyoo Ooo", credit_alpha, TRUE);


		ui_draw_text(window_size.x / 2, window_size.y / 2 + 150, 50, "Level Designer/Game Mechanic Programmer", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 200, 80, "Zejin Kendreich Dayap Chen", credit_alpha, TRUE);
		break;
	case 2:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 120, 100, "Faculty and Advisors:", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 20, 70, "Prof. Gerald Wong Han Feng", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 50, 70, "Prof. Tommy Tan Chee Wei", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 120, 70, "Dr. Soroor Malekmohammadai Faradounbeh", credit_alpha, TRUE);
		break;
	case 3:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 100, 100, "Create at: ", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 200, 20, "All content (c) 2025 DigiPen Institute of Technology Singapore. All Rights Reserved", credit_alpha, FALSE);
		CP_Settings_ImageMode(CP_POSITION_CENTER);
		sprite_draw(g_logo, window_size.x / 2, window_size.y / 2 + 50, window_size.x / 3, window_size.y / 6, 0, 0, 1, 1, 1, FALSE, 0, credit_alpha);
		break;
	case 4:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 50, 80, "PRESIDENTS:", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 50, 100, "CLAUDE COMAIR", credit_alpha, TRUE);
		break;
	case 5:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 100, 60, "EXECUTIVES:", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 20, 80, "JASON CHU - SAMIR ABOU SAMRA - MICHELE COMAIR", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 50, 80, "ANGELA KUGLER - ERIK MOHRMANN", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 120, 80, "BENJAMIN ELLINGER - MELVIN GONSALVEZ", credit_alpha, TRUE);
		break;
	case 6:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 50, 100, "SFX/Music composed by:", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 50, 80, "PHAM MINH TUAN", credit_alpha, TRUE);
		break;
	case 7:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 220, 100, "Voice Acting:", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 90, 50, "Main Character", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 40, 80, "Zejin Kendreich Dayap Chen", credit_alpha, TRUE);

		ui_draw_text(window_size.x / 2, window_size.y / 2 + 30, 50, "Power up Voices:", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 80, 80, "Wai Pyoo Ooo", credit_alpha, TRUE);


		ui_draw_text(window_size.x / 2, window_size.y / 2 + 150, 50, "Narrator:", credit_alpha, FALSE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 200, 80, "Zejin Kendreich Dayap Chen", credit_alpha, TRUE);
		break;
	case 8:
		ui_draw_text(window_size.x / 2, window_size.y / 2, 100, "SPECIAL THANKS TO YOU", credit_alpha, TRUE);
		break;
	case 9:
		ui_draw_text(window_size.x / 2, window_size.y / 2 - 50, 100, "THANK YOU FOR PLAYING THE GAME", credit_alpha, TRUE);
		ui_draw_text(window_size.x / 2, window_size.y / 2 + 50, 50, "see you in the future!", credit_alpha, TRUE);
		break;
	case 10:
		scene_index = 0;
		credit_return();
		break;
	}
}
