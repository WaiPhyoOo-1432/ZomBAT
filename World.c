#include "util.h"
#include "collision.h"
#include "entity.h"
#include "hb.h"
#include "player.h"
#include "enemy.h"
#include "world.h"
#include "audio.h"
#include "menu.h"
#include "Global.h"
#include "combo.h"
#include "score.h"
#include "camera.h"
#include "particle.h"
#include "loot.h"
#include "chests.h"
#include "ui.h"
#include <stdio.h>

//DEV MODE (F3 Toggle for now)
static int dev_mode = 0; //OFF at first

// PAUSE CHECK

ParticleSystem blood_effect;
ParticleSystem rain_effect;
ParticleSystem rain_puddle_effect;

// global variable
static int g_paused = 0;
static int g_restart = 0;
static int g_win = 0;
static int g_leave = 0;
static int g_gameover = 0;
static int g_show_controls = 0; // FOR CONTROLS IN DEV MODE

// enemy
Enemy enemyArr[MAX_ENEMIES];
int enArrsize = MAX_ENEMIES;
int aliveEnemies[MAX_ENEMIES];
int alive_enemies_count;

// lerp
float lerp;

// initial values
float p_maxSpeed = 300.0f, p_speedIncrease = 1500.0f, p_drag = 60.0f, p_HP = 15.0f; // MAX = 15 (Zejin)

// level
Timer leave_timer;
Timer Global_Timer;
Timer Level_Timer;
Timer Spawn_Timer;
Timer leave_timer;
Timer world_thunder_timer;
Timer world_thunder_duration_timer;
Timer death_timer;
Timer narration_delay_timer;

void spawn_update();
void difficulty_update();

// tilemap
int grid_collision_layer[MAXGRID_I][MAXGRID_J];
// int collidable_index[];
Entity collidables[MAXGRID_I * MAXGRID_J * 2];
int r_grid_with_collision[MAXGRID_I * MAXGRID_J];
CP_Vector grid_sprite_layer[MAXGRID_I * MAXGRID_J];
int total_size_to_render;
float grid_total_width;
float grid_total_height;
float grid_pos_X;
float grid_pos_Y;

// declaration
void render();
void respawn();
// void spawnEnemy(struct Enemy* enemyarray, int arraySize);
void spawnEnemy();
void render_grid();
void env_collision();

// FRENZY BLINK TIMER
static float g_frenzy_blink_t = 0.0f;

// Frenzy Combo
static ComboTracker g_combo;
static uint8_t g_enemy_prev_alive[MAX_ENEMIES];

// Popup combo over player
static float g_combo_popup_t = 0.0f;
static int g_combo_popup_value = 0;
static const float COMBO_POPUP_DURATION = 0.6f; // seconds

// Scoreboard
Score g_score;

// Lootpool
static LootPool g_loot;

// Chests
static ChestPool g_chests;
static int g_chest_last_refresh_level = 0;

void world_time_init()
{
	Global_Timer = timer_init(0.0f, 99999.0f);
	Level_Timer = timer_init(0.0f, 3600.0f); // initialize the timer to be 1 hour
	Spawn_Timer = timer_init(0.0f, 10.0f);
	leave_timer = timer_init(1.0f, 1.0f);
	g_hit_timer = timer_init(0.14f, 0.14f);
	world_thunder_timer = timer_init(0, 2);
	world_thunder_duration_timer = timer_init(1, 1);
	death_timer = timer_init(0.0f, 0.5f);
	narration_delay_timer = timer_init(0, 3.0f);
}

void world_effect_init()
{

	blood_effect = particleSystem_initialized(0.0f, 0.0f, 100.0f, 100.0f, PARTICLE_BLOOD, 600, 2.0f, 2.0f, 2.0f, 1.0f, 1.0f);
	rain_effect = particleSystem_initialized(-200.0f, -400.0f, (float)CP_System_GetWindowWidth() + 400.0f, (float)CP_System_GetWindowHeight(), PARTICLE_FALLING, 400, 1.0f, 20.0f, 1.0f, 1.0f, 0.5f);
	rain_puddle_effect = particleSystem_initialized(-200.0f, 0.0f, (float)CP_System_GetWindowWidth() + 400.0f, (float)CP_System_GetWindowHeight(), PARTICLE_IDLE, 400, 10.0f, 10.0f, 2.0f, 0.5f, 0.5f);
	g_pl1.player_frenzy_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, 100.f, 100.0f, PARTICLE_FRENZY, 600, 2.0f, 2.0f, 20.0f, 0.5f, 0.2f);
	g_pl1.player_powerup_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, 100.0f, 100.0f, PARTICLE_POWER, 400, 2.0f, 2.0f, 10.0f, 1.0f, 0.2f);
	g_pl1.player_consume_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, 100.0f, 100.0f, PARTICLE_CONSUME, 400, 2.0f, 2.0f, 5.0f, 1.0f, 0.2f);
}

