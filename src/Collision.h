//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu


#ifndef COLLISION_HEADER
#define COLLISION_HEADER

#include "util.h"
#include "Entity.h"
#include "Enemy.h"
#include "hb.h"

//tyoes of collision checks
int entity_collision_check(Entity* entity1, Entity* entity2,int dynamic_col);
int enemy_collision_check(Enemy* enemy1, Enemy* enemy2, int dynamic_col);
int HB_collision_check(HitBox* hib, Entity* victimBody, HurtBox* hub, int scenario);

//collision resolutions
int CTC_collision_resolve(Entity* entity1,Entity* entity2, int dynamic_col);
int CTR_collision_resolve(Entity* entity1, Entity* entity2, int dynamic_col);
#endif // !COLLISION_HEADER
