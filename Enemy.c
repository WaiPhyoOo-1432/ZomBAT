#include "enemy.h"
#include "cprocessing.h"
#include "camera.h"
#include <math.h>
#include "world.h"
#include "tilemap.h"
#include "player.h"
#include "Global.h"
#include "audio.h"

void run_AI(Enemy* enemy, Enemy* enemyArray);
//Collision
int is_in_range(CP_Vector player1, float radius1, CP_Vector player2, float radius2)
{
	float rr = (radius1 + radius2) + 100;
	float dx = player1.x - player2.x;
	float dy = player1.y - player2.y;
	return (dx * dx + dy * dy) <= rr * rr;
}

void enemy_zombie_init(Enemy* enemy, CP_Vector pos, int id) {
	enemy->enemy_type = ET_ZOMBIE;
	float e_maxSpeed = 150.0f, e_speedIncrease = 1000.0f, e_drag = 60.0f, e_HP = 3.0f;
	enemy_init(enemy, id, CIRCLE, CP_Vector_Set(pos.x, pos.y), e_maxSpeed, e_speedIncrease, e_drag, e_HP * (float)g_Level);
}
void enemy_runner_init(Enemy* enemy, CP_Vector pos, int id) {
	enemy->enemy_type = ET_RUNNER;
	float e_maxSpeed = 500.0f, e_speedIncrease = 1000.0f, e_drag = 60.0f, e_HP = 5.0f;
	enemy_init(enemy, id, CIRCLE, CP_Vector_Set(pos.x, pos.y), e_maxSpeed, e_speedIncrease, e_drag, e_HP);
}
void enemy_heavy_init(Enemy* enemy, CP_Vector pos, int id);

