#pragma once
#ifndef ENEMY_HEADER
#define ENEMY_HEADER

#include "Entity.h"
#include "hb.h"
#include "cprocessing.h"
#include "timer.h"
#include "tilemap.h"
#include "ui.h"

extern int g_ai_status;

typedef enum EnemyState_TAG { E_NORMAL, E_COLLIDED } EnemyState;
typedef enum EnemyType_TAG{ ET_ZOMBIE, ET_RUNNER, ET_HEAVY }EnemyType;
//AI Logic prototypes (Zejin)
int is_in_range(CP_Vector player1, float radius1, CP_Vector player2, float radius2);

typedef struct{
	int id;	
	int is_alive;
	int ai_status;
	int invul_time;
	int is_collided;
	float collided_timer;
	int bump_scored;
	EnemyState enemy_state;
	EnemyType enemy_type;
	CP_Vector direction_faced;
	Entity body;
	HitBox hit_box;
	HurtBox hurt_box;
	Sprite sprite;
	HP_BAR hp_bar;

	//AI Logic
	int   alerted;           // 0 = blind, 1 = has target (chasing)
	float detect_radius;     // start chasing if within this
	float lose_radius;       // stop chasing only if beyond this (must be > detect)

	float steer_range;

	//stun logic (Zejin)
	float last_HP;        // already in your code
}Enemy;

void enemy_zombie_init(Enemy* enemy, CP_Vector pos,int id);
void enemy_runner_init(Enemy* enemy, CP_Vector pos,int id);
void enemy_heavy_init(Enemy* enemy, CP_Vector pos, int id);
void enemy_init(Enemy* enemy, int id, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease, float drag, float maxHP);
int enemy_update(Enemy* enemy,Enemy* enemyArray);
void enemy_render(Enemy* enemy);
void enemy_destroy(Enemy* enemy);

#endif // !ENEMY_HEADER