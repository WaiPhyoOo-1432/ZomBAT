#pragma once
#ifndef ENEMY_HEADER
#define ENEMY_HEADER

#include "Entity.h"
#include "hb.h"
#include "cprocessing.h"
#include "timer.h"

//AI Logic prototypes (Zejin)
void enemy_chase_vel(struct Enemy* e, CP_Vector target, float accel_per_sec, float arrive_radius, float dt);
int if_inRange(CP_Vector player1, float radius1, CP_Vector player2, float radius2);
void enemy_stun_on_collision(struct Enemy* a, struct Enemy* b);

typedef struct Enemy {
	int isAlive;
	int invulTime;
	struct Entity Bod;
	struct hitbox hitbox;
	struct hurtbox hurtbox;

	//AI Logic (Zejin)
	int   alerted;           // 0 = blind, 1 = has target (chasing)
	float detect_radius;     // start chasing if within this
	float lose_radius;       // stop chasing only if beyond this (must be > detect)

	//stun logic (Zejin)
	float lastHP;        // already in your code
	Timer ai_cd;
};

void initializeEnemy(struct Enemy* enemy, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease,float drag,float maxHP);
int updateEnemy(struct Enemy* enemy);
void renderEnemy(struct Enemy* enemy);
void destroyEnemy(struct Enemy* enemy);

#endif // !ENEMY_HEADER