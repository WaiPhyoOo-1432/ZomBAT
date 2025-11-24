#include "cprocessing.h"
#include "entity.h"
#include "anim.h"
#include "particle.h"
#include "camera.h"
#include "stdlib.h"
#include "math.h"
#include "tilemap.h"
#include "util.h"


//initialize each individual particles
Particle static particle_init(float position_x, float position_y, float width, float height, float alive_time, enum ParticleState STATE, int size){
	Particle pp;
	pp.position.x = position_x;
	pp.position.y = position_y;
	pp.scale.x = width;
	pp.scale.y = height;
	pp.size = (float)size;

	pp.velocity.x = 0;
	pp.velocity.y = 0;

	pp.alive_timer = timer_init(CP_Random_RangeFloat(0, alive_time), alive_time);
	pp.alpha = 255;
	pp.state = STATE;

	pp.sprite = &g_fx_circle;

	return pp;
}

void static particle_update(Particle* pp) {
	
	timer_update(&pp->alive_timer);
	//update lerp
	pp->lerp = pp->alive_timer.current_time / (pp->alive_timer.max_time / 2) > 1 
		? pp->alive_timer.current_time / pp->alive_timer.max_time 
		: (pp->alive_timer.max_time - pp->alive_timer.current_time) / pp->alive_timer.max_time;

	CP_Vector p1;
	CP_Vector p2;
	CP_Vector p3;
	float dt = CP_System_GetDt();

	
	switch (pp->state) {
	case PARTICLE_DEAD:
		break;
	case PARTICLE_IDLE:
		break;
			
	case PARTICLE_FALLING:
		pp->position.y += 20;
		pp->position.x += 5;
		break;
	case PARTICLE_FLOATING:

		//test cubic bezier pls tuan 
		p1 = CP_Vector_Set(pp->position.x - 5, pp->position.y + 5);
		p2 = CP_Vector_Set(pp->position.x + 5, pp->position.y - 5);
		p3 = CP_Vector_Set(pp->position.x, pp->position.y - 10);

		pp->position = math_cubic_bezier(pp->lerp, pp->position, p1, p2, p3);

		break;
	case PARTICLE_FRENZY:

		pp->position.y += pp->velocity.y * 10.0f;
		pp->position.x += pp->velocity.x * 10.0f;
		
	/*	pp->velocity.x = pp->velocity.x > 0 ? pp->velocity.x - dt * 2 : pp->velocity.x < 0 ? pp->velocity.x + dt * 2 : 0;
		pp->velocity.y = pp->velocity.y > 0 ? pp->velocity.y - dt * 2 : pp->velocity.y < 0 ? pp->velocity.y + dt * 2 : 0;*/
		break;
	case PARTICLE_POWER:

		pp->position.y += pp->velocity.y * 10.0f;
		pp->position.x += pp->velocity.x * 10.0f;

		break;
	case PARTICLE_CONSUME:

		pp->position.y += pp->velocity.y * 10.0f;
		pp->position.x += pp->velocity.x * 10.0f;

		break;
	case PARTICLE_BLOOD:
		pp->position.y += pp->velocity.y * 10.0f;
		pp->position.x += pp->velocity.x * 10.0f;

		/*pp->velocity.x = pp->velocity.x > 0 ? (pp->velocity.x - dt * 10) : pp->velocity.x < 0 ? pp->velocity.x + dt * 10 : 0;
		pp->velocity.y = pp->velocity.y > 0 ? pp->velocity.y - dt * 5: pp->velocity.y < 0 ? pp->velocity.y + dt * 5 : 0;*/
		break;
	}
}

//render individual particles
void static particle_render_circle(Particle* pp, CP_Color color, float offset_x, float offset_y, CP_BOOL tint) {
	float lerp_size = CP_Math_LerpFloat(pp->size / 2.0f, (float)pp->size * 2.0f, pp->lerp);
	if (tint == FALSE) {
		CP_Settings_NoTint();
	}
	CP_Settings_Stroke(color);
	CP_Settings_StrokeWeight(lerp_size);
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Fill(CP_Color_Create(0,0,0,0));
	CP_Graphics_DrawRectAdvanced(pp->position.x + offset_x, pp->position.y + offset_y, pp->scale.x * pp->size * lerp_size, pp->scale.y * pp->size * lerp_size, 0.0f, 100.0f);
}

