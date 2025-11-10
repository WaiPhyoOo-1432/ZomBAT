#include "collision.h"
#include "util.h"
#include "camera.h"

int entity_collision_check(struct Entity* entity1,struct Entity* entity2,int dynamic_col) {
	int intersect = 0;
	if (entity1->shapeType == CIRCLE && entity2->shapeType == CIRCLE) {
		intersect = circle2circle_intersect(entity1->pos.x, entity1->pos.y, entity1->diameter, entity2->pos.x, entity2->pos.y, entity2->diameter);
		if (intersect) {
			CTC_collision_resolve(entity1, entity2, dynamic_col);
		}
	}
	else if ((entity1->shapeType == CIRCLE && entity2->shapeType == RECTANGLE)  || (entity1->shapeType == RECTANGLE && entity2->shapeType == CIRCLE)) 
	{
		intersect = (entity1->shapeType == CIRCLE) ?
			rect2circle_intersect(entity2->pos.x,entity2->pos.y,entity2->area.x,entity2->area.y,entity1->pos.x,entity1->pos.y,entity1->diameter) : 
			rect2circle_intersect(entity1->pos.x, entity1->pos.y, entity1->area.x, entity1->area.y, entity2->pos.x, entity2->pos.y, entity2->diameter);
		if (intersect) {
			int i = 0;
		}
	}
	return intersect;
}

//scenario 0 : player hit zombie, scenario 1: zombie hit player
int HB_collision_check(struct HitBox* hib, struct Entity* victimBody, struct HurtBox* hub, int scenario) {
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
	int ret = 0;
	if ((hib->state == ACTIVE) && (hub->can_be_hit) && intersect) {
		switch (scenario)
		{
		case 0: {
			//zombie is hit
			sound_play(1);
			timer_reset(&g_shake_timer);
			victimBody->is_moving = 0;
			ret = 1;
			break;
		}
		case 1: {
			//player is hit
			is_Hit_HUB(hub, victimBody, hib);
			break;
		}
		default:
			break;
		}
	}
	return ret;
}

int CTC_collision_resolve(struct Entity* entity1, struct Entity* entity2, int dynamic_col) {
	if (entity1->is_active && entity2->is_active) {
		//check entity with velocity

		CP_Vector currentVelocity_en1 = entity1->velocity;
		CP_Vector currentVelocity_en2 = entity2->velocity;

		//stop accelerations and velocity
		entity1->acceleration = CP_Vector_Zero();
		entity2->acceleration = CP_Vector_Zero();

		entity1->velocity = CP_Vector_Zero();
		entity2->velocity = CP_Vector_Zero();

		float r1 = entity1->diameter * 0.5f;
		float r2 = entity2->diameter * 0.5f;
		float radii = r1 + r2;

		//Determine the direction basedd on which entity has more velocity
		float dx = entity2->pos.x - entity1->pos.x;
		float dy = entity2->pos.y - entity1->pos.y;

		float distance = CP_Vector_Distance(entity1->pos,entity2->pos);
		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));

		float depth = radii - distance;
		float overlap = depth * 0.5 + 1.0f;

		entity1->pos.x -= overlap * direction.x;	//displace position opposite to the target object 
		entity1->pos.y -= overlap * direction.y;

		entity2->pos.x += overlap * direction.x;	//displace position opposite to the target object 
		entity2->pos.y += overlap * direction.y; 

		//if dynamic col
		if (dynamic_col) {
			//find magnitude of velocities (speed)
			float en1_total_vel = currentVelocity_en1.x * currentVelocity_en1.x + currentVelocity_en1.y * currentVelocity_en1.y;
			float en2_total_vel = currentVelocity_en2.x * currentVelocity_en2.x + currentVelocity_en2.y * currentVelocity_en2.y;

			int is_en1_vel_larger = (en1_total_vel > en2_total_vel) ? 1 : 0;

			float total_vel_x = absolute_return(currentVelocity_en1.x) + absolute_return(currentVelocity_en2.x);
			float total_vel_y = absolute_return(currentVelocity_en1.y) + absolute_return(currentVelocity_en2.y);

			float nx = (is_en1_vel_larger) ? (entity2->pos.x - entity1->pos.x) / distance : (entity1->pos.x - entity2->pos.x) / distance;
			float ny = (is_en1_vel_larger) ? (entity2->pos.y - entity1->pos.y) / distance : (entity1->pos.y - entity2->pos.y) / distance;

			float tx = -ny;
			float ty = nx;

			if (is_en1_vel_larger) {
				entity1->velocity.x = tx * total_vel_x * 0.4f;
				entity1->velocity.y = ty * total_vel_y * 0.4f;
				entity2->velocity.x = nx * total_vel_x * 0.6f;
				entity2->velocity.y = ny * total_vel_y * 0.6f;
			}
			else {
				entity2->velocity.x = tx * total_vel_x * 0.4f;
				entity2->velocity.y = ty * total_vel_y * 0.4f;
				entity1->velocity.x = nx * total_vel_x * 0.6f;
				entity1->velocity.y = ny * total_vel_y * 0.6f;
			}
		}
	}
}
