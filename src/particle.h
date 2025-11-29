//AUTHOR:	 PHAM MINH TUAN
//EMAIL:	 minhtuan.pham@digipen.edu

#ifndef PARTICLE_H
#define PARTICLE_H

#include "cprocessing.h"
#include "timer.h"

enum ParticleState { PARTICLE_DEAD, PARTICLE_IDLE, PARTICLE_FLOATING, PARTICLE_FALLING, PARTICLE_FRENZY, PARTICLE_BLOOD, PARTICLE_POWER, PARTICLE_CONSUME };

typedef struct Particle {
	//the shape of the particles
	CP_Vector position;
	CP_Vector scale;
	CP_Image* sprite;
	CP_Vector velocity;
	float size;
	float lerp;

	//movement

	//state
	Timer alive_timer;
	int alpha;
	enum ParticleState state;

}Particle;

typedef struct ParticleSystem {
	//bounding box
	CP_Vector position;
	CP_Vector scale;


	//spawn interval
	Timer timer;

	//particles manager
	int particle_counts;
	Particle* particles_array;
	enum ParticleState state;



}ParticleSystem;

ParticleSystem particleSystem_initialized(float position_x, float position_y, float width, float height, enum ParticleState STATE, int particle_counts, float p_width, float p_height, float scale, float alive_time, float interval);
void particleSystem_spawn(ParticleSystem* ps, int amount, float offset_x, float offset_y);
void particleSystem_update(ParticleSystem* ps);
void particleSystem_render(ParticleSystem* ps, float offset_x, float offset_y);
void particleSystem_free(ParticleSystem* ps);
#endif // !PARTICLE.H