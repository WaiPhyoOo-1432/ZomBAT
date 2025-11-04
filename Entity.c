#include "entity.h"
#include "cprocessing.h"
#include "camera.h"

void static_RectangleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, CP_Vector area) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 1;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->area = area;
	targetEntity->shapeType = RECTANGLE;
}

void static_CircleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, float diameter) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 1;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = CIRCLE;
}

void RectangleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease,float drag,float velocityClamp) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->area = area;
	targetEntity->shapeType = RECTANGLE;

	targetEntity->initial_speed = MaxSpeed;
	targetEntity->cur_maxSpeed = MaxSpeed;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->co_drag = drag;
	targetEntity->velocity_clamp = velocityClamp;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void circle_initialize(struct Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease,float drag, float velocityClamp) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = CIRCLE;

	targetEntity->initial_speed = MaxSpeed;
	targetEntity->cur_maxSpeed = MaxSpeed;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->co_drag = drag;
	targetEntity->velocity_clamp = velocityClamp;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void entity_destroy(struct Entity* targetEntity) {
	//enum
	targetEntity->state = UNIN;
	targetEntity->shapeType = UNISHAPE;
	//floats
	targetEntity->is_active = 0;
	targetEntity->is_static = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->diameter = 0.0f;
	targetEntity->initial_speed = 0.0f;
	targetEntity->cur_maxSpeed = 0.0f;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = 0.0f;
	targetEntity->accel = 0.0f;
	targetEntity->co_drag = 0.0f;
	targetEntity->velocity_clamp = 0.0f;
	//CP_Vector
	targetEntity->pos = CP_Vector_Zero();
	targetEntity->area = CP_Vector_Zero();
	targetEntity->pos_on_screen = CP_Vector_Zero();
	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();
}

void entity_update(struct Entity* targetEntity) {

	if (targetEntity->state == LAUNCHED) {
		targetEntity->launched_time += CP_System_GetDt();
		if (targetEntity->launched_time >= 0.5f) {
			targetEntity->state = IDLE;
			targetEntity->launched_time = 0.0f;
		}
	}

	//if the target is initilaized and is not static then apply physics
	if (targetEntity->is_active && !targetEntity->is_static) {

		//friction shit
		/*if (targetEntity->state == IDLE && (targetEntity->applied_force.x != 0.0f || targetEntity->applied_force.y != 0.0f)) {
			if (targetEntity->applied_force.x < 0.0f) {
				targetEntity->applied_force.x += targetEntity->accel * CP_System_GetDt();
				targetEntity->applied_force.x = (targetEntity->applied_force.x > 0.0f) ? 0.0f : targetEntity->applied_force.x;
			}
			else if (targetEntity->applied_force.x > 0.0f) {
				targetEntity->applied_force.x -= targetEntity->accel * CP_System_GetDt();
				targetEntity->applied_force.x = (targetEntity->applied_force.x < 0.0f) ? 0.0f : targetEntity->applied_force.x;
			}

			if (targetEntity->applied_force.y < 0.0f) {
				targetEntity->applied_force.y += targetEntity->accel * CP_System_GetDt();
				targetEntity->applied_force.y = (targetEntity->applied_force.y > 0.0f) ? 0.0f : targetEntity->applied_force.y;
			}
			else if (targetEntity->applied_force.y > 0.0f) {
				targetEntity->applied_force.y -= targetEntity->accel * CP_System_GetDt();
				targetEntity->applied_force.y = (targetEntity->applied_force.y < 0.0f) ? 0.0f : targetEntity->applied_force.y;
			}
		}*/

		//if idle start decelerating
		if (targetEntity->state == IDLE || targetEntity->state == ATTACKING) {
			targetEntity->acceleration.x = -targetEntity->velocity.x * targetEntity->co_drag;
			targetEntity->acceleration.y = -targetEntity->velocity.y * targetEntity->co_drag;
		}

		//acceleration
		targetEntity->velocity.x += targetEntity->acceleration.x * CP_System_GetDt();
		targetEntity->velocity.y += targetEntity->acceleration.y * CP_System_GetDt();

		//only clamp velocity when moving
		if (targetEntity->state == MOVING) {
			targetEntity->velocity.x = CP_Math_ClampFloat(targetEntity->velocity.x, -targetEntity->cur_maxSpeed, targetEntity->cur_maxSpeed);
			targetEntity->velocity.y = CP_Math_ClampFloat(targetEntity->velocity.y, -targetEntity->cur_maxSpeed, targetEntity->cur_maxSpeed);
		}

		//reset the velocity to 0 when very low
		if (absolute_return(targetEntity->velocity.x) < targetEntity->velocity_clamp) targetEntity->velocity.x = 0.0f;
		if (absolute_return(targetEntity->velocity.y) < targetEntity->velocity_clamp) targetEntity->velocity.y = 0.0f;

		//update position based on velocity
		if (targetEntity->velocity.x != 0.0f || targetEntity->velocity.y != 0.0f) {
			targetEntity->pos.x += targetEntity->velocity.x * CP_System_GetDt();
			targetEntity->pos.y += targetEntity->velocity.y * CP_System_GetDt();
		}

		targetEntity->pos_on_screen.x = targetEntity->pos.x + g_offset.x;
		targetEntity->pos_on_screen.y = targetEntity->pos.y + g_offset.y;
		
	}
}

void move(struct Entity* target, CP_Vector direction) {
	//apply the acceleration in the direction;
	target->acceleration.x = target->accel * direction.x;
	target->acceleration.y = target->accel * direction.y;
}