void enemy_init(Enemy* enemy, int id, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease,float drag,float maxHP) {
	enemy->id = id;
	float diameter = 50.0f;
	float padding = 0.0f;	//hurtbox padding for actual body

	// initialize the sprite to be used
	switch (enemy->enemy_type)
	{
	case ET_ZOMBIE: {
		CP_Image zombie_sprite = (CP_Random_GetBool()) ? g_zombie : g_zombie_hair;
		sprite_init(&enemy->sprite, zombie_sprite, 0, 0, 35, 43);
		break;
	}
	case ET_RUNNER: {
		sprite_init(&enemy->sprite, g_zombie_runner, 0, 0, 35, 43);
		break;
	}
	case ET_HEAVY: {
		sprite_init(&enemy->sprite, g_zombie, 0, 0, 35, 43);
		break;
	}
	default:
		break;
	}

	enemy->invul_time = 1.0f;

	enemy->is_alive = 1;
	circle_initialize(&enemy->body, pos,diameter, maxSpd, speedincrease,drag);

	enemy->hit_box = hitbox_create();	//create hitbox not initialized yet

	static_hitbox_initialize(&enemy->hit_box,&enemy->body,10.0f,HT_STATIC);

	enemy->hurt_box = hurtbox_create();	//create hurtbox not initialized yet
	
	enemy->collided_timer = 0.0f;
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

	//AI Logic
	enemy->ai_status = 1;
	enemy->alerted = 0;
	enemy->detect_radius = 99999.0f;   // tweak to taste
	enemy->lose_radius = 99999.0f;   // must be > detect_radius

	enemy->steer_range = 100.0f;

	enemy->enemy_state = E_NORMAL;
	enemy->is_collided = 0;

	enemy->body.bump_chain_step = 0;
	enemy->bump_scored = 0;		//NEW

	enemy->is_dying = 0;
	enemy->dying_cur_time = 0.0f;

	init_HP_BAR(&enemy->hp_bar, 0.0f, 0.0f, enemy->body.diameter, 13.0f);

	float px = CP_Random_RangeFloat(0.0f, (float)CP_System_GetWindowWidth()) + g_offset.x;
	float py = CP_Random_RangeFloat(0.0f, (float)CP_System_GetWindowHeight()) + g_offset.y;
	enemy->direction_faced = CP_Vector_Set(px, py);
}
int enemy_update(Enemy* enemy, Enemy* enemyArray){
	if (!enemy->hurt_box.is_active || enemy->hurt_box.curHP < 0.0f) { 
		enemy->is_dying = 1;
	}

	if (enemy->is_dying) {
		//enemy body linger for 2 secs
		if (enemy->dying_cur_time >= 0.5f) {
			enemy->is_alive = 0;
			enemy_destroy(enemy);
		}
		else {
			enemy->dying_cur_time += CP_System_GetDt();
		}
	}
	if (enemy->is_collided) {
		enemy->collided_timer += CP_System_GetDt();
		if (enemy->collided_timer > 1.5f) {
			enemy->body.state = IDLE;
			//if above timer then reset it to normal
			if (g_ai_status && !enemy->is_dying) {
				enemy->ai_status = 1;
			}
			enemy->body.cur_co_drag = enemy->body.ini_co_drag;
			enemy->is_collided = 0;
			enemy->collided_timer = 0.0f;

			// reset chain depth when collision phase ends
			enemy->body.bump_chain_step = 0;
		}
	}

	if (enemy->body.state == LAUNCHED) {
		enemy->body.launched_time += CP_System_GetDt();
		if (enemy->body.launched_time >= 2.0f) {
			enemy->body.state = IDLE;
			enemy->body.launched_time = 0.0f;
			enemy->body.cur_co_drag = enemy->body.ini_co_drag;
			if (g_ai_status && !enemy->is_dying) {
				enemy->ai_status = 1;
			}
		}
	}
	if (enemy->is_alive && (!g_ai_status || !enemy->ai_status || !enemy->alerted)) {
		enemy->body.is_moving = 0;
	}

	if (g_ai_status && enemy->ai_status) {
		run_AI(enemy, enemyArray);
	}
	entity_update(&enemy->body);

	float hp_bar_x = enemy->body.pos.x - enemy->body.diameter * 0.5f;
	float hp_bar_y = enemy->body.pos.y - enemy->body.diameter * 0.5f;

	update_HP_BAR(&enemy->hp_bar, hp_bar_x, hp_bar_y);
	//update hurtbox
	hurtbox_update(&enemy->hurt_box, enemy->body.pos);
	
	hitbox_update(&enemy->hit_box, &enemy->body,0.0f,0.0f);

	return enemy->is_alive;
}
void enemy_render(Enemy* enemy) {
	if (enemy->is_alive) {
		float enemyX = enemy->body.pos_on_screen.x;
		float enemyY = enemy->body.pos_on_screen.y;
		switch (enemy->body.shapeType)
		{
		case CIRCLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(blue));
			CP_Graphics_DrawCircle(enemyX, enemyY, enemy->body.diameter);

			if (enemy->alerted) {
				enemy->direction_faced.x = g_pl1.player_body.pos_on_screen.x;
				enemy->direction_faced.y = g_pl1.player_body.pos_on_screen.y;
			}
			CP_Random_RangeFloat(0.0f, 1920.0f) + g_offset.x;
			CP_Random_RangeFloat(0.0f, 1080.0f) + g_offset.y;//g_zombie, enemyX, enemyY, 0, 0, 1, 1, 2, FALSE, angle_cal_return(enemyX, enemyY, enemyX + 1, enemyY, pX, pY)
			sprite_draw(enemy->sprite.spritesheet, enemyX, enemyY, enemy->sprite.size.x, enemy->sprite.size.y, (int)enemy->sprite.index.x, (int)enemy->sprite.index.y,
				1, 1, 2, FALSE, angle_cal_return(enemyX, enemyY, enemyX + 1, enemyY, enemy->direction_faced.x, enemy->direction_faced.y));
			render_HP_BAR(&enemy->hp_bar, enemy->hurt_box.curHP, enemy->hurt_box.maxHP);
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

void enemy_destroy(Enemy* enemy) {
	enemy->id = -1;
	enemy->is_alive = 0;
	enemy->is_dying = 0;
	enemy->ai_status = 0;
	enemy->invul_time = 0.0f;
	enemy->is_collided = 0;
	enemy->collided_timer = 0.0f;
	enemy->alerted = 0;
	enemy->detect_radius = 0.0f;
	enemy->lose_radius = 0.0f;
	enemy->bump_scored = 0;
	enemy->steer_range = 0.0f;
	enemy->dying_cur_time = 0.0f;
	hitbox_destroy(&enemy->hit_box,&enemy->body);
	hurtbox_destroy(&enemy->hurt_box);
	entity_destroy(&enemy->body);
	destroy_HP_BAR(&enemy->hp_bar);
	enemy->direction_faced = CP_Vector_Zero();
}

void run_AI(Enemy* enemy, Enemy* enemyArray) {
	CP_Vector playerPos = g_pl1.player_body.pos;
	CP_Vector enemyPos = enemy->body.pos;

	// squared distance (faster, no sqrt unless you want it)
	float dx = playerPos.x - enemyPos.x;
	float dy = playerPos.y - enemyPos.y;
	float d2 = dx * dx + dy * dy;
	// squared thresholds
	float detect2 = enemy->detect_radius * enemy->detect_radius;
	float lose2 = enemy->lose_radius * enemy->lose_radius;

	//blind vs alerted
	if (!enemy->alerted) {
		//become alerted if player is close enough
		if (d2 <= detect2) enemy->alerted = 1;
	}
	else {
		//stay alerted; chase until player is far enough away
		if (d2 > lose2) { 
			float px = CP_Random_RangeFloat(0.0f, (float)CP_System_GetWindowWidth()) + g_offset.x;
			float py = CP_Random_RangeFloat(0.0f, (float)CP_System_GetWindowHeight()) + g_offset.y;
			enemy->direction_faced = CP_Vector_Set(px, py);
			enemy->alerted = 0;
		};
	}

	//Only chase if: AI on
	if (g_ai_status && enemy->ai_status && enemy->alerted) {
		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
		if (direction.x != 0 || direction.y != 0) {

			for (int i = 0; i < MAX_ENEMIES; ++i) {
				if (enemy->id != enemyArray[i].id) {
					float dist = CP_Vector_Distance(enemy->body.pos, enemyArray[i].body.pos);
					float c1x = enemy->body.pos.x;
					float c1y = enemy->body.pos.y;
					float c1d = enemy->body.diameter + 2 * enemy->steer_range;
					float c2x = enemyArray[i].body.pos.x;
					float c2y = enemyArray[i].body.pos.y;
					float c2d = enemyArray[i].body.diameter;
					int within_steer_range = circle2circle_intersect(c1x, c1y, c1d, c2x, c2y, c2d);
					if (within_steer_range) {
						float nx = c2x - c1x;
						float ny = c2y - c2y;
						float tx = -ny;
						float ty = nx;
						CP_Vector steer_direction = CP_Vector_Normalize(CP_Vector_Set(tx, ty));
						if (enemy->body.state != LAUNCHED || enemyArray[i].body.state != LAUNCHED) {
							enemy->body.velocity.x -= nx * (7 / dist);
							enemy->body.velocity.y -= ny * (7 / dist);
						}
						direction = CP_Vector_Add(steer_direction, direction);
					}
				}
			}
			enemy->body.is_moving = 1;
			accel_move(&enemy->body, direction);
		}
	}
	if (g_ai_status && enemy->ai_status && !enemy->alerted) {
		enemy->body.is_moving = 0;
		enemy->body.acceleration = CP_Vector_Zero();
		enemy->body.velocity = CP_Vector_Zero();
	}
}