void world_init()
{
	CP_Sound_StopGroup(CP_SOUND_GROUP_1);
	CP_Sound_SetGroupVolume(CP_SOUND_GROUP_1, g_au.music.volume);
	music_reset(1);
	music_reset(2);
	music_play(1);
	g_Level = 1;

	g_hit_bool = FALSE;

	g_alpha_flag = FALSE;

	memset(g_enemy_prev_alive, 0, sizeof(g_enemy_prev_alive));
	world_effect_init();
	world_time_init();
	// float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_total_width = MAXGRID_J * GRID_WIDTH;
	grid_total_height = MAXGRID_I * GRID_HEIGHT;
	// float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_pos_X = 0 + grid_total_width * 0.5f;
	// float grid_pos_Y = grid_start_position.y + grid.total_height * 0.5f;
	grid_pos_Y = 0 + grid_total_height * 0.5f;

	g_ai_status = 1;
	g_isDebug = 0;
	int probability = CP_Random_RangeInt(0, 10);
	if (probability <= 9) {
		g_JP_combo = 0;
	}
	else {
		g_JP_combo = 1;
	}


	//random map gen
	switch (CP_Random_RangeInt(0, 1)) {
	case 0:
		total_size_to_render = load_level("map", collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);
		break;

	case 1:
		total_size_to_render = load_level("maps/map_tutorial", collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);
		total_size_to_render = load_level("map1", collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);
		break;

	case 2:
		total_size_to_render = load_level("map_tutorial", collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);
		break;
	}

	random_grid_sprite_init();

	//total_size_to_render = load_level(map_file, &collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	camera_init();
	// when creating player look at this
	player_init(&g_pl1, CIRCLE, CP_Vector_Set(1000, 1000), p_maxSpeed, p_speedIncrease, p_drag, p_HP);

	g_pl1.hurtbox.curHP = 3.0f; // start at 3 HP, Max at p_HP (15) - Zejin

	// Clean slates
	powerup_slots_init(&g_pl1.inv);
	consumable_inv_init(&g_pl1.bag);
	score_init(&g_score);
	combo_init(&g_combo, 3.5f); // 3.5 sec window per combo

	// loot
	loot_init(&g_loot);

	// chests
	chest_init(&g_chests);
	g_chest_last_refresh_level = 0;
	chest_spawn_random_batch(
		&g_chests,
		4, // how many chests per cycle
		g_pl1.player_body.pos,
		grid_total_width,
		grid_total_height,
		400.0f // min distance from player
	);

	// TEMP debug placement – tweak or replace later with level data
	chest_spawn(&g_chests, CP_Vector_Set(900.0f, 900.0f));
	chest_spawn(&g_chests, CP_Vector_Set(1200.0f, 1100.0f));
}

void particle_manager_spawn()
{
	//
	particleSystem_spawn(&rain_effect, 400, g_offset.x, g_offset.y);
	particleSystem_spawn(&rain_puddle_effect, 400, g_offset.x, g_offset.y);
	//
}

