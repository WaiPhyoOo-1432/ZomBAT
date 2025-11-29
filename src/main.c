//AUTHOR:	 Wai Pyoo Ooo
//		 	 PHAM MINH TUAN
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 minhtuan.pham@digipen.edu
//			 chen.z@digipen.edu

#include "cprocessing.h"
#include "world.h"
#include "audio.h"
#include "logo.h"


int main(void)
{
	CP_System_SetWindowSize(1600, 900);
	CP_Engine_SetNextGameState((FunctionPtr)logo_init, (FunctionPtr)logo_update, (FunctionPtr)logo_exit);
	CP_Engine_Run(0);
	return 0;
}
