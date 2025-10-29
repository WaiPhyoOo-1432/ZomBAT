#pragma once
#ifndef PLAYER_HEADER
#define PLAYER_HEADER

#include "entity.h"
#include "hb.h"
#include "cprocessing.h"

typedef struct Player {
	int is_alive;
	float invul_time;
	int can_attack;
	float attack_CD, curattack_CD;
	struct Entity player_body;
	struct HitBox hitbox;
	struct HurtBox hurtbox;

};

void player_init(struct Player* player, enum EntityShape shape, CP_Vector pos,float maxSpd,float speedincrease,float drag,float maxHP);
int player_update(struct Player* player);
void player_render(struct Player* player);
void player_destroy(struct Player* player);
void attack(struct Player* player);

//player moves
void heavy_attack(struct HitBox* AtkHitbox,struct Entity* attackerBod);
void light_attack(struct HitBox* AtkHitbox, struct Entity* attackerBod);

#endif // !PLAYER_HEADER