void player_control() {
	// INPUTS

	//MAIN GAMEPLAY
	// Consumables HotKeys
	if (CP_Input_KeyTriggered(KEY_1))
		player_use_consumable_slot(&g_pl1, 0);
	if (CP_Input_KeyTriggered(KEY_2))
		player_use_consumable_slot(&g_pl1, 1);
	if (CP_Input_KeyTriggered(KEY_3))
		player_use_consumable_slot(&g_pl1, 2);
	if (CP_Input_KeyTriggered(KEY_4))
		player_use_consumable_slot(&g_pl1, 3);

	// Slot Hotkeys
	if (CP_Input_KeyTriggered(KEY_X))
		player_activate_slot(&g_pl1, 0);
	if (CP_Input_KeyTriggered(KEY_C))
		player_activate_slot(&g_pl1, 1);
	if (CP_Input_KeyTriggered(KEY_V))
		player_activate_slot(&g_pl1, 2);

	// Activate all Powerups with E
	if (CP_Input_KeyTriggered(KEY_E))
	{
		int n = powerup_activate_all_non_frenzy(&g_pl1.inv);
		if (n > 0)
		{
			int pts = n * 20;
			score_add(&g_score, pts);

			score_popup_spawn(g_pl1.player_body.pos_on_screen.x,g_pl1.player_body.pos_on_screen.y,pts);
		}
		player_recompute_mods(&g_pl1);
	}

	// Activate Frenzy
	if (CP_Input_KeyTriggered(KEY_Q))
	{
		if (g_combo.frenzy_awarded)
		{
			player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f);
			score_on_frenzy(&g_score); //+400 on score
			score_popup_spawn(g_pl1.player_body.pos_on_screen.x,g_pl1.player_body.pos_on_screen.y,400);
		}
	}

	if (CP_Input_KeyTriggered(KEY_F3))
	{
		dev_mode = !dev_mode;
	}

	//DEV MODE keys
	if (dev_mode) {   // or: if (dev_mode == 1)
		// Config Keys

		if (CP_Input_KeyTriggered(KEY_F2))
		{
			g_ai_status = !g_ai_status;
		}
		if (CP_Input_KeyTriggered(KEY_Z))
		{
			g_JP_combo = !g_JP_combo;
		}
		if (CP_Input_KeyTriggered(KEY_F1))
		{
			g_isDebug = !g_isDebug;
		}
		if (CP_Input_KeyDown(KEY_EQUAL))
		{
			respawn();
		}
		if (CP_Input_KeyDown(KEY_BACKSLASH))
		{
			spawnEnemy();
		}
		if (CP_Input_KeyDown(KEY_M))
		{
			timer_reset(&g_shake_timer);
		}
		if (CP_Input_KeyTriggered(KEY_BACKSPACE))
		{
			g_ai_status = !g_ai_status;
		}
		if (CP_Input_KeyTriggered(KEY_0)) {
			g_pl1.hurtbox.curHP = 0;
		}

		// Power-up Config
		if (CP_Input_KeyTriggered(KEY_5))
		{
			player_activate_powerup(&g_pl1, PU_ONE_HIT_WONDER, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_6))
		{
			player_activate_powerup(&g_pl1, PU_ARMS_NEVER_TIRED, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_7))
		{
			player_activate_powerup(&g_pl1, PU_FURTHER_KNOCKBACK, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_8))
		{
			player_activate_powerup(&g_pl1, PU_INVINCIBLE, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_9))
		{
			player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f); // exclusive
		}

		// Config add Consumables to Slot
		if (CP_Input_KeyTriggered(KEY_SEMICOLON))
		{
			player_add_consumable(&g_pl1, CON_MEDPACK);
		}

		if (CP_Input_KeyTriggered(KEY_APOSTROPHE))
		{
			player_add_consumable(&g_pl1, CON_DAMAGE_PILL);
		}

		// Config to Add Powerups into slot
		if (CP_Input_KeyTriggered(KEY_H))
		{
			powerup_grant_unactivated(&g_pl1.inv, PU_ARMS_NEVER_TIRED, 5.0f);
		}

		if (CP_Input_KeyTriggered(KEY_J))
		{
			powerup_grant_unactivated(&g_pl1.inv, PU_ONE_HIT_WONDER, 5.0f);
		}

		if (CP_Input_KeyTriggered(KEY_K))
		{
			powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
		}

		if (CP_Input_KeyTriggered(KEY_L))
		{
			powerup_grant_unactivated(&g_pl1.inv, PU_INVINCIBLE, 5.0f);
		}

		// config spawn powerup at cursor
		if (CP_Input_KeyTriggered(KEY_R))
		{
			loot_spawn_at_cursor_world(&g_loot, PU_ONE_HIT_WONDER, 5.0f, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_T))
		{
			loot_spawn_at_cursor_world(&g_loot, PU_ARMS_NEVER_TIRED, 6.0f, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_Y))
		{
			loot_spawn_at_cursor_world(&g_loot, PU_FURTHER_KNOCKBACK, 5.0f, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_U))
		{
			loot_spawn_at_cursor_world(&g_loot, PU_INVINCIBLE, 5.0f, g_offset.x, g_offset.y);
		}

		// config spawn consumable at cursor
		if (CP_Input_KeyTriggered(KEY_I))
		{
			loot_spawn_consumable_at_cursor_world(&g_loot, CON_MEDPACK, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_O))
		{
			loot_spawn_consumable_at_cursor_world(&g_loot, CON_DAMAGE_PILL, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_P))
		{
			loot_spawn_consumable_at_cursor_world(&g_loot, CON_WATER_BOTTLE, g_offset.x, g_offset.y);
		}
	}
}
void world_physic_update() {
	if (g_pl1.is_alive && g_hit_bool == FALSE)
	{
		//timer_update(&narration_delay_timer);
		timer_update(&Global_Timer);
		camera_update(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, (float)(MAXGRID_J * GRID_WIDTH), (float)(MAXGRID_I * GRID_HEIGHT));
		player_control();
		difficulty_update();
		spawn_update();

		if (g_leave == 0 && timer_update(&leave_timer));

		// update player
		player_update(&g_pl1);
		env_collision();

		float dt = CP_System_GetDt();

		//score update
		score_popup_update(dt);

		// advance loot timers and handle auto-pickup
		loot_update_all(&g_loot, dt, &g_pl1);

		// update chests (hold F, open, spawn drops)
		chest_update_all(&g_chests, dt, &g_loot);

		combo_update(&g_combo, dt); // update combo

		// decrement popup
		if (g_combo_popup_t > 0.0f)
		{
			g_combo_popup_t -= dt;
			if (g_combo_popup_t < 0.0f)
				g_combo_popup_t = 0.0f;
		}

		// check collision for hitboxes and hurtboxes
		for (int i = 0; i < enArrsize; ++i)
		{

			int enemy_on_grid = on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, enemyArr[i].body.pos.x, enemyArr[i].body.pos.y);
			if (!enemy_on_grid)
			{
				enemy_destroy(&enemyArr[i]);
				continue;	//Zejin
			}

			for (int hb = 0; hb < 3; ++hb)
			{
				int enemy_hit = 0;
				// scenario 0 : player hit zombie, scenario 1: zombie hit player
				enemy_hit = HB_collision_check(&g_pl1.hitbox[hb], &enemyArr[i].body, &enemyArr[i].hurt_box, 0); // check if player hits enemies

				// if enemy is hit then launch the enemy.
				if (enemy_hit)
				{
					blood_effect.position.x = enemyArr[i].body.pos.x;
					blood_effect.position.y = enemyArr[i].body.pos.y;

					particleSystem_spawn(&blood_effect, 400, 0.0f, 0.0f);
					sound_play_spam(2);
					

					enemyArr[i].body.acceleration = CP_Vector_Zero();
					enemyArr[i].body.velocity = CP_Vector_Zero();
					enemyArr[i].ai_status = 0; // disable AI
					enemyArr[i].body.is_moving = 0;

					// Modified by zejin to add multiplier on velocity
					// new direction
					float forceX = (CP_Input_GetMouseX() - enemyArr[i].body.pos_on_screen.x);
					float forceY = (CP_Input_GetMouseY() - enemyArr[i].body.pos_on_screen.y);
					CP_Vector dir = CP_Vector_Normalize(CP_Vector_Set(forceX, forceY)); // direction

					// knockback multiplier from player.c (1.0f in no power-up)
					float kb = g_pl1.mod_knockback_mult;

					// impulse (how far youre sending em' flying)
					CP_Vector impulse = CP_Vector_Set(dir.x * g_pl1.hitbox[hb].force * kb,
						dir.y * g_pl1.hitbox[hb].force * kb);

					if (!enemyArr[i].body.is_static)
					{

						enemyArr[i].body.velocity = impulse;
						enemyArr[i].body.state = LAUNCHED;
						enemyArr[i].body.cur_co_drag = enemyArr[i].body.ini_co_drag * 0.02f;
						enemyArr[i].body.launched_time = 0.001f;
						enemyArr[i].bump_scored = 0;
						enemyArr[i].body.bump_chain_step = 0;	//NEW
					}

					is_Hit_HUB(&enemyArr[i].hurt_box, &g_pl1.hitbox[hb]);
				}
			}

			if (!g_pl1.is_dashing && !g_pl1.invincible && !enemyArr[i].is_dying /*no damage when invincible*/)
			{
				HB_collision_check(&enemyArr[i].hit_box, &g_pl1.player_body, &g_pl1.hurtbox, 1);
			} // check if enemy hits player

			if (!g_pl1.is_dashing)
			{
				entity_collision_check(&g_pl1.player_body, &enemyArr[i].body, 0);
			}

			//check if zombies collide - steven's
			//for (int j = i + 1/*to compare 2 enemies*/; j < enArrsize; ++j) {
			//	if (enemyArr[i].is_alive && enemyArr[j].is_alive) {
			//		if (enemyArr[i].body.state == LAUNCHED || enemyArr[j].body.state == LAUNCHED) {
			//			// if one of the entity is launched then do dynamic collision else normal static
			//			enemy_collision_check(&enemyArr[i], &enemyArr[j], 1);
			//		}
			//		else {
			//			entity_collision_check(&enemyArr[i].body, &enemyArr[j].body, 0);
			//		}
			//	}
			//}

			// check if the zombies collide	- zejin's code
			for (int j = i + 1; j < enArrsize; ++j)
			{
				if (enemyArr[i].is_alive && enemyArr[j].is_alive)
				{
					if (enemyArr[i].body.state == LAUNCHED || enemyArr[j].body.state == LAUNCHED)
					{
						// --- remember flags BEFORE collision check ---
						int was_coll_i = enemyArr[i].is_collided;
						int was_coll_j = enemyArr[j].is_collided;

						int hit = enemy_collision_check(&enemyArr[i], &enemyArr[j], 1);

						if (hit)
						{
							int now_coll_i = enemyArr[i].is_collided;
							int now_coll_j = enemyArr[j].is_collided;

							// Only count if someone JUST became collided this call
							int newly_bumped =
								(now_coll_i && !was_coll_i) ||
								(now_coll_j && !was_coll_j);

							if (newly_bumped)
							{
								int step_i = enemyArr[i].body.bump_chain_step;
								int step_j = enemyArr[j].body.bump_chain_step;

								int prev_max = (step_i > step_j) ? step_i : step_j;
								int step = prev_max + 1;    // 1, 2, 3, ...

								int pts = 50 * step;
								score_add(&g_score, pts);

								float sx = (enemyArr[i].body.pos_on_screen.x +
											enemyArr[j].body.pos_on_screen.x) * 0.5f;
								float sy = (enemyArr[i].body.pos_on_screen.y +
											enemyArr[j].body.pos_on_screen.y) * 0.5f;

								score_popup_spawn(sx, sy, pts);

								enemyArr[i].body.bump_chain_step = step;
								enemyArr[j].body.bump_chain_step = step;
							}
						}
					}
					else
					{
						entity_collision_check(&enemyArr[i].body, &enemyArr[j].body, 0);
					}
				}
			}

			// make zombies avoid or bounce of the wall
			int e_collisions_to_be_tested[18];
			int e_arraysize = find_surrounding_tiles(enemyArr[i].body.pos.x, enemyArr[i].body.pos.y, grid_collision_layer, e_collisions_to_be_tested);
			for (int h = 0; h < e_arraysize; ++h)
			{
				if (enemyArr[i].is_alive)
				{
					if (enemyArr[i].body.state == LAUNCHED)
					{
						entity_collision_check(&enemyArr[i].body, &collidables[e_collisions_to_be_tested[h]], 1);
					}
					else
					{
						entity_collision_check(&enemyArr[i].body, &collidables[e_collisions_to_be_tested[h]], 0);
					}
				}
			}

			// --- store old alive state and position BEFORE update ---
			uint8_t was_alive = (uint8_t)enemyArr[i].is_alive;
			float death_x = enemyArr[i].body.pos.x;
			float death_y = enemyArr[i].body.pos.y;

			enemy_update(&enemyArr[i], enemyArr);

			// kill detection AFTER update, but using pre-destroy position
			if (was_alive && !enemyArr[i].is_alive)
			{
				combo_on_kill(&g_combo);
				score_on_kill(&g_score, g_combo.count);

				loot_enemy_drop(&g_loot, g_pl1.player_body.pos);

				if (g_combo.count > 0)
				{
					g_combo_popup_value = g_combo.count;
					g_combo_popup_t = COMBO_POPUP_DURATION;
				}

				int mult = (g_combo.count > 0) ? g_combo.count : 1;
				int pts = BASE_KILL_POINTS * mult;

				float sx = death_x + g_offset.x;
				float sy = death_y + g_offset.y;
				score_popup_spawn(sx, sy, pts);

				//TUAN AUDIOS PLEZ THANKS
				if (g_combo.count % 6 == 0) {
					//ALL RIGHT!
				}
				else if (g_combo.count % 4 == 0) {
					//ONE MORE!
				}
			}

			// update the previous alive state
			g_enemy_prev_alive[i] = (uint8_t)enemyArr[i].is_alive;
		}

		particleSystem_update(&rain_puddle_effect);
		particleSystem_update(&blood_effect);

		// render
	}
		particleSystem_update(&g_pl1.player_frenzy_effect);
		particleSystem_update(&g_pl1.player_powerup_effect);
		particleSystem_update(&g_pl1.player_consume_effect);
		particleSystem_update(&rain_effect);
}

