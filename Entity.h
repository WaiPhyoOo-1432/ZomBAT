#pragma once
#ifndef ENTITY_HEADER
#define ENTITY_HEADER

#include "util.h"
#include "cprocessing.h"

enum EntityShape { UNISHAPE,CIRCLE,RECTANGLE};
enum EntityState { UNIN, IDLE, MOVING, ATTACKING, LAUNCHED ,DEAD, COLLIDED };

typedef struct Entity {
	int is_active, is_static;
	int is_moving;
	CP_Vector pos;
	CP_Vector pos_on_screen;
	CP_Vector area;	//if rectangle used
	float diameter; //if circle used
	float accel, initial_accel;
	float cur_maxSpeed, cur_speed, initial_speed;
	float ini_co_drag,cur_co_drag, velocity_clamp;
	float launched_time;
	enum EntityShape shapeType;
	enum EntityState state;
	CP_Vector velocity; 
	CP_Vector acceleration;
	CP_Vector applied_force;
};

void static_RectangleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, CP_Vector area);
void static_CircleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, float diameter);
void RectangleEntity_initialize(struct Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease,float drag);
void circle_initialize(struct Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease,float drag);
void entity_destroy(struct Entity* targetEntity);

void entity_update(struct Entity* targetEntity);
void accel_move(struct Entity* target, CP_Vector direction);
void vel_move(struct Entity* target, CP_Vector direction);
#endif // !ENTITY_HEADER