void static particle_render_static(Particle* pp, CP_Color color, float offset_x, float offset_y, CP_BOOL tint, CP_BOOL color_lerp) {
	float lerp_size = CP_Math_LerpFloat(pp->size / 2.0f, pp->size * 2.0f, pp->lerp);
	if (tint == FALSE) {
		CP_Settings_NoTint();
	}
	CP_Settings_NoStroke();
	CP_Settings_RectMode(CP_POSITION_CENTER);
	if (color_lerp == TRUE) {
		CP_Settings_Fill(CP_Color_Lerp(CP_Color_Create(0,0,255,(int)pp->lerp), color, pp->lerp));
	}
	else {
		CP_Settings_Fill(color);
	}
	CP_Graphics_DrawRectAdvanced(pp->position.x + offset_x, pp->position.y + offset_y, pp->scale.x * pp->size + pp->lerp, pp->scale.y * pp->size + pp->lerp , 0.0f, 100.0f);
}


void static particle_sprite_render(Particle* pp, int offset_x, int offset_y, CP_BOOL tint) {
	if (tint == FALSE) {
		CP_Settings_NoTint();
	}
	float lerp_size = CP_Math_LerpFloat(pp->size /2.0f, pp->size * 4.0f, pp->lerp);
	CP_Image_DrawAdvanced(*pp->sprite, pp->position.x + offset_x, pp->position.y + offset_y, pp->scale.x /** pp->size */* lerp_size, pp->scale.y * /*pp->size**/ lerp_size, pp->alpha, 0.0f);
}


//intialize the system that will keep track all of the particles spawn
ParticleSystem particleSystem_initialized(float position_x, float position_y, float width, float height, enum ParticleState STATE, int particle_counts, float p_width, float p_height, float scale, float alive_time, float interval) {
	ParticleSystem ps;
	ps.position.x = position_x;
	ps.position.y = position_y;
	ps.scale.x = width;
	ps.scale.y = height;
	ps.state = STATE;
	ps.timer = timer_init(interval, interval);

	ps.particles_array = malloc(particle_counts * sizeof(Particle));

	if (ps.particles_array == NULL) {
		ps.particle_counts = 0;
		return ps;
	}

	ps.particle_counts = particle_counts;
	//generate all particles in DEAD state
	for (int i = 0; i < ps.particle_counts; i++) {
		float pX = CP_Random_RangeFloat(position_x, position_x + width);
		float pY = CP_Random_RangeFloat(position_y, position_y + height);

		float s = CP_Random_RangeFloat(1, scale);
		float random_time = CP_Random_RangeFloat(alive_time * 0.5f, alive_time);

		int a = CP_Random_GetBool() ? STATE : PARTICLE_DEAD;

		ps.particles_array[i] = particle_init(pX, pY, p_width, p_height, random_time, a, (int)s);
	}


	return ps;
}

//spawn particles by switch them to different state and reset the alive timer
void particleSystem_spawn(ParticleSystem* ps, int amount, float offset_x, float offset_y) {
	CP_Vector p1;
	CP_Vector p2;
	CP_Vector p3;
	for (int i = 0; i < amount && i < ps->particle_counts; i++) {
		if (ps->particles_array[i].state == PARTICLE_DEAD) {
			//spawn them back alive
			if (CP_Random_GetBool() == TRUE) {
				ps->particles_array[i].position.x = CP_Random_RangeFloat(ps->position.x - offset_x, ps->position.x - offset_x + ps->scale.x);
				ps->particles_array[i].position.y = CP_Random_RangeFloat(ps->position.y - offset_y, ps->position.y - offset_y + ps->scale.y);
				ps->particles_array[i].state = ps->state;
				timer_reset(&ps->particles_array[i].alive_timer);
			}
		}

		switch (ps->particles_array[i].state) {
			case PARTICLE_IDLE:
				break;
			case PARTICLE_FALLING:
				break;
			case PARTICLE_FLOATING:
				break;
			case PARTICLE_FRENZY:
			{
				p1 = CP_Vector_Set(1, 0.5);
				p2 = CP_Vector_Set(-1, -0.5);
				p3 = CP_Vector_Set(0, 0);

				ps->particles_array[i].velocity = math_cubic_bezier(ps->particles_array[i].lerp, ps->particles_array[i].velocity, p1, p2, p3);
				
				break;
			}
			case PARTICLE_POWER:
			{
				p1 = CP_Vector_Set(1, 0.5);
				p2 = CP_Vector_Set(-1, -0.5);
				p3 = CP_Vector_Set(0, 0);

				ps->particles_array[i].velocity = math_cubic_bezier(ps->particles_array[i].lerp, ps->particles_array[i].velocity, p1, p2, p3);
				
				break;
			}
			case PARTICLE_CONSUME:
			{
				ps->particles_array[i].velocity.y = CP_Random_RangeFloat(-1, 0);
				
				break;
			}
			case PARTICLE_BLOOD:
				ps->particles_array[i].velocity.x = CP_Random_RangeFloat(-1, 1);
				ps->particles_array[i].velocity.y = CP_Random_RangeFloat(-1, 1);
				break;
		}
	}
		timer_reset(&ps->timer);
}

