#include "hb.h"
#include "cprocessing.h"
#include "camera.h"
#include "audio.h"
#include <math.h>

CP_BOOL trigger = FALSE;

struct HitBox hitbox_create() {
	struct HitBox newHitbox;
	newHitbox.is_active = 0;
	newHitbox.is_static = 0;
	newHitbox.attack_range = 75.0f;
	newHitbox.body.pos = CP_Vector_Zero();
	newHitbox.body.area = CP_Vector_Zero();
	newHitbox.startup_time = 0.0f;
	newHitbox.active_time = 0.0f;
	newHitbox.recovery_time = 0.0f;
	newHitbox.total_time = 0.0f;
	newHitbox.current_time = 0.0f;
	newHitbox.attacker_body_previous_pos = CP_Vector_Zero();
	newHitbox.color = white;

	newHitbox.damage = 1.0f; // base damage value - Zejin

	return newHitbox;
}
void hitbox_initialize(HitBox* targetHiB, Entity* attackerBod, CP_Vector area, float startuptime, float activetime, float recoverytime, float force,HitboxType type) {

	targetHiB->is_static = 0;
	targetHiB->force = force;
	targetHiB->startup_time = startuptime;
	targetHiB->active_time = activetime;
	targetHiB->recovery_time = recoverytime;
	targetHiB->total_time = startuptime + activetime + recoverytime;
	targetHiB->type = type;

	//attach the hitbox to attackerbody //determine new position
	float x = CP_Input_GetMouseX() - attackerBod->pos.x;
	float y = CP_Input_GetMouseY() - attackerBod->pos.y;
	CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(x, y));

	float X = attackerBod->pos.x + direction.x * (attackerBod->diameter * 0.5f + targetHiB->attack_range);
	float Y = attackerBod->pos.y + direction.y * (attackerBod->diameter * 0.5f + targetHiB->attack_range);

	targetHiB->body.pos = CP_Vector_Set(X, Y);
	targetHiB->body.area = area;
	targetHiB->body.shapeType = RECTANGLE;
	targetHiB->is_active = 1;
	targetHiB->state = STARTUP;

	targetHiB->previous_pos = CP_Vector_Set(X, Y);
	targetHiB->attacker_body_previous_pos = attackerBod->pos;
}

void static_hitbox_initialize(HitBox* targetHiB, Entity* attackerBod, float force, HitboxType type) {
	targetHiB->is_static = 1;
	targetHiB->state = ACTIVE;
	targetHiB->force = force;
	targetHiB->body.pos = attackerBod->pos;
	targetHiB->body.diameter = attackerBod->diameter - 10.0f;
	targetHiB->body.shapeType = CIRCLE;
	targetHiB->is_active = 1;
	targetHiB->type = type;
}

void hitbox_update(HitBox* targetHiB, Entity* attackerBod,float degree_offset, float range_offset) {
	//if not static do this
	if (targetHiB->is_active && !targetHiB->is_static) {

		/*float newPosX = attackerBod->pos.x - targetHiB->attackerBodyPreviousPos.x;
		float newPosY = attackerBod->pos.y - targetHiB->attackerBodyPreviousPos.y;

		targetHiB->body.pos = CP_Vector_Set(targetHiB->previousPos.x + newPosX, targetHiB->previousPos.y + newPosY);

		targetHiB->previousPos = targetHiB->body.pos;
		targetHiB->attackerBodyPreviousPos = attackerBod->pos;*/

		//attach the hitbox to attackerbody //determine new position
		
		float x = CP_Input_GetMouseX() - attackerBod->pos_on_screen.x;
		float y = CP_Input_GetMouseY() - attackerBod->pos_on_screen.y;
		float angle = atan2f(y,x) + degree2radian(degree_offset);
		
		float X = attackerBod->pos.x + cosf(angle) * (attackerBod->diameter * 0.5f + targetHiB->attack_range - range_offset);
		float Y = attackerBod->pos.y + sinf(angle) * (attackerBod->diameter * 0.5f + targetHiB->attack_range - range_offset);
		targetHiB->body.pos = CP_Vector_Set(X, Y);
		targetHiB->body.pos_on_screen = CP_Vector_Set(X + g_offset.x, Y + g_offset.y);

		if (targetHiB->state == STARTUP && targetHiB->current_time == 0 && trigger == FALSE) {
			trigger = TRUE;
			vo_play_spam(CP_Random_RangeInt(3, 8));

		}

		else if (targetHiB->state == STARTUP && targetHiB->current_time > targetHiB->startup_time) {
			targetHiB->state = ACTIVE;
			sound_play_spam(0);
		}
		else if (targetHiB->state == ACTIVE && targetHiB->current_time > targetHiB->startup_time + targetHiB->active_time) {
			targetHiB->state = RECOVERY;
			trigger = FALSE;
		}
		else;

		targetHiB->current_time += CP_System_GetDt();
		if (targetHiB->current_time >= targetHiB->total_time) { hitbox_destroy(targetHiB, attackerBod); }
	}
	//If static do this
	else if (targetHiB->is_active && targetHiB->is_static) {
		targetHiB->body.pos = attackerBod->pos;
	}

	// change color based on state
	if (targetHiB->state == STARTUP) {
		targetHiB->color = yellow;
	}
	if (targetHiB->state == ACTIVE) {
		targetHiB->color = red;
	}
	if (targetHiB->state == RECOVERY) {
		targetHiB->color = blue;
	}
}
void hitbox_destroy(HitBox* targetHiB, Entity* attackBod) {
	targetHiB->force = 0.0f;
	targetHiB->is_active = 0;
	targetHiB->is_static = 0;
	targetHiB->body.pos = CP_Vector_Zero();
	targetHiB->body.area = CP_Vector_Zero();
	targetHiB->previous_pos = CP_Vector_Zero();
	targetHiB->attacker_body_previous_pos = CP_Vector_Zero();
	targetHiB->body.diameter = 0.0f;
	targetHiB->startup_time = 0.0f;
	targetHiB->active_time = 0.0f;
	targetHiB->recovery_time = 0.0f;
	targetHiB->total_time = 0.0f;
	targetHiB->current_time = 0.0f;
	targetHiB->color = white;
	attackBod->state = IDLE;
}

