//AUTHOR:	 Wai Pyoo Ooo
//EMAIL:	 w.phyooo@digipen.edu

#ifndef ENTITY_HEADER
#define ENTITY_HEADER

#include "cprocessing.h"

typedef enum EntityShape { UNISHAPE,CIRCLE,RECTANGLE}EntityShape;
typedef enum EntityState { UNIN, IDLE, MOVING, ATTACKING, LAUNCHED ,DEAD, COLLIDED }EntityState;

typedef struct Entity {
	int is_active, is_static;
	int is_moving;
	int bump_chain_step;	//NEW
	CP_Vector pos;
	CP_Vector pos_on_screen;
	CP_Vector area;	//if rectangle used
	float diameter; //if circle used
	float accel, initial_accel;
	float cur_maxSpeed, cur_speed, initial_max_speed;
	float ini_co_drag,cur_co_drag;
	float launched_time;
	EntityShape shapeType;
	EntityState state;
	CP_Vector velocity; 
	CP_Vector acceleration;
	CP_Vector applied_force;
}Entity;

//initialization of entities
void static_RectangleEntity_initialize(Entity* targetEntity, CP_Vector pos, CP_Vector area);
void static_CircleEntity_initialize(Entity* targetEntity, CP_Vector pos, float diameter);
void RectangleEntity_initialize(Entity* targetEntity, CP_Vector pos, CP_Vector area, float MaxSpeed, float speedIncrease,float drag);
void circle_initialize(Entity* targetEntity, CP_Vector pos, float diameter, float MaxSpeed, float speedIncrease,float drag);

//Entity updates
void entity_destroy(Entity* targetEntity);		//destroy entity by assigning 0 to all the values
void entity_update(Entity* targetEntity);		//update entity's features 
void accel_move(Entity* target, CP_Vector direction);	//move by acceleration
void vel_move(Entity* target, CP_Vector direction);		//move by velocity
#endif // !ENTITY_HEADER