void world_update()
{
	if (g_leave == 1 || g_restart == 1 )
	{
		lerp = (leave_timer.max_time - leave_timer.current_time) / leave_timer.max_time;
	}
	else
	{
		lerp = leave_timer.current_time / leave_timer.max_time;
	}

	if (g_pl1.is_alive && CP_Input_KeyTriggered(KEY_ESCAPE))
	{
		g_paused = !g_paused;
	}

	if (narration_delay_timer.current_time >= (narration_delay_timer.max_time * 0.5f)) {
		if (!g_start) {
			//STARTUP AUDIO
			narrator_play_spam(CP_Random_RangeInt(3, 6));
			g_start = 1;
		}
	}

	// PAUSE - Zejin
	if (g_paused)
	{
		// draw current frame behind overlay (no simulation)
		render();

		ui_draw_pause_menu(lerp,&g_paused, &g_show_controls, &g_leave, &leave_timer, dev_mode);

		return; // don’t update game while paused
	}

	
	particle_manager_spawn();
	world_physic_update();
	if (!timer_update(&g_hit_timer)) {
		g_hit_bool = FALSE;
	}
;
	render();
	if (!g_pl1.is_alive)
	{
		if (timer_update(&death_timer)) {
			CP_Sound_StopGroup(CP_SOUND_GROUP_1);
			if (death_timer.current_time >= death_timer.max_time) {
			music_play(2);
			//GAME OVER
			narrator_play_spam(CP_Random_RangeInt(0, 2));
			}
		}
		ui_draw_gameover(lerp,
						 &Global_Timer,
						 &g_score,
						 &g_restart,
						 &g_leave,
						 &leave_timer, g_leaderboard_total_count);
		CP_Sound_SetGroupVolume(CP_SOUND_GROUP_1 ,CP_Math_LerpFloat(0 , CP_Sound_GetGroupVolume(CP_SOUND_GROUP_1),
			g_leave == 1 ? (leave_timer.max_time - leave_timer.current_time) / leave_timer.max_time : 1));
	}
}
void world_exit()
{
	memset(enemyArr, 0, sizeof(enemyArr));
	memset(aliveEnemies, 0, sizeof(aliveEnemies));
	memset(g_enemy_prev_alive, 0, sizeof(g_enemy_prev_alive));

	//Tuan REUTRN MAIN MNEU
	narrator_play_spam(CP_Random_RangeInt(7, 10));
}

