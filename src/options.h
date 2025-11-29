//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#ifndef OPTIONS_HEADER
#define OPTIONS_HEADER

#include "cprocessing.h"
#include "timer.h"

typedef struct UIBar {
	CP_Vector position;
	CP_Vector scale;
	CP_Color color;
}UIBar;

typedef struct Slider {
	float max;
	float current;
	UIBar max_bar;
	UIBar current_bar;
	Timer timer;

}Slider;


void options_init();
void options_update();

#endif // !OPTIONS_HEADER
