#pragma once
#ifndef ENTITY_HEADER
#define ENTITY_HEADER

#include "util.h"
#include "cprocessing.h"

enum EntityShape {circle,rectangle};
enum EntityState { UNIN,IDLE, MOVING, ATTACKING, DEAD };

typedef struct Entity {
	int isActive, isStatic;
	CP_Vector pos;
	CP_Vector posOS;
	CP_Vector area;	//if rectangle used
	float diameter; //if circle used
	float accel,iniaccel , curMaxSpeed, curSpeed, iniSpeed;
	enum EntityShape shapeType;
	enum EntityState state;
	CP_Vector direction;
	CP_Vector velocity; 
	CP_Vector acceleration; 
};

void initializeStaticRectangleEntity(struct Entity* targetEntity, CP_Vector pos, CP_Vector area);
void initializeStaticCircleEntity(struct Entity* targetEntity, CP_Vector pos, float diameter);
void initializeRectangleEntity(struct Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease);
void initializeCircle(struct Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease);

void updateEntity(struct Entity* targetEntity);
void applyAcceleration(struct Entity* target, CP_Vector direction);
#endif // !ENTITY_HEADER
