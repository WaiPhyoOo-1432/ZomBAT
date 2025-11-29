//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu
//			 chen.z@digipen.edu

#ifndef WORLD_H
#define WORLD_H

#include "cprocessing.h"
#include "score.h"

extern Leaderboard leaderboard;

void world_init();
void world_update();
void world_exit();

//gameover
void trigger_gameover();
#endif // !WORLD_H