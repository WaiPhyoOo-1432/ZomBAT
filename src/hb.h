//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu

#ifndef HB_HEADER
#define HB_HEADER

#include "util.h"
#include "cprocessing.h"
#include "Entity.h"

//==========================================================Hitbox===============================================================================
enum HitboxState { STARTUP, ACTIVE, RECOVERY };
typedef enum HitboxType { HT_STATIC , HT_LA, HT_HA, HT_CA }HitboxType;

typedef struct HitBox {
	Entity body;
	int is_active, is_static;
	float force;
	float damage; //Added dmg to struct- Zejin
	int color;
	enum HitboxState state;
	HitboxType type;
	float total_time, startup_time, active_time, recovery_time, current_time;
	CP_Vector attacker_body_previous_pos, previous_pos;
	float attack_range;
}HitBox;

HitBox hitbox_create();
void hitbox_initialize(HitBox* targetHiB, Entity* attackerBod, CP_Vector area, float startuptime, float activetime, float recoverytime,float force, HitboxType type);
void static_hitbox_initialize(HitBox* targetHiB, Entity* attackerBod,float force, HitboxType type);
void hitbox_update(HitBox* targetHiB, Entity* attackerBod, float degree_offset, float range_offset);
void hitbox_destroy(HitBox* targetHiB, Entity* attackerBod);

//===============================================================================================================================================

//==========================================================Hurtbox==============================================================================
enum HurtboxState { UNINITIALIZED, HUB_IDLE , INVULNERABLE };

typedef struct HurtBox {
	float initial_maxHP, maxHP, curHP;
	Entity body;
	int is_active, can_be_hit;
	int color;
	enum HurtboxState state;
	float invul_time, time_since_hit;
	enum HurtboxShape shape;
}HurtBox;

HurtBox hurtbox_create();
void circle_hurtbox_initialize(HurtBox* targetHuB, CP_Vector pos, float diameter, float maxHP, float invulTime);
void rectangle_hurtbox_initialize(HurtBox* targetHuB, CP_Vector pos, CP_Vector area, float maxHP, float invulTime);

void hurtbox_update(HurtBox* targetHuB,CP_Vector newPos);
void is_Hit_HUB(HurtBox* targetHuB, HitBox* attack);
void hurtbox_destroy(HurtBox* targetHuB);
#endif // !HB_HEADER
