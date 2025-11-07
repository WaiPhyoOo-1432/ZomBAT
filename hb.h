#pragma once
#ifndef HB_HEADER
#define HB_HEADER

#include "util.h"
#include "cprocessing.h"
#include "Entity.h"

//==========================================================Hitbox===============================================================================
enum HitboxState { STARTUP, ACTIVE, RECOVERY };

typedef struct HitBox {
	struct Entity body;
	int is_active, is_static;
	float force;
	float damage; //Added dmg to struct- Zejin
	int color;
	enum HitboxState state;
	float total_time, startup_time, active_time, recovery_time, current_time;
	CP_Vector attacker_body_previous_pos, previous_pos;
	float attack_range;
};

struct HitBox hitbox_create();
void hitbox_initialize(struct HitBox* targetHiB, struct Entity* attackerBod, CP_Vector area, float startuptime, float activetime, float recoverytime,float force);
void static_hitbox_initialize(struct HitBox* targetHiB, struct Entity* attackerBod,float force);
void hitbox_update(struct HitBox* targetHiB, struct Entity* attackerBod);
void hitbox_destroy(struct HitBox* targetHiB, struct Entity* attackerBod);

//===============================================================================================================================================

//==========================================================Hurtbox==============================================================================
enum HurtboxState { UNINITIALIZED, HUB_IDLE , INVULNERABLE };

typedef struct HurtBox {
	float initial_maxHP, maxHP, curHP;
	struct Entity body;
	int is_active, can_be_hit;
	int color;
	enum HurtboxState state;
	float invul_time, time_since_hit;
	enum HurtboxShape shape;
};

struct HurtBox hurtbox_create();
void circle_hurtbox_initialize(struct HurtBox* targetHuB, CP_Vector pos, float diameter, float maxHP, float invulTime);
void rectangle_hurtbox_initialize(struct HurtBox* targetHuB, CP_Vector pos, CP_Vector area, float maxHP, float invulTime);

void hurtbox_update(struct HurtBox* targetHuB,CP_Vector newPos);
void is_Hit_HUB(struct HurtBox* targetHuB,struct Entity* victimBody, struct HitBox* attack);
void hurtbox_destroy(struct HurtBox* targetHuB);
#endif // !HB_HEADER
