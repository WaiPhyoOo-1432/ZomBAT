//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu

#include "collision.h"
#include "camera.h"
#include "audio.h"
#include <math.h>

//collision check for entities
int entity_collision_check(Entity* entity1,Entity* entity2,int dynamic_col) {
	int intersect = 0;
	//circle to circle
	if (entity1->shapeType == CIRCLE && entity2->shapeType == CIRCLE) {
		intersect = circle2circle_intersect(entity1->pos.x, entity1->pos.y, entity1->diameter, entity2->pos.x, entity2->pos.y, entity2->diameter);
		if (intersect) {
			CTC_collision_resolve(entity1, entity2, dynamic_col);
		}
	}
	//circle to rectangle
	else if ((entity1->shapeType == CIRCLE && entity2->shapeType == RECTANGLE)  || (entity1->shapeType == RECTANGLE && entity2->shapeType == CIRCLE)) 
	{
		intersect = (entity1->shapeType == CIRCLE) ?
			rect2circle_intersect(entity2->pos.x,entity2->pos.y,entity2->area.x,entity2->area.y,entity1->pos.x,entity1->pos.y,entity1->diameter) : 
			rect2circle_intersect(entity1->pos.x, entity1->pos.y, entity1->area.x, entity1->area.y, entity2->pos.x, entity2->pos.y, entity2->diameter);
		if (intersect) {
			//resolve collision based on shape
			if (entity1->shapeType == CIRCLE) { 
				CTR_collision_resolve(entity2, entity1, dynamic_col); }
			else {
				CTR_collision_resolve(entity1, entity2, dynamic_col);}
		}
	}
	return intersect;
}

//seperate collision check unique to Enemy struct. 
int enemy_collision_check(Enemy* enemy1, Enemy* enemy2, int dynamic_col) {
	int intersect = 0;
	if (enemy1->body.shapeType == CIRCLE && enemy2->body.shapeType == CIRCLE) {
		intersect = circle2circle_intersect(enemy1->body.pos.x, enemy1->body.pos.y, enemy1->body.diameter, enemy2->body.pos.x, enemy2->body.pos.y, enemy2->body.diameter);
		if (intersect) {
			//Check if launched enemy hit another unlaunched enemy, if so set is_collided flag
			if (enemy1->body.state == LAUNCHED && enemy2->body.state != LAUNCHED) {
				--enemy2->hurt_box.curHP;
				//if the zombie hp drop to 0 being collided then they becomes dying
				if (enemy2->hurt_box.curHP <= 0.0f) enemy2->is_dying = 1;
				enemy2->body.cur_co_drag = enemy2->body.ini_co_drag * 0.04f;
				enemy2->ai_status = 0;
				enemy2->is_collided = 1;
				enemy2->body.is_moving = 0;
			}
			else if (enemy2->body.state == LAUNCHED && enemy1->body.state != LAUNCHED) {
				--enemy1->hurt_box.curHP;
				//if the zombie hp drop to 0 being collided then they becomes dying
				if (enemy1->hurt_box.curHP <= 0.0f) enemy1->is_dying = 1;
				enemy1->body.cur_co_drag = enemy1->body.ini_co_drag * 0.04f;
				enemy1->ai_status = 0;
				enemy1->is_collided = 1;
				enemy1->body.is_moving = 0;
				//Zejin
				if (!enemy2->is_collided) {
					enemy2->is_collided = 1;
					enemy2->bump_scored = 0;    // just joined the bump chain
				}
			}
			else;

			//check if collided the enemy collides with not collided. if collision happen
			//set the non-colided enemy to collided for chain reaction
			if (enemy1->is_collided && !enemy2->is_collided) {
				enemy2->body.cur_co_drag = enemy2->body.ini_co_drag * 0.02f;
				enemy2->ai_status = 0;
				enemy2->is_collided = 1;
				enemy2->bump_scored = 0;
				enemy2->body.is_moving = 0;
			}
			else if (enemy2->is_collided && !enemy1->is_collided) {
				enemy1->body.cur_co_drag = enemy2->body.ini_co_drag * 0.02f;
				enemy1->ai_status = 0;
				enemy1->is_collided = 1;
				enemy1->body.is_moving = 0;
			}
			else;
			CTC_collision_resolve(&enemy1->body, &enemy2->body, dynamic_col);
		}
	}
	return intersect;
}

//scenario 0 : player hit zombie, scenario 1: zombie hit player
int HB_collision_check(HitBox* hib, Entity* victimBody, HurtBox* hub, int scenario) {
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
			//play bat hit sound
		

			if (hib->type == HT_CA) {
				sound_play_spam(1);
				g_hit_bool = TRUE;
				timer_reset(&g_hit_timer);
			}
			timer_reset(&g_shake_timer);
			victimBody->is_moving = 0;
			ret = 1;
			break;
		}
		case 1: {
			//player is hit
			is_Hit_HUB(hub, hib);
			sound_play_spam(5);
			vo_play_spam(CP_Random_RangeInt(0, 2));
			sound_play_spam(CP_Random_RangeInt(8, 9));
			break;
		}
		default:
			break;
		}
	}
	return ret;
}