//=====================================================

HurtBox hurtbox_create() {
	HurtBox newHurtbox;
	newHurtbox.is_active = 0;
	newHurtbox.can_be_hit = 0;
	newHurtbox.body.pos = CP_Vector_Zero();
	newHurtbox.body.area = CP_Vector_Zero();
	newHurtbox.body.diameter = 0.0f;
	newHurtbox.state = UNINITIALIZED;
	newHurtbox.invul_time = 0.0f;
	newHurtbox.time_since_hit = 0.0f;
	newHurtbox.color = white;

	return newHurtbox;
}
void circle_hurtbox_initialize(HurtBox* targetHuB, CP_Vector pos, float diameter, float maxHP, float invulTime) {
	targetHuB->is_active = 1;

	targetHuB->initial_maxHP = maxHP;
	targetHuB->maxHP = maxHP;
	targetHuB->curHP = maxHP;

	targetHuB->body.pos = pos;
	targetHuB->body.diameter = diameter;
	targetHuB->body.shapeType = CIRCLE;
	targetHuB->can_be_hit = 1;
	targetHuB->state = HUB_IDLE;
	targetHuB->invul_time = invulTime;
	targetHuB->time_since_hit = 0.0f;
}
void rectangle_hurtbox_initialize(HurtBox* targetHuB, CP_Vector pos, CP_Vector area, float maxHP, float invulTime) {
	targetHuB->is_active = 1;

	targetHuB->initial_maxHP = maxHP;
	targetHuB->maxHP = maxHP;
	targetHuB->curHP = maxHP;

	targetHuB->body.pos = pos;
	targetHuB->body.area = area;
	targetHuB->body.shapeType = RECTANGLE;
	targetHuB->can_be_hit = 1;
	targetHuB->state = HUB_IDLE;
	targetHuB->invul_time = invulTime;
	targetHuB->time_since_hit = 0.0f;
}
void hurtbox_update(HurtBox* targetHuB, CP_Vector newPos) {
	targetHuB->body.pos = newPos;
	targetHuB->body.pos_on_screen.x = newPos.x + g_offset.x;
	targetHuB->body.pos_on_screen.y = newPos.y + g_offset.y;


	if (targetHuB->is_active && targetHuB->state == INVULNERABLE) {
		targetHuB->time_since_hit += CP_System_GetDt();
		if (targetHuB->time_since_hit >= targetHuB->invul_time) {
			targetHuB->can_be_hit = 1;
			targetHuB->time_since_hit = 0.0f;
			targetHuB->state = HUB_IDLE;
		}
	}

	if (targetHuB->state == HUB_IDLE) {
		targetHuB->color = yellow;
	}
	if (targetHuB->state == INVULNERABLE) {
		targetHuB->color = green;
	}
}
void is_Hit_HUB(HurtBox* targetHuB, struct HitBox* attack) {
	if (targetHuB->is_active) {
		if (targetHuB->state == HUB_IDLE) {
			targetHuB->state = INVULNERABLE;
			targetHuB->can_be_hit = 0;
			targetHuB->time_since_hit = 0.0f;
			targetHuB->curHP -= attack->damage;
		}
		if (targetHuB->curHP <= 0) hurtbox_destroy(targetHuB);
	}
}
void hurtbox_destroy(HurtBox* targetHuB) {

	targetHuB->initial_maxHP = 0.0f;
	targetHuB->maxHP = 0.0f;
	targetHuB->curHP = 0.0f;

	targetHuB->is_active = 0;
	targetHuB->body.pos = CP_Vector_Zero();
	targetHuB->body.area = CP_Vector_Zero();
	targetHuB->body.diameter = 0.0f;
	targetHuB->state = UNINITIALIZED;
	targetHuB->invul_time = 0.0f;
	targetHuB->can_be_hit = 0;
	targetHuB->time_since_hit = 0.0f;
	targetHuB->color = white;
}