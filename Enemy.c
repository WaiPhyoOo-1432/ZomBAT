#include "Enemy.h"
#include "cprocessing.h"
#include "camera.h"
#include <math.h>

//Collision (Zejin)
int if_inRange(CP_Vector player1, float radius1, CP_Vector player2, float radius2)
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
	if (!finite2(e->Bod.pos.x, e->Bod.pos.y) || !finite2(target.x, target.y)) {
		// don't propagate NaNs; stop steering this frame
		e->Bod.acceleration.x = 0.0f;
		e->Bod.acceleration.y = 0.0f;
		return;
	}

	float dx = target.x - e->Bod.pos.x;
	float dy = target.y - e->Bod.pos.y;
	if (!finite2(dx, dy)) {
		e->Bod.acceleration.x = 0.0f;
		e->Bod.acceleration.y = 0.0f;
		return;
	}

	float d2 = dx * dx + dy * dy;
	if (!(d2 > 1e-6f) || !isfinite(d2)) {
		// close or invalid distance → no steering change
		e->Bod.acceleration.x = 0.0f;
		e->Bod.acceleration.y = 0.0f;
		return;
	}

	float d = sqrtf(d2);
	float ux = dx / d;
	float uy = dy / d;

	// Arrive slowdown
	float speed = (d < arrive_radius) ? (move_speed * (d / fmaxf(arrive_radius, 1e-3f))) : move_speed;

	// Set desired velocity
	e->Bod.velocity.x = ux * speed;
	e->Bod.velocity.y = uy * speed;

	// Ensure integrator doesn't fight us this frame
	e->Bod.acceleration.x = 0.0f;
	e->Bod.acceleration.y = 0.0f;
}

// Apply stun when two enemies collide and one was launched (Zejin)
void enemy_stun_on_collision(struct Enemy* a, struct Enemy* b)
{
	if (!a || !b || !a->isAlive || !b->isAlive) return;

	// circle overlap check
	float ra = a->Bod.diameter * 0.5f;
	float rb = b->Bod.diameter * 0.5f;
	float dx = a->Bod.pos.x - b->Bod.pos.x;
	float dy = a->Bod.pos.y - b->Bod.pos.y;
	float rr = ra + rb;

	if ((dx * dx + dy * dy) > rr * rr)
		return; // not colliding

	// If one is launched and the other isn't, apply 1.5s stun
	if (a->Bod.state == LAUNCHED && b->Bod.state != LAUNCHED)
	{
		b->Bod.state = LAUNCHED;
		b->Bod.launchedTime = 1.5f;
		b->Bod.velocity.x = b->Bod.velocity.y = 0.0f;
		b->Bod.acceleration.x = b->Bod.acceleration.y = 0.0f;
	}
	else if (b->Bod.state == LAUNCHED && a->Bod.state != LAUNCHED)
	{
		a->Bod.state = LAUNCHED;
		a->Bod.launchedTime = 1.5f;
		a->Bod.velocity.x = a->Bod.velocity.y = 0.0f;
		a->Bod.acceleration.x = a->Bod.acceleration.y = 0.0f;
	}
}

void initializeEnemy(struct Enemy* enemy, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease,float drag,float maxHP) {

	float diameter = 50.0f;
	float padding = 0.0f;	//hurtbox padding for actual body
	float enemyVelocityClamp = 3.0f;

	enemy->invulTime = 1.0f;

	enemy->isAlive = 1;
	initializeCircle(&enemy->Bod, pos,diameter, maxSpd, speedincrease,drag,enemyVelocityClamp);

	enemy->hitbox = createHitbox();	//create hitbox not initialized yet

	initializeStaticHitbox(&enemy->hitbox,&enemy->Bod,10.0f);

	enemy->hurtbox = createHurtbox();	//create hurtbox not initialized yet


	switch (shape)	//initialize hurtbox based on shape
	{
	case circle:
	{
		initializeCircleHurtbox(&enemy->hurtbox, enemy->Bod.pos, enemy->Bod.diameter - padding,maxHP, enemy->invulTime);
		break;
	}
	case rectangle:
	{
		float x = enemy->Bod.area.x - padding;
		float y = enemy->Bod.area.y - padding;
		initializeRectangleHurtbox(&enemy->hurtbox, enemy->Bod.pos, CP_Vector_Set(x, y),maxHP, enemy->invulTime);
		break;
	}
	default:
		break;
	}
	enemy->lastHP = enemy->hurtbox.curHP;    //baseline for damage detection

	// start with an "idle" timer (not running)
	enemy->ai_cd = timer_init(0.0f, 0.0f);
	enemy->ai_cd.start = FALSE;   // important: don't run until hit

	//AI Logic (Zejin)
	enemy->alerted = 0;
	enemy->detect_radius = 250.0f;   // tweak to taste
	enemy->lose_radius = 800.0f;   // must be > detect_radius

}
int updateEnemy(struct Enemy* enemy){

	if (!enemy->hurtbox.isActive) { 
		enemy->isAlive = 0; 
		destroyEnemy(enemy);
	}

	updateEntity(&enemy->Bod);
	//update hurtbox
	updateHurtbox(&enemy->hurtbox, enemy->Bod.pos);
	updateHitbox(&enemy->hitbox, &enemy->Bod);

	return enemy->isAlive;
}
void renderEnemy(struct Enemy* enemy) {
	if (enemy->isAlive) {
		float enemyX = enemy->Bod.posOS.x;
		float enemyY = enemy->Bod.posOS.y;
		switch (enemy->Bod.shapeType)
		{
		case circle:
		{
			CP_Settings_Fill(CP_Color_CreateHex(blue));
			CP_Graphics_DrawCircle(enemyX, enemyY, enemy->Bod.diameter);
			break;
		}
		case rectangle:
		{
			CP_Settings_Fill(CP_Color_CreateHex(blue));
			CP_Graphics_DrawRect(enemyX, enemyY, enemy->Bod.area.x, enemy->Bod.area.y);
			break;
		}
		default:
			break;
		}
	}
}

void destroyEnemy(struct Enemy* enemy) {
	destroyHitbox(&enemy->hitbox,&enemy->Bod);
	destroyHurtbox(&enemy->hurtbox);
	destroyEntity(&enemy->Bod);
}