//=====================================================


void ui_onscreen()
{
	// Settign strokes of entities (had to because when i added my powerup slots it made everything
	// THIN LOL -ZEJ

	CP_Settings_Stroke(CP_Color_CreateHex(black));
	CP_Settings_StrokeWeight(3.0f); // thickness for player/enemies
	CP_Settings_Fill(CP_Color_CreateHex(white));

	if (g_combo.count > 0)
	{
		char buf[64];
		sprintf_s(buf, sizeof(buf), "COMBO x%d (%.1fs)", g_combo.count, g_combo.time_left);
		CP_Settings_Fill(CP_Color_CreateHex(white));
		CP_Settings_TextSize(CP_Math_LerpFloat(40, 60, easeInExpo((g_combo.time_left / 3.5f))));
		CP_Font_Set(g_font);

		// anchor
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_MIDDLE);

		CP_Font_DrawTextBox(buf, (float)CP_System_GetWindowWidth() - 420.0f, 100.0f, 400.0f);
	}

	// combo popup
	if (g_combo_popup_t > 0.0f && g_combo_popup_value > 0 && g_pl1.is_alive)
	{
		float px = g_pl1.player_body.pos_on_screen.x;
		float py = g_pl1.player_body.pos_on_screen.y;

		float t = g_combo_popup_t / COMBO_POPUP_DURATION; // 1 → 0 over time
		float rise = 30.0f;								  // how far it floats up
		float y = py - 60.0f - (1.0f - t) * rise;
		int alpha = (int)(255 * t); // fade out

		char popup_buf[32];
		sprintf_s(popup_buf, sizeof(popup_buf), "x%d", g_combo_popup_value);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
		CP_Settings_TextSize(24);
		CP_Font_Set(g_font);
		CP_Settings_Fill(CP_Color_Create(255, 255, 0, alpha)); // yellow, fading

		CP_Font_DrawText(popup_buf, px, y);
	}

	if (dev_mode) {
		const float dev_x = CP_System_GetWindowWidth() * 0.5f;
		const float dev_y = 4.0f;

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);

		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 60));
		CP_Font_DrawText("DEV MODE - BETA TEST PRESS F1 FOR DEBUG", dev_x + 2, dev_y + 2);

		CP_Settings_Fill(CP_Color_Create(255, 240, 140, 120));
		CP_Font_DrawText("DEV MODE - BETA TEST PRESS F1 FOR DEBUG", dev_x, dev_y);
	}

	// Tuan do your sprite stuff here, alr gave you a condition and stuff - Zejin
	ui_draw_frenzy_banner(
		g_combo.frenzy_awarded,
		g_pl1.frenzy_active,
		&g_frenzy_blink_t);
}

