#include "entity.h"
#include "Global.h"
#include "util.h"
#include "cprocessing.h"
#include "camera.h"

void static_RectangleEntity_initialize(Entity* targetEntity, CP_Vector pos, CP_Vector area) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 1;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->area = area;
	targetEntity->shapeType = RECTANGLE;
}

void static_CircleEntity_initialize(Entity* targetEntity, CP_Vector pos, float diameter) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 1;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = CIRCLE;
}

void RectangleEntity_initialize(Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease,float drag) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 0;
	targetEntity->is_moving = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->area = area;
	targetEntity->shapeType = RECTANGLE;

	targetEntity->initial_max_speed = MaxSpeed;
	targetEntity->cur_maxSpeed = MaxSpeed;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->cur_co_drag = drag;
	targetEntity->ini_co_drag = drag;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void circle_initialize(Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease,float drag) {
	targetEntity->is_active = 1;
	targetEntity->is_static = 0;
	targetEntity->is_moving = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->pos = pos;
	targetEntity->pos_on_screen = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = CIRCLE;

	targetEntity->initial_max_speed = MaxSpeed;
	targetEntity->cur_maxSpeed = MaxSpeed;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->cur_co_drag = drag;
	targetEntity->ini_co_drag = drag;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void entity_destroy(Entity* targetEntity) {
	//enum
	targetEntity->state = UNIN;
	targetEntity->shapeType = UNISHAPE;
	//floats
	targetEntity->is_active = 0;
	targetEntity->is_static = 0;
	targetEntity->is_moving = 0;
	targetEntity->launched_time = 0.0f;
	targetEntity->diameter = 0.0f;
	targetEntity->initial_max_speed = 0.0f;
	targetEntity->cur_maxSpeed = 0.0f;
	targetEntity->cur_speed = 0.0f;
	targetEntity->initial_accel = 0.0f;
	targetEntity->accel = 0.0f;
	targetEntity->cur_co_drag = 0.0f;
	targetEntity->ini_co_drag = 0.0f;
	//CP_Vector
	targetEntity->pos = CP_Vector_Zero();
	targetEntity->area = CP_Vector_Zero();
	targetEntity->pos_on_screen = CP_Vector_Zero();
	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();
	targetEntity->applied_force = CP_Vector_Zero();
}

void entity_update(Entity* targetEntity) {
	//if the target is initilaized and is not static then apply physics
	if (targetEntity->is_active && !targetEntity->is_static) {

		//if not moving or attacking start decelerating
		if ((!targetEntity->is_moving) && targetEntity->state != LAUNCHED) {
			targetEntity->acceleration.x = -targetEntity->velocity.x * targetEntity->cur_co_drag;
			targetEntity->acceleration.y = -targetEntity->velocity.y * targetEntity->cur_co_drag;
		}

		targetEntity->acceleration.x = CP_Math_ClampFloat(targetEntity->acceleration.x, -MAX_ACCELERATION, MAX_ACCELERATION);
		targetEntity->acceleration.y = CP_Math_ClampFloat(targetEntity->acceleration.y, -MAX_ACCELERATION, MAX_ACCELERATION);

		if (math_absolute(targetEntity->acceleration.x) < 0.01f) targetEntity->acceleration.x = 0.0f;
		if (math_absolute(targetEntity->acceleration.y) < 0.01f) targetEntity->acceleration.y = 0.0f;

		//acceleration
		targetEntity->velocity.x += targetEntity->acceleration.x * CP_System_GetDt();
		targetEntity->velocity.y += targetEntity->acceleration.y * CP_System_GetDt();

		//only clamp velocity when moving
		if (targetEntity->is_moving) {
			//find the scale factor to reduce the velocity by so that diagonal doesn't make the entity moves the fastest
			float speed = CP_Vector_Length(targetEntity->velocity);
			float maxspeed = targetEntity->cur_maxSpeed;
			float scaleFactor = maxspeed / speed;
			if (speed > maxspeed) {
				targetEntity->velocity.x *= scaleFactor;
				targetEntity->velocity.y *= scaleFactor;
			}
		}
		targetEntity->velocity.x = CP_Math_ClampFloat(targetEntity->velocity.x, -MAX_VELOCITY, MAX_VELOCITY);
		targetEntity->velocity.y = CP_Math_ClampFloat(targetEntity->velocity.y, -MAX_VELOCITY, MAX_VELOCITY);

		//reset the velocity to 0 when very low
		if (math_absolute(targetEntity->velocity.x) < targetEntity->velocity_clamp) targetEntity->velocity.x = 0.0f;
		if (math_absolute(targetEntity->velocity.y) < targetEntity->velocity_clamp) targetEntity->velocity.y = 0.0f;

		//update position based on velocity
		if (targetEntity->velocity.x != 0.0f || targetEntity->velocity.y != 0.0f) {
			targetEntity->pos.x += targetEntity->velocity.x * CP_System_GetDt();
			targetEntity->pos.y += targetEntity->velocity.y * CP_System_GetDt();
		}
	}

	targetEntity->pos_on_screen.x = targetEntity->pos.x + g_offset.x;
	targetEntity->pos_on_screen.y = targetEntity->pos.y + g_offset.y;
}

void accel_move(Entity* target, CP_Vector direction) {
	//apply the acceleration in the direction;
	target->acceleration.x = target->accel * direction.x;
	target->acceleration.y = target->accel * direction.y;
}
void vel_move(Entity* target, CP_Vector direction) {
	//apply the acceleration in the direction;
	target->velocity.x = target->accel * direction.x;
	target->velocity.y = target->accel * direction.y;
}