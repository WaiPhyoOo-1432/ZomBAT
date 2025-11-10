#pragma once
#ifndef ENEMY_HEADER
#define ENEMY_HEADER

#include "Entity.h"
#include "hb.h"
#include "cprocessing.h"
#include "timer.h"
#include "tilemap.h"

extern int g_ai_status;

typedef enum EnemyState{ E_NORMAL, E_COLLIDED };

//AI Logic prototypes (Zejin)
void enemy_chase_vel(struct Enemy* e, CP_Vector target, float accel_per_sec, float arrive_radius, float dt);
int is_in_range(CP_Vector player1, float radius1, CP_Vector player2, float radius2);
void enemy_stun_on_collision(struct Enemy* a, struct Enemy* b);

typedef struct Enemy {
	int is_alive;
	int ai_status;
	int invul_time;
	int is_collided;
	float collided_timer;
	enum EnemyState enemy_state;
	struct Entity body;
	struct HitBox hit_box;
	struct HurtBox hurt_box;
	struct Sprite sprite;

	//AI Logic (Zejin)
	int   alerted;           // 0 = blind, 1 = has target (chasing)
	float detect_radius;     // start chasing if within this
	float lose_radius;       // stop chasing only if beyond this (must be > detect)

	//stun logic (Zejin)
	float last_HP;        // already in your code
};

void enemy_init(struct Enemy* enemy, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease, float drag, float maxHP);
int enemy_update(struct Enemy* enemy);
void enemy_render(struct Enemy* enemy);
void enemy_destroy(struct Enemy* enemy);

#endif // !ENEMY_HEADER