void render()
{
	CP_Graphics_ClearBackground(CP_Color_CreateHex(black));
	if (CP_Random_RangeInt(0, 250) == 100) {
		timer_reset(&world_thunder_duration_timer);
	}

	float a;
	float r;
	float g;
	float b;

	float or = 0;
	float og = 0;
	float ob = 100;
	float oa = 150;

	if (timer_update(&world_thunder_duration_timer)) {
		r = CP_Math_LerpFloat(0, 255, (world_thunder_duration_timer.max_time - world_thunder_duration_timer.current_time) / world_thunder_duration_timer.max_time);
		g = CP_Math_LerpFloat(0, 255, (world_thunder_duration_timer.max_time - world_thunder_duration_timer.current_time) / world_thunder_duration_timer.max_time);
		b = CP_Math_LerpFloat(100, 255, (world_thunder_duration_timer.max_time - world_thunder_duration_timer.current_time) / world_thunder_duration_timer.max_time);
		a = CP_Math_LerpFloat(150, 255, (world_thunder_duration_timer.max_time - world_thunder_duration_timer.current_time) / world_thunder_duration_timer.max_time);

		timer_reset(&world_thunder_timer);
		ambience_play(2, FALSE);

	}
	else {
		a = oa;
		r = or;
		g = og;
		b = ob;
	}

	CP_Settings_Tint(CP_Color_Create((int)r, (int)g, (int)b, (int)a));
	//CP_Settings_Tint(CP_Color_Create(0, 0, CP_Math_LerpInt(0, 100, lerp), CP_Math_LerpInt(255, 150, lerp)));
	tile_grid_render(grid_sprite_layer, g_tilemap_map, 32, 32, 64, 64, 64, MAXGRID_I, MAXGRID_J, &g_offset, FALSE);

	CP_Settings_ImageMode(CP_POSITION_CENTER);

	if (g_isDebug)
	{
		render_grid();
	}


	particleSystem_render(&rain_puddle_effect, g_offset.x, g_offset.y);
	CP_Settings_NoTint();
	chest_render_all(&g_chests, g_offset.x, g_offset.y);
	loot_render_all(&g_loot, g_offset.x, g_offset.y);
	CP_Settings_Tint(CP_Color_Create((int)r, (int)g, (int)b, (int)a));
	// render alive enemies
	for (int i = 0; i < enArrsize; ++i)
	{
		if (enemyArr[i].is_alive)
		{
			enemy_render(&enemyArr[i]);

		}
		if (g_isDebug)
		{
			// player hurtbox
			CP_Settings_Fill(CP_Color_CreateHex(g_pl1.hurtbox.color));
			CP_Graphics_DrawCircle(g_pl1.hurtbox.body.pos_on_screen.x, g_pl1.hurtbox.body.pos_on_screen.y, g_pl1.hurtbox.body.diameter);

			// enemy hurtox
			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hurt_box.color));
			CP_Graphics_DrawCircle(enemyArr[i].hurt_box.body.pos_on_screen.x, enemyArr[i].hurt_box.body.pos_on_screen.y, enemyArr[i].hurt_box.body.diameter);
		}
	}


	// player always on top and rendering player
	if (g_pl1.is_alive)
	{
		g_pl1.player_frenzy_effect.position.x = g_pl1.player_body.pos.x - g_pl1.player_body.diameter / 2;
		g_pl1.player_frenzy_effect.position.y = g_pl1.player_body.pos.y - g_pl1.player_body.diameter / 2;
		g_pl1.player_powerup_effect.position.x = g_pl1.player_body.pos.x - g_pl1.player_body.diameter / 2;
		g_pl1.player_powerup_effect.position.y = g_pl1.player_body.pos.y - g_pl1.player_body.diameter / 2;
		g_pl1.player_consume_effect.position.x = g_pl1.player_body.pos.x - g_pl1.player_body.diameter / 2;
		g_pl1.player_consume_effect.position.y = g_pl1.player_body.pos.y - g_pl1.player_body.diameter / 2;
		particleSystem_render(&g_pl1.player_frenzy_effect, g_offset.x, g_offset.y);
		player_render(&g_pl1);
		particleSystem_render(&g_pl1.player_powerup_effect, g_offset.x, g_offset.y);
		particleSystem_render(&g_pl1.player_consume_effect, g_offset.x, g_offset.y);
	}
	particleSystem_render(&blood_effect, g_offset.x, g_offset.y);
	CP_Settings_Tint(CP_Color_Create((int)r, (int)g, (int)b, (int)a));
	particleSystem_render(&rain_effect, g_offset.x, g_offset.y);

	CP_Settings_Tint(CP_Color_Create(0, 0, 0, 0));

	ui_onscreen();
	//CP_Settings_Fill(CP_Color_Create(0,0,0,100));
	//CP_Settings_NoStroke();
	//CP_Graphics_DrawRectAdvanced(CP_System_GetWindowWidth()/2, CP_System_GetWindowHeight() - 50, CP_System_GetWindowWidth()/3, CP_System_GetWindowHeight()/6 + 70, 0, 45);
	ui_draw_top_hud(&g_score, &Level_Timer, g_Level);
	ui_draw_status_bar(&g_pl1);
	ui_draw_powerup_slots(&g_pl1);
	ui_draw_consumable_slots(&g_pl1);
	ui_draw_score_popups();

	if (g_isDebug)
	{
		// render player hitboxes on screen in debug
		for (int hb = 0; hb < 3; ++hb) {
			if (g_pl1.hitbox[hb].is_active && g_isDebug) {
				CP_Settings_RectMode(CP_POSITION_CENTER);
				CP_Settings_NoStroke();
				CP_Settings_Fill(CP_Color_CreateHex(g_pl1.hitbox[hb].color));
				CP_Graphics_DrawRect(g_pl1.hitbox[hb].body.pos_on_screen.x, g_pl1.hitbox[hb].body.pos_on_screen.y, g_pl1.hitbox[hb].body.area.x, g_pl1.hitbox[hb].body.area.y);
			}
		}
		ui_draw_debug_overlay(&g_pl1,
							  grid_pos_X, grid_pos_Y,
							  grid_total_width, grid_total_height,
							  g_ai_status);
		//enemy debug overlay
		for (int i = 0; i < enArrsize; ++i)
		{
			Enemy *e = &enemyArr[i];

			// Color logic
			CP_Color enemy_stat_color;
			if (!e->is_alive)
			{
				enemy_stat_color = CP_Color_CreateHex(red);
			}
			else if (e->body.state == LAUNCHED && e->is_collided)
			{
				enemy_stat_color = CP_Color_CreateHex(blue);
			}
			else if (e->body.state == LAUNCHED)
			{
				enemy_stat_color = CP_Color_CreateHex(green);
			}
			else
			{
				enemy_stat_color = CP_Color_CreateHex(black);
			}

			char enemyStats[256] = {0};
			sprintf_s(enemyStats, sizeof(enemyStats),
					  "Enemy %d:AI: %d | IsMoving: %d | IsCollided : %d | "
					  "CurDrag: %.2f | Vel(%.1f, %.1f) Acc(%.1f, %.1f) "
					  "State: %d | HP: %d | Active: %d",
					  i, e->ai_status, e->body.is_moving, e->is_collided,
					  e->body.cur_co_drag,
					  e->body.velocity.x, e->body.velocity.y,
					  e->body.acceleration.x, e->body.acceleration.y,
					  e->body.state,
					  (int)e->hurt_box.curHP,
					  e->body.is_active);

			CP_Settings_Fill(enemy_stat_color);
			CP_Settings_TextSize(15);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(enemyStats, 700.0f, (float)(i * 20) + 50.0f, 1000.0f);
		}
	}
		alpha_update(&g_alpha, g_alpha_flag, 2, 2);
		CP_Settings_NoStroke();
		CP_Settings_Fill(CP_Color_Create(0,0,0,g_alpha));
		CP_Graphics_DrawRect((float)CP_System_GetWindowWidth()/2.0f, (float)CP_System_GetWindowHeight()/2.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
}

