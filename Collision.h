#pragma once
#ifndef COLLISION_HEADER
#define COLLISION_HEADER

#include "util.h"
#include "Entity.h"
#include "hb.h"
#include <math.h>

int entity_collision_check(struct Entity* entity1, struct Entity* entity2);
int HB_collision_check(struct HitBox* hib, struct Entity* victimBody, struct HurtBox* hub, int scenario);
int CTC_collision_resolve(struct Entity* entity1,struct Entity* entity2);

#endif // !COLLISION_HEADER
