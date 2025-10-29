#include "collision.h"

int entity_collision_check(struct Entity* entity1,struct Entity* entity2) {
	int intersect = 0;
	intersect = circle2circle_intersect(entity1->pos.x, entity1->pos.y, entity1->diameter, entity2->pos.x, entity2->pos.y, entity2->diameter);
	if (intersect) {
		CTC_collision_resolve(entity1,entity2);
	}
	return intersect;
}

void HB_collision_check(struct HitBox* hib, struct Entity* victimBody, struct HurtBox* hub) {
	int intersect = 0;
	switch (hib->body.shapeType)
	{
	case RECTANGLE: {
		if (hib->is_active && hub->is_active) {
			intersect = (rect2circle_intersect(hib->body.pos.x, hib->body.pos.y, hib->body.area.x, hib->body.area.y, hub->body.pos.x, hub->body.pos.y, hub->body.diameter));
			//if hitbox is in active frame and hurtbox can be hit
		}
		break;
	}
	case CIRCLE: {
		if (hib->is_active && hub->is_active) {
			intersect = circle2circle_intersect(hib->body.pos.x, hib->body.pos.y, hib->body.diameter, hub->body.pos.x, hub->body.pos.y, hub->body.diameter);
			//if hitbox is in active frame and hurtbox can be hit
		}
		break;
	}
	default:
		break;
	}
	if ((hib->state == ACTIVE) && (hub->can_be_hit) && intersect) {
		is_Hit_HUB(hub, victimBody, hib);
	}
}

int CTC_collision_resolve(struct Entity* entity1, struct Entity* entity2) {
	if (entity1->is_active && entity2->is_active) {
		CP_Vector currentAccel = entity2->acceleration;
		CP_Vector currentVelocity = entity2->velocity;

		entity2->acceleration = CP_Vector_Zero();
		entity2->velocity = CP_Vector_Zero();

		float r1 = entity1->diameter * 0.5f;
		float r2 = entity2->diameter * 0.5f;
		float radii = r1 + r2;

		float dx = entity2->pos.x - entity1->pos.x;
		float dy = entity2->pos.y - entity1->pos.y;

		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
		float distance = CP_Vector_Distance(entity1->pos,entity2->pos);

		float depth = radii - distance;
		float overlap = depth * 0.5 + 0.9f;

		entity1->pos.x -= overlap * direction.x;	//displace position opposite to the target object 
		entity1->pos.y -= overlap * direction.y;

		entity2->pos.x += overlap * direction.x;	//displace position opposite to the target object 
		entity2->pos.y += overlap * direction.y;

		entity2->acceleration.x = -currentAccel.x * 0.2f;
		entity2->acceleration.y = -currentAccel.y * 0.2f;
		entity2->velocity.x = -currentVelocity.x * 0.2f;
		entity2->velocity.y = -currentVelocity.y * 0.2f;

		entity1->acceleration.x = currentAccel.x * 0.8f;
		entity1->acceleration.y = currentAccel.y * 0.8f;
		entity1->velocity.x = currentVelocity.x * 0.8f;
		entity1->velocity.y = currentVelocity.y * 0.8f;
	}
}