void respawn()
{
	if (!g_pl1.is_alive)
		player_init(&g_pl1, CIRCLE, CP_Vector_Set(100.0f, 100.0f), p_maxSpeed, p_speedIncrease, p_drag, p_HP);
}

void spawn_update()
{
	if (!timer_update(&Spawn_Timer))
	{
		spawnEnemy();
		timer_reset(&Spawn_Timer);
	}
}

void spawnEnemy()
{
	for (int i = 0; i < enArrsize; ++i)
	{
		if (!enemyArr[i].is_alive)
		{

			float h_screen_width = ((float)CP_System_GetWindowWidth() + 1000.0f) * 0.5f;
			float h_screen_height = ((float)CP_System_GetWindowHeight() + 1000.0f) * 0.5f;

			float plPosx = g_pl1.player_body.pos.x;
			float plPosy = g_pl1.player_body.pos.y;

			float padding = 100.0f;

			float spwan_minX = plPosx - h_screen_width + padding;
			float spawn_maxX = plPosx + h_screen_width - padding;
			float spwan_minY = plPosy - h_screen_height + padding;
			float spawn_maxY = plPosy + h_screen_height - padding;

			float spawn_x = CP_Random_RangeFloat(spwan_minX, spawn_maxX);
			float spawn_y = CP_Random_RangeFloat(spwan_minY, spawn_maxY);
			CP_Vector spawn_pos = CP_Vector_Set(spawn_x, spawn_y);
			float spawn_dist_to_pl = CP_Vector_Distance(g_pl1.player_body.pos, spawn_pos);
			int width_larger = h_screen_width < h_screen_height;
			if (spawn_dist_to_pl < (width_larger) ? h_screen_width : h_screen_height)
			{
				// if spawn point is to the left
				if (CP_Vector_CrossProduct(g_pl1.player_body.pos, spawn_pos) > 0)
				{
					if (width_larger)
					{
						spawn_x -= h_screen_width;
						spawn_y -= h_screen_width;
					}
					else
					{
						spawn_x -= h_screen_height;
						spawn_y -= h_screen_height;
					}
				}
				// else if spawn point is on the right
				else if (CP_Vector_CrossProduct(g_pl1.player_body.pos, spawn_pos) < 0)
				{
					if (width_larger)
					{
						spawn_x += h_screen_width;
						spawn_y += h_screen_width;
					}
					else
					{
						spawn_x += h_screen_height;
						spawn_y += h_screen_height;
					}
				}
			}
			int rand_N = CP_Random_RangeInt(0, 100);
			if (g_Level > 2 && rand_N >= 0 && rand_N <= 10)
			{
				enemy_runner_init(&enemyArr[i], CP_Vector_Set(spawn_x, spawn_y), i);
			}
			else
			{
				enemy_zombie_init(&enemyArr[i], CP_Vector_Set(spawn_x, spawn_y), i);
			}
		}
	}
}

