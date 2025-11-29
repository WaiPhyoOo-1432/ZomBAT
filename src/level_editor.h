//AUTHOR:	 PHAM MINH TUAN
//			 Wai Pyoo Ooo
//EMAIL:	 minhtuan.pham@digipen.edu
//			 w.phyooo@digipen.edu

#ifndef LEVEL_EDITOR_HEADER
#define LEVEL_EDITOR_HEADER

#include "cprocessing.h"

typedef struct Grid {
	CP_Vector pos;
	float width, height;
	float total_width,total_height;
}Grid;


void level_editor_init();
void level_editor_update();
void level_editor_exit();

#endif // !LEVEL_EDITOR_HEADER