int CTR_collision_resolve(Entity* rect,Entity* cir, int dynamic_col) {
	if (rect->is_active && cir->is_active) {
		CP_Vector currentVelocity_rect  = CP_Vector_Zero();
		CP_Vector currentVelocity_cir	= CP_Vector_Zero();

		if (!rect->is_static) { currentVelocity_rect = rect->velocity; }
		if (!cir->is_static) { currentVelocity_cir = cir->velocity; }

		//determine closest point of intersection
		float r_min_x = rect->pos.x - rect->area.x * 0.5f;
		float r_max_x = rect->pos.x + rect->area.x * 0.5f;
		float r_min_y = rect->pos.y - rect->area.y * 0.5f;
		float r_max_y = rect->pos.y + rect->area.y * 0.5f;

		float closest_x = CP_Math_ClampFloat(cir->pos.x,r_min_x,r_max_x);
		float closest_y = CP_Math_ClampFloat(cir->pos.y,r_min_y,r_max_y);
		CP_Vector closest_point = CP_Vector_Set(closest_x, closest_y);

		//nust set the velocty and acceleartion to 0 or tunneling happens
		if (!rect->is_static) { rect->acceleration = CP_Vector_Zero(); }
		if (!cir->is_static) { cir->acceleration = CP_Vector_Zero(); }

		if (!rect->is_static) { rect->velocity = CP_Vector_Zero(); }
		if (!cir->is_static) { cir->velocity = CP_Vector_Zero(); }

		float distance = CP_Vector_Distance(closest_point,cir->pos);
		float total_depth = cir->diameter * 0.5f - distance;
		float dx = cir->pos.x - rect->pos.x;
		float dy = cir->pos.y - rect->pos.y;

		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
		//static collision
		if (rect->is_static && !cir->is_static) {
			cir->pos.x += (total_depth + 0.5f) * direction.x;
			cir->pos.y += (total_depth + 0.5f) * direction.y;
		}

		//if dynamic collision flag is true then apply dynamic collision to the body
		if (dynamic_col) {
			float tx = -direction.y;
			float ty = direction.x;

			float speed = CP_Vector_Length(currentVelocity_cir);

			cir->velocity.x = speed * tx;
			cir->velocity.y = speed * ty;
		}
	}
	return 1;
}

int CTC_collision_resolve(Entity* entity1, Entity* entity2, int dynamic_col) {
	if (entity1->is_active && entity2->is_active) {
		//check entity with velocity

		CP_Vector currentAcceleration_en1 = CP_Vector_Zero();
		CP_Vector currentAcceleration_en2 = CP_Vector_Zero();
		CP_Vector currentVelocity_en1 = CP_Vector_Zero();
		CP_Vector currentVelocity_en2 = CP_Vector_Zero();

		//rememeber old accleration and velocity
		if (!entity1->is_static) { currentAcceleration_en1 = entity1->acceleration; currentVelocity_en1 = entity1->velocity; }
		if (!entity2->is_static) { currentAcceleration_en2 = entity2->acceleration; currentVelocity_en2 = entity2->velocity; }

		//stop accelerations and velocity
		/*if (!entity1->is_static) { entity1->acceleration = CP_Vector_Zero(); } 
		if (!entity2->is_static) { entity2->acceleration = CP_Vector_Zero(); } 

		if (!entity1->is_static) { entity1->velocity = CP_Vector_Zero(); }
		if (!entity2->is_static) { entity2->velocity = CP_Vector_Zero(); }*/

		float r1 = entity1->diameter * 0.5f;
		float r2 = entity2->diameter * 0.5f;
		float radii = r1 + r2;

		//Determine the direction of the static overlap resolution
		float dx = entity2->pos.x - entity1->pos.x;
		float dy = entity2->pos.y - entity1->pos.y;

		float distance = CP_Vector_Distance(entity1->pos,entity2->pos);
		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));

		float depth = radii - distance;
		float overlap = depth * 0.5f + 1.0f;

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

			float total_vel_x = math_absolute(currentVelocity_en1.x) + math_absolute(currentVelocity_en2.x);
			float total_vel_y = math_absolute(currentVelocity_en1.y) + math_absolute(currentVelocity_en2.y);

			float nx = 0.0f;
			float ny = 0.0f;

			if (entity1->state == LAUNCHED) {
				nx = (entity2->pos.x - entity1->pos.x) / distance;
				ny = (entity2->pos.y - entity1->pos.y) / distance;
			}
			else if (entity2->state == LAUNCHED) {
				nx = (entity1->pos.x - entity2->pos.x) / distance;
				ny = (entity1->pos.y - entity2->pos.y) / distance;
			}
			
			/*float nx = (is_en1_vel_larger) ? (entity2->pos.x - entity1->pos.x) / distance : (entity1->pos.x - entity2->pos.x) / distance;
			float ny = (is_en1_vel_larger) ? (entity2->pos.y - entity1->pos.y) / distance : (entity1->pos.y - entity2->pos.y) / distance;*/

			float tx = -ny;
			float ty = nx;

			if (entity1->state == LAUNCHED && is_en1_vel_larger) {
				entity1->velocity.x = tx * total_vel_x * 0.4f;
				entity1->velocity.y = ty * total_vel_y * 0.4f;
				entity2->velocity.x = nx * total_vel_x * 0.6f;
				entity2->velocity.y = ny * total_vel_y * 0.6f;
			}
			else if(entity2->state == LAUNCHED && !is_en1_vel_larger) {
				entity2->velocity.y = ty * total_vel_y * 0.4f;
				entity2->velocity.x = tx * total_vel_x * 0.4f;
				entity1->velocity.x = nx * total_vel_x * 0.6f;
				entity1->velocity.y = ny * total_vel_y * 0.6f;
			}
		}
	}
	return 1;
}