//update particle physics
void particleSystem_update(ParticleSystem* ps) {
	for (int i = 0; i < ps->particle_counts; i++) {

		if (ps->particles_array[i].alive_timer.current_time >= ps->particles_array[i].alive_timer.max_time) {
			ps->particles_array[i].state = PARTICLE_DEAD;
			}

		if(ps->particles_array[i].state != PARTICLE_DEAD) {
			particle_update(&ps->particles_array[i]);

			float lerp = (ps->particles_array[i].alive_timer.current_time / (ps->particles_array[i].alive_timer.max_time / 2)) >= 1 
				? (ps->particles_array[i].alive_timer.max_time - ps->particles_array[i].alive_timer.current_time) / (ps->particles_array[i].alive_timer.max_time)
			: ps->particles_array[i].alive_timer.current_time / (ps->particles_array[i].alive_timer.max_time);

			ps->particles_array[i].alpha = CP_Math_LerpInt(0, 255, lerp);
		}
	}
}


//render out the particles system
void particleSystem_render(ParticleSystem* ps, float offset_x, float offset_y) {
	for (int i = 0; i < ps->particle_counts; i++) {
	//CP_Settings_RectMode(CP_POSITION_CORNER);
	//CP_Graphics_DrawRect(ps->position.x, ps->position.y, ps->scale.x, ps->scale.y);
		switch (ps->particles_array[i].state) {
			case PARTICLE_DEAD:
				//particle_render(&ps->particles_array[i], CP_Color_Create(255, 182, 192, ps->particles_array[i].alpha), offset_x, offset_y);
				break;
			case PARTICLE_IDLE:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(255, 255, 255, ps->particles_array[i].alpha), offset_x, offset_y, TRUE, FALSE);
				break;
			case PARTICLE_FALLING:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(255, 255, 255, 255), offset_x, offset_y, TRUE, FALSE);
				break;
			case PARTICLE_FLOATING:

				particle_render_circle(&ps->particles_array[i], CP_Color_Create(255, 255, 255, ps->particles_array[i].alpha), offset_x, offset_y, FALSE);
				break;
			case PARTICLE_FRENZY:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(255, 0, 0, ps->particles_array[i].alpha), offset_x, offset_y, FALSE, TRUE);
				//particle_sprite_render(&ps->particles_array[i], /*CP_Color_Create(255, 0, 0, ps->particles_array[i].alpha),*/ offset_x, offset_y);
				break;
			case PARTICLE_POWER:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(0, 255, 0, ps->particles_array[i].alpha), offset_x, offset_y, FALSE, TRUE);
				break;
			case PARTICLE_CONSUME:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(0, 0, 255, ps->particles_array[i].alpha), offset_x, offset_y, FALSE, FALSE);
				break;
			case PARTICLE_BLOOD:
				particle_render_static(&ps->particles_array[i], CP_Color_Create(255, 0, 0, 255), offset_x, offset_y, FALSE, FALSE);
				//particle_sprite_render(&ps->particles_array[i], offset_x, offset_y);
				break;

		}
	}
}

void particleSystem_free(ParticleSystem* ps) {
	free(ps->particles_array);
}
