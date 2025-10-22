#include "Entity.h"
#include "cprocessing.h"

void initializeStaticRectangleEntity(struct Entity* targetEntity, CP_Vector pos, CP_Vector area) {
	targetEntity->isActive = 1;
	targetEntity->isStatic = 1;
	targetEntity->pos = pos;
	targetEntity->area = area;
	targetEntity->shapeType = rectangle;
}

void initializeStaticCircleEntity(struct Entity* targetEntity, CP_Vector pos, float diameter) {
	targetEntity->isActive = 1;
	targetEntity->isStatic = 1;
	targetEntity->pos = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = circle;
}

void initializeRectangleEntity(struct Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease,float drag) {
	targetEntity->isActive = 1;
	targetEntity->isStatic = 0;
	targetEntity->launchedTime = 0.0f;
	targetEntity->pos = pos;
	targetEntity->area = area;
	targetEntity->shapeType = rectangle;

	targetEntity->iniSpeed = MaxSpeed;
	targetEntity->curMaxSpeed = MaxSpeed;
	targetEntity->curSpeed = 0.0f;
	targetEntity->iniaccel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->CoDrag = drag;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void initializeCircle(struct Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease,float drag) {
	targetEntity->isActive = 1;
	targetEntity->isStatic = 0;
	targetEntity->launchedTime = 0.0f;
	targetEntity->pos = pos;
	targetEntity->diameter = diameter;
	targetEntity->shapeType = circle;

	targetEntity->iniSpeed = MaxSpeed;
	targetEntity->curMaxSpeed = MaxSpeed;
	targetEntity->curSpeed = 0.0f;
	targetEntity->iniaccel = speedIncrease;
	targetEntity->accel = speedIncrease;
	targetEntity->CoDrag = drag;

	targetEntity->velocity = CP_Vector_Zero();
	targetEntity->acceleration = CP_Vector_Zero();

	targetEntity->state = IDLE;
}

void updateEntity(struct Entity* targetEntity) {

	if (targetEntity->state == LAUNCHED) {
		targetEntity->launchedTime += CP_System_GetDt();
		if (targetEntity->launchedTime >= 0.5f) {
			targetEntity->acceleration = CP_Vector_Set(0.0f,0.0f);
			targetEntity->state = IDLE;
			targetEntity->launchedTime = 0.0f;
		}
	}

	//if the target is initilaized and is not static then apply physics
	if (targetEntity->isActive && !targetEntity->isStatic) {
		//apply drag
		/*targetEntity->acceleration.x = -targetEntity->velocity.x * 0.8f;
		targetEntity->acceleration.y = -targetEntity->velocity.y * 0.8f;*/
		//acceleration
		if (targetEntity->acceleration.x != 0 || targetEntity->acceleration.y != 0) {
			targetEntity->velocity.x += targetEntity->acceleration.x * CP_System_GetDt();
			targetEntity->velocity.y += targetEntity->acceleration.y * CP_System_GetDt();

			//only clamp velocity when moving
			if (targetEntity->state == MOVING) {
				targetEntity->velocity.x = CP_Math_ClampFloat(targetEntity->velocity.x, -targetEntity->curMaxSpeed, targetEntity->curMaxSpeed);
				targetEntity->velocity.y = CP_Math_ClampFloat(targetEntity->velocity.y, -targetEntity->curMaxSpeed, targetEntity->curMaxSpeed);
			}
		}
		//update position based on velocity
		if (targetEntity->velocity.x != 0.0f || targetEntity->velocity.y != 0.0f) {
			targetEntity->pos.x += targetEntity->velocity.x * CP_System_GetDt();
			targetEntity->pos.y += targetEntity->velocity.y * CP_System_GetDt();
		}

		//drag
		if (targetEntity->acceleration.x == 0 && targetEntity->acceleration.y == 0) {
			targetEntity->velocity.x += -targetEntity->velocity.x * targetEntity->CoDrag * CP_System_GetDt();
			targetEntity->velocity.y += -targetEntity->velocity.y * targetEntity->CoDrag * CP_System_GetDt();

			//clamp values to 0
			/*if (targetEntity->velocity.x > 0 && targetEntity->velocity.x < 0.1f) targetEntity->velocity.x = 0.0f;
			if (targetEntity->velocity.y > 0 && targetEntity->velocity.y < 0.1f) targetEntity->velocity.y = 0.0f;
			if (targetEntity->velocity.x > -0.1f && targetEntity->velocity.x < 0.0f) targetEntity->velocity.x = 0.0f;
			if (targetEntity->velocity.y > -0.1f && targetEntity->velocity.x < 0.0f) targetEntity->velocity.y = 0.0f;*/
		}

		//deceleration
		/*if (targetEntity->acceleration.x == 0 && targetEntity->acceleration.y == 0) {
			if (targetEntity->velocity.x > 0) {
				targetEntity->velocity.x -= targetEntity->accel * CP_System_GetDt();
				if (targetEntity->velocity.x < 0) targetEntity->velocity.x = 0.0f;
			}
			else if (targetEntity->velocity.x < 0) {
				targetEntity->velocity.x += targetEntity->accel * CP_System_GetDt();
				if (targetEntity->velocity.x > 0) targetEntity->velocity.x = 0.0f;
			}

			if (targetEntity->velocity.y > 0) {
				targetEntity->velocity.y -= targetEntity->accel * CP_System_GetDt();
				if (targetEntity->velocity.y < 0) targetEntity->velocity.y = 0.0f;
			}
			else if (targetEntity->velocity.y < 0) {
				targetEntity->velocity.y += targetEntity->accel * CP_System_GetDt();
				if (targetEntity->velocity.y > 0) targetEntity->velocity.y = 0.0f;
			}
		}*/
	}
}

void move(struct Entity* target, CP_Vector direction) {
	//apply the acceleration in the direction;
	target->acceleration.x = target->accel * direction.x;
	target->acceleration.y = target->accel * direction.y;
}