void render_grid()
{
	int max_i = MAXGRID_I;
	int max_j = MAXGRID_J;
	float g_w = GRID_WIDTH;
	float g_h = GRID_HEIGHT;
	// camera position is player for now. Thus uses the following code
	float camera_x = g_pl1.player_body.pos.x;
	float camera_y = g_pl1.player_body.pos.y;

	float camera_minX = camera_x - (float)CP_System_GetWindowWidth() * 0.5f;
	float camera_maxX = camera_x + (float)CP_System_GetWindowWidth() * 0.5f;

	float camera_minY = camera_y - (float)CP_System_GetWindowHeight() * 0.5f;
	float camera_maxY = camera_y + (float)CP_System_GetWindowHeight() * 0.5f;
	// on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, g_pl1.player_body.pos.x, g_pl1.player_body.pos.y);
	int start_j = (int)(CP_Math_ClampFloat(camera_minX, 0.0f, grid_total_width) / g_w) - 1;
	int end_j = (int)(CP_Math_ClampFloat(camera_maxX, 0.0f, grid_total_width) / g_w) + 1;
	int start_i = (int)(CP_Math_ClampFloat(camera_minY, 0.0f, grid_total_height) / g_h) - 1;
	int end_i = (int)(CP_Math_ClampFloat(camera_maxY, 0.0f, grid_total_height) / g_h) + 1;

	start_i = (start_i < 0) ? 0 : start_i;
	end_i = (end_i > max_i) ? max_i : end_i;
	start_j = (start_j < 0) ? 0 : start_j;
	end_j = (end_j > max_j) ? max_j : end_j;

	for (int i = start_i; i < end_i; ++i)
	{
		for (int j = start_j; j < end_j; ++j)
		{
			CP_Settings_Fill(CP_Color_CreateHex(transparent));
			CP_Settings_RectMode(CP_POSITION_CORNER);
			CP_Settings_Stroke(CP_Color_CreateHex(black));
			// CP_Graphics_DrawRect( grid_start_position.x + j * ( grid_width + padding ) , grid_start_position.y + i * (grid_height + padding),grid_width,grid_height);
			CP_Graphics_DrawRect((float)j * g_w + g_offset.x, (float)i * GRID_HEIGHT + g_offset.y, g_w, g_h);
		}
	}

	//
	// environment
	for (int i = 0; i < total_size_to_render; ++i)
	{
		int _index = r_grid_with_collision[i];
		int render_grid_i = _index / max_i;
		int render_grid_j = _index % max_i;
		int on_screen = 0;
		on_screen = (render_grid_i >= start_i && render_grid_i <= end_i &&
					 render_grid_j >= start_j && render_grid_j <= end_j)
						? 1
						: 0;
		// only render and update entity if on screen
		if (on_screen)
		{
			int _index_r1 = _index * 2;	   // first index
			int _index_r2 = _index_r1 + 1; // second index
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Settings_RectMode(CP_POSITION_CENTER);

			// update and draw first rect
			float x = collidables[_index_r1].pos_on_screen.x;
			float y = collidables[_index_r1].pos_on_screen.y;
			float w = collidables[_index_r1].area.x;
			float h = collidables[_index_r1].area.y;
			CP_Graphics_DrawRect(x + g_offset.x, y + g_offset.y, w, h);
			// update and draw second rect
			x = collidables[_index_r2].pos_on_screen.x;
			y = collidables[_index_r2].pos_on_screen.y;
			w = collidables[_index_r2].area.x;
			h = collidables[_index_r2].area.y;
			CP_Graphics_DrawRect(x + g_offset.x, y + g_offset.y, w, h);
		}

		// draw second rect
	}
}

void env_collision()
{

	int p_collisions_to_be_tested[18];
	int p_arraysize = find_surrounding_tiles(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, grid_collision_layer, p_collisions_to_be_tested);
	for (int h = 0; h < p_arraysize; ++h)
	{
		entity_collision_check(&g_pl1.player_body, &collidables[p_collisions_to_be_tested[h]], 0);
	}
}

void difficulty_update()
{
	if (timer_update(&Level_Timer))
	{
		int level_updated = 0;
		// after two minutes Level becomes 2
		if (((int)(Level_Timer.current_time / 20.0f) - g_Level) > 0 && g_Level <= 20)
		{
			level_updated = 1;
			++g_Level;
		}
		// refresh HP
		if (level_updated)
		{
			float e_HP = 2.0f * (float)g_Level;
			for (int e = 0; e < enArrsize; ++e)
			{
				if (enemyArr[e].is_alive && enemyArr[e].enemy_type == ET_ZOMBIE)
				{
					float last_max_HP = enemyArr[e].hurt_box.maxHP;
					enemyArr[e].hurt_box.initial_maxHP = e_HP;
					enemyArr[e].hurt_box.maxHP = e_HP;
					enemyArr[e].hurt_box.curHP = (enemyArr[e].hurt_box.curHP == last_max_HP) ? e_HP : enemyArr[e].hurt_box.curHP;
				}
			}

			chest_refresh_every_n_levels(
				&g_chests,
				g_Level,
				&g_chest_last_refresh_level,
				3, // levels per chest cycle
				g_pl1.player_body.pos,
				grid_total_width,
				grid_total_height,
				4 // chests per cycle
			);
		}
	}
}
void trigger_gameover() {
	inputbox_rect_init(&inputbox_gameover, g_font, (float)CP_System_GetWindowWidth() * 0.5f, (float)CP_System_GetWindowHeight() * 0.7f, 400.0f, 50.0f, 40.0f, 8, 1, blue);
}