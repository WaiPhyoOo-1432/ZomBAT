#include "enemy.h"
#include "cprocessing.h"
#include "camera.h"
#include <math.h>
#include "world.h"
#include "tilemap.h"
#include "player.h"

//Collision (Zejin)
int is_in_range(CP_Vector player1, float radius1, CP_Vector player2, float radius2)
{
	float rr = (radius1 + radius2) + 100;
	float dx = player1.x - player2.x;
	float dy = player1.y - player2.y;
	return (dx * dx + dy * dy) <= rr * rr;
}

static inline int finite2(float x, float y) { return isfinite(x) && isfinite(y); }

// Simple AI sets velocity toward target, NaN-proof, preserves knockback if caller skips it on hit
void enemy_chase_vel(struct Enemy* e, CP_Vector target,
	float move_speed, float arrive_radius, float dt)
{
	// Guard bad inputs
	if (!finite2(e->body.pos.x, e->body.pos.y) || !finite2(target.x, target.y)) {
		// don't propagate NaNs; stop steering this frame
		e->body.acceleration.x = 0.0f;
		e->body.acceleration.y = 0.0f;
		return;
	}

	float dx = target.x - e->body.pos.x;
	float dy = target.y - e->body.pos.y;
	if (!finite2(dx, dy)) {
		e->body.acceleration.x = 0.0f;
		e->body.acceleration.y = 0.0f;
		return;
	}

	float d2 = dx * dx + dy * dy;
	if (!(d2 > 1e-6f) || !isfinite(d2)) {
		// close or invalid distance → no steering change
		e->body.acceleration.x = 0.0f;
		e->body.acceleration.y = 0.0f;
		return;
	}

	float d = sqrtf(d2);
	float ux = dx / d;
	float uy = dy / d;

	// Arrive slowdown
	float speed = (d < arrive_radius) ? (move_speed * (d / fmaxf(arrive_radius, 1e-3f))) : move_speed;

	// Set desired velocity
	e->body.velocity.x = ux * speed;
	e->body.velocity.y = uy * speed;

	// Ensure integrator doesn't fight us this frame
	e->body.acceleration.x = 0.0f;
	e->body.acceleration.y = 0.0f;
}

// Apply stun when two enemies collide and one was launched (Zejin)
void enemy_stun_on_collision(struct Enemy* a, struct Enemy* b)
{
	if (!a || !b || !a->is_alive || !b->is_alive) return;

	// circle overlap check
	float ra = a->body.diameter * 0.5f;
	float rb = b->body.diameter * 0.5f;
	float dx = a->body.pos.x - b->body.pos.x;
	float dy = a->body.pos.y - b->body.pos.y;
	float rr = ra + rb;

	if ((dx * dx + dy * dy) > rr * rr)
		return; // not colliding

	// If one is launched and the other isn't, apply 1.5s stun
	if (a->body.state == LAUNCHED && b->body.state != LAUNCHED)
	{
		b->body.state = LAUNCHED;
		b->body.launched_time = 1.5f;
		b->body.velocity.x = b->body.velocity.y = 0.0f;
		b->body.acceleration.x = b->body.acceleration.y = 0.0f;
	}
	else if (b->body.state == LAUNCHED && a->body.state != LAUNCHED)
	{
		a->body.state = LAUNCHED;
		a->body.launched_time = 1.5f;
		a->body.velocity.x = a->body.velocity.y = 0.0f;
		a->body.acceleration.x = a->body.acceleration.y = 0.0f;
	}
}

void enemy_init(struct Enemy* enemy, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease,float drag,float maxHP) {

	float diameter = 50.0f;
	float padding = 0.0f;	//hurtbox padding for actual body
	float enemyVelocityClamp = 3.0f;

	// initialize the sprite to be used
	sprite_init(&enemy->sprite, g_zombie, 0, 0, 35, 43);

	enemy->invul_time = 1.0f;

	enemy->is_alive = 1;
	circle_initialize(&enemy->body, pos,diameter, maxSpd, speedincrease,drag,enemyVelocityClamp);

	enemy->hit_box = hitbox_create();	//create hitbox not initialized yet

	static_hitbox_initialize(&enemy->hit_box,&enemy->body,10.0f);

	enemy->hurt_box = hurtbox_create();	//create hurtbox not initialized yet


	switch (shape)	//initialize hurtbox based on shape
	{
	case CIRCLE:
	{
		circle_hurtbox_initialize(&enemy->hurt_box, enemy->body.pos, enemy->body.diameter - padding,maxHP, enemy->invul_time);
		break;
	}
	case RECTANGLE:
	{
		float x = enemy->body.area.x - padding;
		float y = enemy->body.area.y - padding;
		rectangle_hurtbox_initialize(&enemy->hurt_box, enemy->body.pos, CP_Vector_Set(x, y),maxHP, enemy->invul_time);
		break;
	}
	default:
		break;
	}
	enemy->last_HP = enemy->hurt_box.curHP;    //baseline for damage detection

	// start with an "idle" timer (not running)
	enemy->ai_cd = timer_init(0.0f, 0.0f);
	enemy->ai_cd.start = FALSE;   // important: don't run until hit

	//AI Logic (Zejin)
	enemy->alerted = 0;
	enemy->detect_radius = 250.0f;   // tweak to taste
	enemy->lose_radius = 800.0f;   // must be > detect_radius

}
int enemy_update(struct Enemy* enemy){

	if (!enemy->hurt_box.is_active) { 
		enemy->is_alive = 0; 
		enemy_destroy(enemy);
	}
	entity_update(&enemy->body);
	//update hurtbox
	hurtbox_update(&enemy->hurt_box, enemy->body.pos);
	hitbox_update(&enemy->hit_box, &enemy->body);

	return enemy->is_alive;
}
void enemy_render(struct Enemy* enemy) {
	if (enemy->is_alive) {
		float enemyX = enemy->body.pos_on_screen.x;
		float enemyY = enemy->body.pos_on_screen.y;
		switch (enemy->body.shapeType)
		{
		case CIRCLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(blue));
			CP_Graphics_DrawCircle(enemyX, enemyY, enemy->body.diameter);

			CP_Random_Seed(1);

			float pX = CP_Random_RangeFloat(0, 1920) + g_offset.x;
			float pY = CP_Random_RangeFloat(0, 1080) + g_offset.y;

			if (enemy->alerted == 1) {
				pX = g_pl1.player_body.pos_on_screen.x;
				pY = g_pl1.player_body.pos_on_screen.y;
			}

			sprite_draw(enemy->sprite.spritesheet, enemyX, enemyY, enemy->sprite.size.x , enemy->sprite.size.y , enemy->sprite.index.x, enemy->sprite.index.y, 1, 1, 2, FALSE, angle_cal_return(enemyX, enemyY, enemyX + 1, enemyY, pX, pY));
			break;
		}
		case RECTANGLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(blue));
			CP_Graphics_DrawRect(enemyX, enemyY, enemy->body.area.x, enemy->body.area.y);
			break;
		}
		default:
			break;
		}
	}
}

void enemy_destroy(struct Enemy* enemy) {
	hitbox_destroy(&enemy->hit_box,&enemy->body);
	hurtbox_destroy(&enemy->hurt_box);
	entity_destroy(&enemy->body);
}