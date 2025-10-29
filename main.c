#include "cprocessing.h"
#include "world.h"
#include "menu.h"
#include "audio.h"


int main(void)
{
	CP_System_SetWindowSize(1600, 900);
	CP_Engine_SetNextGameState(menu_start, menu_update, menu_exit);
	CP_Engine_Run(0);
	return 0;
}
