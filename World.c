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

Timer leave_timer;

//PAUSE CHECK

ParticleSystem blood;
ParticleSystem rain;
ParticleSystem rain_puddle;

//global variable
static int g_paused = 0;
static int g_restart = 0;
static int g_win = 0;
static int g_leave = 0;
static int g_gameover = 0;
static int g_show_controls = 0;   //FOR CONTROLS IN DEV MODE

//enemy
Enemy enemyArr[MAX_ENEMIES];
int enArrsize = MAX_ENEMIES;
int aliveEnemies[MAX_ENEMIES];
int alive_enemies_count;

//lerp
float lerp;

// initial values
float p_maxSpeed = 300.0f, p_speedIncrease = 400.0f, p_drag = 60.0f, p_HP = 15.0f; //MAX = 15 (Zejin)
float e_maxSpeed = 150.0f, e_speedIncrease = 200.0f, e_drag = 60.0f, e_HP = 2.0f;


//level
int Level;
Timer Global_Timer;
Timer Level_Timer;
Timer Spawn_Timer;

void spawn_update();
void difficulty_update();

//tilemap
int grid_collision_layer[MAXGRID_I][MAXGRID_J];
//int collidable_index[];
Entity collidables[MAXGRID_I * MAXGRID_J * 2];
int r_grid_with_collision[MAXGRID_I * MAXGRID_J];
CP_Vector grid_sprite_layer[MAXGRID_I * MAXGRID_J];
int total_size_to_render;
float grid_total_width;
float grid_total_height;
float grid_pos_X;
float grid_pos_Y;


//declaration
void render();
void respawn();
//void spawnEnemy(struct Enemy* enemyarray, int arraySize);
void spawnEnemy();
void render_grid();
void env_collision();

//FRENZY BLINK TIMER
static float g_frenzy_blink_t = 0.0f;

//Frenzy Combo
static ComboTracker g_combo;
static uint8_t g_enemy_prev_alive[MAX_ENEMIES];

// Popup combo over player
static float g_combo_popup_t = 0.0f;
static int   g_combo_popup_value = 0;
static const float COMBO_POPUP_DURATION = 0.6f;  // seconds

//Scoreboard
Score g_score;

//Lootpool
static LootPool g_loot;

//Chests
static ChestPool g_chests;
static int g_chest_last_refresh_level = 0;

void world_init() {
	CP_Sound_StopGroup(CP_SOUND_GROUP_1);
	music_play(1);
	Level = 0;

	memset(g_enemy_prev_alive, 0, sizeof(g_enemy_prev_alive));
	
	Global_Timer = timer_init(0.0f, 99999.0f);
	Level_Timer = timer_init(0.0f,3600.0f);	// initialize the timer to be 1 hour
	Spawn_Timer = timer_init(0.0f,10.0f);
	leave_timer = timer_init(0.0f, 1.0f);
	//float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_total_width = MAXGRID_J * GRID_WIDTH;
	grid_total_height = MAXGRID_I * GRID_HEIGHT;
	//float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_pos_X = 0 + grid_total_width * 0.5f;
	//float grid_pos_Y = grid_start_position.y + grid.total_height * 0.5f;
	grid_pos_Y = 0 + grid_total_height * 0.5f;

	blood = particleSystem_initialized(0, 0, 100, 100, PARTICLE_BLOOD, 400, 2, 2, 2, 2, 1);
	rain = particleSystem_initialized(-200, -400, CP_System_GetWindowWidth() + 400, 20, PARTICLE_FALLING, 400, 1, 20, 3, 4, 0.5);
	rain_puddle = particleSystem_initialized(-200, 0, CP_System_GetWindowWidth() + 400, CP_System_GetWindowHeight(), PARTICLE_IDLE, 400, 10, 10, 2, 0.5, 0.5);


	g_ai_status = 1;
	g_isDebug = 0;

	total_size_to_render = load_level("map", &collidables, grid_collision_layer, r_grid_with_collision, grid_sprite_layer);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	camera_init();
	//when creating player look at this
	player_init(&g_pl1, CIRCLE, CP_Vector_Set(1000, 1000), p_maxSpeed, p_speedIncrease, p_drag, p_HP); 

	g_pl1.hurtbox.curHP = 3.0f;   // start at 3 HP, Max at p_HP (15) - Zejin

	// Clean slates
	powerup_slots_init(&g_pl1.inv);
	consumable_inv_init(&g_pl1.bag);
	score_init(&g_score);
	combo_init(&g_combo, 3.5f);  // 3.5 sec window per combo

	//loot
	loot_init(&g_loot);

	// chests
	chest_init(&g_chests);
	g_chest_last_refresh_level = 0;
	chest_spawn_random_batch(
		&g_chests,
		4,                            // how many chests per cycle
		g_pl1.player_body.pos,
		grid_total_width,
		grid_total_height,
		400.0f                        // min distance from player
	);

	// TEMP debug placement – tweak or replace later with level data
	chest_spawn(&g_chests, CP_Vector_Set(900.0f, 900.0f));
	chest_spawn(&g_chests, CP_Vector_Set(1200.0f, 1100.0f));
}

void particle_manager_spawn() {
	//
	particleSystem_spawn(&rain, 400, g_offset.x, g_offset.y);
	particleSystem_spawn(&rain_puddle, 400, g_offset.x, g_offset.y);
	//

}

void world_update() {

	if (g_leave == 1) {
		lerp = (leave_timer.max_time - leave_timer.current_time) / leave_timer.max_time;
	}
	else {
		lerp = leave_timer.current_time / leave_timer.max_time;

	}

	//Config Keys
	if (CP_Input_KeyTriggered(KEY_ESCAPE)) {
		g_paused = !g_paused;
	}

	// PAUSE - Zejin
	if (g_paused) {
		// draw current frame behind overlay (no simulation)
		render();

		ui_draw_pause_menu(lerp,
			&g_paused,
			&g_show_controls,
			&g_leave,
			&leave_timer);

		return; // don’t update game while paused
	}


	CP_Graphics_ClearBackground(CP_Color_CreateHex(white));
	if (g_pl1.is_alive) {
		difficulty_update();
		spawn_update();
		particle_manager_spawn();
		timer_update(&Global_Timer);

		//INPUTS


		if (CP_Input_KeyTriggered(KEY_F2)) {
			g_ai_status = !g_ai_status;
		}
		if (CP_Input_KeyTriggered(KEY_F1)) {
			g_isDebug = !g_isDebug;
		}
		if (CP_Input_KeyDown(KEY_EQUAL)) {
			respawn();
		}
		if (CP_Input_KeyDown(KEY_BACKSLASH)) {
			//spawnEnemy(&enemyArr,enArrsize);
			spawnEnemy();
		}
		if (CP_Input_KeyDown(KEY_M)) {
			timer_reset(&g_shake_timer);
		}
		if (CP_Input_KeyTriggered(KEY_BACKSPACE)) {
			g_ai_status = !g_ai_status;
		}

		//Consumables config
		if (CP_Input_KeyTriggered(KEY_1))  player_use_consumable_slot(&g_pl1, 0);
		if (CP_Input_KeyTriggered(KEY_2))  player_use_consumable_slot(&g_pl1, 1);
		if (CP_Input_KeyTriggered(KEY_3))  player_use_consumable_slot(&g_pl1, 2);
		if (CP_Input_KeyTriggered(KEY_4))  player_use_consumable_slot(&g_pl1, 3);

		//Power-up Config
		if (CP_Input_KeyTriggered(KEY_5)) {
			player_activate_powerup(&g_pl1, PU_ONE_HIT_WONDER, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_6)) {
			player_activate_powerup(&g_pl1, PU_ARMS_NEVER_TIRED, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_7)) {
			player_activate_powerup(&g_pl1, PU_FURTHER_KNOCKBACK, 5.0f);
		}
		if (CP_Input_KeyTriggered(KEY_8)) {
			player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f); // exclusive
		}

		//Config add Consumables to Slot
		if (CP_Input_KeyDown(KEY_I)) {
			player_add_consumable(&g_pl1, CON_MEDPACK);
		}

		if (CP_Input_KeyDown(KEY_O)) {
			player_add_consumable(&g_pl1, CON_DAMAGE_PILL);
		}

		//Config to Add Powerups into slot
		if (CP_Input_KeyDown(KEY_H)) {
			player_assign_slot(&g_pl1, 0, powerup_make_arms_never_tired(5.0f));
		}

		if (CP_Input_KeyDown(KEY_J)) {
			player_assign_slot(&g_pl1, 1, powerup_make_one_hit_wonder(6.0f));
		}

		if (CP_Input_KeyDown(KEY_K)) {
			player_assign_slot(&g_pl1, 2, powerup_make_further_knockback(7.0f));
		}

		//config spawn powerup at cursor
		if (CP_Input_KeyTriggered(KEY_R)) {
			loot_spawn_at_cursor_world(&g_loot, PU_ONE_HIT_WONDER, 5.0f, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_T)) {
			loot_spawn_at_cursor_world(&g_loot, PU_ARMS_NEVER_TIRED, 6.0f, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_Y)) {
			loot_spawn_at_cursor_world(&g_loot, PU_FURTHER_KNOCKBACK, 5.0f, g_offset.x, g_offset.y);
		}

		//config spawn consumable at cursor
		if (CP_Input_KeyTriggered(KEY_9)) {
			loot_spawn_consumable_at_cursor_world(&g_loot, CON_MEDPACK, g_offset.x, g_offset.y);
		}
		if (CP_Input_KeyTriggered(KEY_0)) {
			loot_spawn_consumable_at_cursor_world(&g_loot, CON_DAMAGE_PILL, g_offset.x, g_offset.y);
		}

		//Slot Hotkeys
		if (CP_Input_KeyTriggered(KEY_X)) player_activate_slot(&g_pl1, 0);
		if (CP_Input_KeyTriggered(KEY_C)) player_activate_slot(&g_pl1, 1);
		if (CP_Input_KeyTriggered(KEY_V)) player_activate_slot(&g_pl1, 2);

		// Activate all Powerups with E
		if (CP_Input_KeyTriggered(KEY_E)) {
			int n = powerup_activate_all_non_frenzy(&g_pl1.inv);
			if (n > 0) {
				score_add(&g_score, n * 20);
			}
			player_recompute_mods(&g_pl1);
		}

		//Activate Frenzy
		if (CP_Input_KeyTriggered(KEY_Q)) {
			if (g_combo.frenzy_awarded) {
				player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f);
				score_on_frenzy(&g_score); //+400 on score
			}
		}

		if (g_leave == 0 && timer_update(&leave_timer));

		//update player
		player_update(&g_pl1);
		env_collision();

		float dt = CP_System_GetDt();

		// advance loot timers and handle auto-pickup
		loot_update_all(&g_loot, dt, &g_pl1);

		// update chests (hold F, open, spawn drops)
		chest_update_all(&g_chests, dt, &g_loot);

		combo_update(&g_combo, dt, &g_pl1); //update combo

		//decrement popup
		if (g_combo_popup_t > 0.0f) {
			g_combo_popup_t -= dt;
			if (g_combo_popup_t < 0.0f)
				g_combo_popup_t = 0.0f;
		}

		//check collision for hitboxes and hurtboxes 
		for (int i = 0; i < enArrsize; ++i) {

			int enemy_on_grid = on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, enemyArr[i].body.pos.x, enemyArr[i].body.pos.y);
			if (!enemy_on_grid) {
				enemyArr[i].hurt_box.is_active = 0;
			}

			int enemy_hit = 0;
			//scenario 0 : player hit zombie, scenario 1: zombie hit player
			enemy_hit = HB_collision_check(&g_pl1.hitbox, &enemyArr[i].body, &enemyArr[i].hurt_box, 0);	//check if player hits enemies

			//if enemy is hit then launch the enemy.
			if (enemy_hit) {
				blood.position.x = enemyArr[i].body.pos.x;
				blood.position.y = enemyArr[i].body.pos.y;

				particleSystem_spawn(&blood, 400, 0, 0);


				enemyArr[i].body.acceleration = CP_Vector_Zero();
				enemyArr[i].body.velocity = CP_Vector_Zero();
				enemyArr[i].ai_status = 0;	//disable AI
				enemyArr[i].body.is_moving = 0;

				//Modified by zejin to add multiplier on velocity
				float forceX = (enemyArr[i].body.pos.x - g_pl1.hitbox.body.pos.x);
				float forceY = (enemyArr[i].body.pos.y - g_pl1.hitbox.body.pos.y);
				CP_Vector dir = CP_Vector_Normalize(CP_Vector_Set(forceX, forceY)); //direction 

				//knockback multiplier from player.c (1.0f in no power-up)
				float kb = g_pl1.mod_knockback_mult;

				//impulse (how far youre sending em' flying)
				CP_Vector impulse = CP_Vector_Set(dir.x * g_pl1.hitbox.force * kb,
					dir.y * g_pl1.hitbox.force * kb);

				if (!enemyArr[i].body.is_static) {

					enemyArr[i].body.velocity = impulse;
					enemyArr[i].body.state = LAUNCHED;
					enemyArr[i].body.launched_time = 0.001f;
				}

				is_Hit_HUB(&enemyArr[i].hurt_box, &g_pl1.hitbox);
			}

			if (!g_pl1.is_dashing) { HB_collision_check(&enemyArr[i].hit_box, &g_pl1.player_body, &g_pl1.hurtbox, 1); }	//check if enemy hits player}

			if (!g_pl1.is_dashing) { entity_collision_check(&g_pl1.player_body, &enemyArr[i].body, 0); }

			//check if the zombies collide
			for (int j = i + 1/*to compare 2 enemies*/; j < enArrsize; ++j) {
				if (enemyArr[i].is_alive && enemyArr[j].is_alive) {
					if (enemyArr[i].body.state == LAUNCHED || enemyArr[j].body.state == LAUNCHED) {
						// if one of the entity is launched then do dynamic collision else normal static
						enemy_collision_check(&enemyArr[i], &enemyArr[j], 1);
					}
					else {
						entity_collision_check(&enemyArr[i].body, &enemyArr[j].body, 0);
					}
				}
			}

			//make zombies avoid or bounce of the wall
			int e_collisions_to_be_tested[18];
			int e_arraysize = find_surrounding_tiles(enemyArr[i].body.pos.x, enemyArr[i].body.pos.y, grid_collision_layer, &e_collisions_to_be_tested);
			for (int h = 0; h < e_arraysize; ++h) {
				if (enemyArr[i].is_alive) {
					if (enemyArr[i].body.state == LAUNCHED) {
						entity_collision_check(&enemyArr[i].body, &collidables[e_collisions_to_be_tested[h]], 1);
					}
					else {
						entity_collision_check(&enemyArr[i].body, &collidables[e_collisions_to_be_tested[h]], 0);
					}
				}
			}

			enemy_update(&enemyArr[i], &enemyArr);
			//combo kill detection
			if (g_enemy_prev_alive[i] && !enemyArr[i].is_alive) {
				combo_on_kill(&g_combo);
				score_on_kill(&g_score, g_combo.count);

				//DROPS LOGIC
				CP_Vector base = g_pl1.player_body.pos;
				float ang = CP_Random_RangeFloat(0.0f, 2.0f * 3.1415926f);
				float dist = CP_Random_RangeFloat(40.0f, 120.0f); 
				CP_Vector drop_pos = CP_Vector_Set(base.x + cosf(ang) * dist, base.y + sinf(ang) * dist
				);

				//<40% powerup
				//40–80 consumable
				//>=80  nothing
				float kind_roll = CP_Random_RangeFloat(0.0f, 100.0f);

				if (kind_roll < 40.0f) {
					//POWERUP DROP (40% CHANCE)
					// Further KB 40%, Arms 40%, OHW 10%, 10% no drop inside this branch
					float r = CP_Random_RangeFloat(0.0f, 100.0f);

					if (r < 40.0f) {
						// Further Knockback 40%
						loot_spawn(&g_loot, PU_FURTHER_KNOCKBACK, 5.0f, drop_pos);
					}
					else if (r < 80.0f) {
						// Arms Never Tired 40%
						loot_spawn(&g_loot, PU_ARMS_NEVER_TIRED, 5.0f, drop_pos);
					}
					else if (r < 90.0f) {
						// One Hit Wonder 10%
						loot_spawn(&g_loot, PU_ONE_HIT_WONDER, 5.0f, drop_pos);
					}
					// r >= 90 no powerup
				}
				else if (kind_roll < 80.0f) {
					//CONSUMABLE DROP (40% CHANCE)
					float r = CP_Random_RangeFloat(0.0f, 100.0f);
					//50 50
					if (r < 50.0f) {
						// Medpack
						loot_spawn_consumable(&g_loot, CON_MEDPACK, drop_pos);
					}
					else {
						// Damage Pill
						loot_spawn_consumable(&g_loot, CON_DAMAGE_PILL, drop_pos);
					}
				}
				// kind_roll >= 80.0f -> no drop at all


				//popup duration
				if (g_combo.count > 0) {
					g_combo_popup_value = g_combo.count;
					g_combo_popup_t = COMBO_POPUP_DURATION;
				}
			}
			//update the previous alive state
			g_enemy_prev_alive[i] = (uint8_t)enemyArr[i].is_alive;
		}

		particleSystem_update(&rain_puddle);
		particleSystem_update(&blood);
		particleSystem_update(&rain);

		//render
		render();
	}
	else if(!g_pl1.is_alive) {
		// draw the current frame behind the overlay (no simulation)
		render();
		CP_Settings_Tint(CP_Color_Create(0, 0, 0, CP_Math_LerpInt(255, 50, lerp)));
		// overlay dim
		float w = CP_System_GetWindowWidth();
		float h = CP_System_GetWindowHeight();
		CP_Settings_NoStroke();
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 160));
		CP_Graphics_DrawRect(w * 0.5f, h * 0.5f, w, h);

		// title
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Font_DrawText("Game Over", w * 0.5f, h * 0.5f - 150);

		// Current Time
		char go_curtime[50] = { 0 }; 
		sprintf_s(go_curtime,50, "Current Time : %d",(int)Global_Timer.current_time);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Font_DrawText(go_curtime, w * 0.5f, h * 0.5f - 300);

		// Score
		char scbuf[32];
		sprintf_s(scbuf, 10, "%d", g_score.points);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
		CP_Settings_TextSize(50);
		CP_Font_Set(g_font);
		CP_Font_DrawText(scbuf, w * 0.5f, h * 0.5f - 250);

		//buttons (Tuan you do ur magic) - Zejin
		float bw = 260.0f, bh = 64.0f;
		float cx = w * 0.5f;
		float by1 = h * 0.5f - 40.0f;   // center Y Resume
		float by2 = h * 0.5f + 50.0f;   // center Y Main Menu

		if (ui_button(cx - bw * 0.5f, by1 - bh * 0.5f, bw, bh, "Respawn")) {
			timer_reset(&leave_timer);
			g_restart = 1;
		}
		if (ui_button(cx - bw * 0.5f, by2 - bh * 0.5f, bw, bh, "Main Menu")) {
			timer_reset(&leave_timer);
			g_leave = 1;
		}

		if (g_restart == 1 && !timer_update(&leave_timer)) {
			g_restart = 0;
			CP_Engine_SetNextGameStateForced(world_init, world_update, world_exit);
		}
		if (g_leave == 1 && !timer_update(&leave_timer)) {
			g_leave = 0;
			CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
		}

		// stop here so no timers/AI/physics update while gameover
		return;
	}
}
void world_exit() {
	memset(enemyArr, 0, sizeof(enemyArr));
	memset(aliveEnemies, 0, sizeof(aliveEnemies));
	memset(g_enemy_prev_alive, 0, sizeof(g_enemy_prev_alive));
}

//=====================================================

void render() {

	CP_Settings_Tint(CP_Color_Create(0, 0, CP_Math_LerpInt(0, 100, lerp), CP_Math_LerpInt(255, 150, lerp)));
	camera_update(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, MAXGRID_J * GRID_WIDTH, MAXGRID_I * GRID_HEIGHT);
	tile_grid_render(&grid_sprite_layer, g_tilemap_map, 32, 32, 64, 64, 64, MAXGRID_I, MAXGRID_J, &g_offset, FALSE);
	if (g_isDebug) {
		render_grid();
	}

	//Settign strokes of entities (had to because when i added my powerup slots it made everything
	//THIN LOL -ZEJ

	CP_Settings_Stroke(CP_Color_CreateHex(black));
	CP_Settings_StrokeWeight(3.0f);   //thickness for player/enemies
	CP_Settings_Fill(CP_Color_CreateHex(white));

	if (g_combo.count > 0) {
		char buf[64];
		sprintf_s(buf, sizeof(buf), "COMBO x%d (%.1fs)", g_combo.count, g_combo.time_left);

		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);

		// anchor
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);

		CP_Font_DrawTextBox(buf, 30, 300, 300);
	}

	//combo popup
	if (g_combo_popup_t > 0.0f && g_combo_popup_value > 0 && g_pl1.is_alive) {
		float px = g_pl1.player_body.pos_on_screen.x;
		float py = g_pl1.player_body.pos_on_screen.y;

		float t = g_combo_popup_t / COMBO_POPUP_DURATION;   // 1 → 0 over time
		float rise = 30.0f;                                 // how far it floats up
		float y = py - 60.0f - (1.0f - t) * rise;
		int alpha = (int)(255 * t);                         // fade out

		char popup_buf[32];
		sprintf_s(popup_buf, sizeof(popup_buf), "x%d", g_combo_popup_value);

		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
		CP_Settings_TextSize(24);
		CP_Font_Set(g_font);
		CP_Settings_Fill(CP_Color_Create(255, 255, 0, alpha)); // yellow, fading

		CP_Font_DrawText(popup_buf, px, y);
	}


	//DEV MODE TAG --REMOVE ON FINAL BUILD--
	const float dev_x = CP_System_GetWindowWidth() * 0.5f;
	const float dev_y = 4.0f; // slightly from top

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
	CP_Settings_TextSize(50);
	CP_Font_Set(g_font);

	// soft shadow
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 60));
	CP_Font_DrawText("DEV MODE - BETA TEST PRESS F1 FOR DEBUG", dev_x + 2, dev_y + 2);

	// main text (low opacity light yellow)
	CP_Settings_Fill(CP_Color_Create(255, 240, 140, 120));
	CP_Font_DrawText("DEV MODE - BETA TEST PRESS F1 FOR DEBUG", dev_x, dev_y);

	//QUICK INTRO IN START OF GAME
	const float intro_duration = 12.0f;
	float t = Level_Timer.current_time;

	if (t < intro_duration) {

		float w = CP_System_GetWindowWidth();
		float h = CP_System_GetWindowHeight();

		// global fade: quick fade-in at start, fade-out in last 3s
		float alpha_factor = 1.0f;
		if (t < 0.8f)                          // fade in first 0.8s
			alpha_factor = t / 0.8f;
		else if (t > intro_duration - 3.0f)    // fade out last 3s
			alpha_factor = (intro_duration - t) / 3.0f;

		if (alpha_factor < 0.0f) alpha_factor = 0.0f;
		if (alpha_factor > 1.0f) alpha_factor = 1.0f;
		int alpha = (int)(255 * alpha_factor);

		const char* line1 = "Night calls... Zombies are approaching...";
		const char* line2 = "And you only have a mere bat... (sigh)";
		const char* line3 = "Defeat as many and survive the night!";

		// when each line is allowed to appear
		float reveal1 = 0.0f;
		float reveal2 = 3.0f;
		float reveal3 = 6.0f;

		float cx = w * 0.5f;
		float cy = h * 0.28f;
		float line_h = 42.0f;   // spacing

		CP_Font_Set(g_font);
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
		CP_Settings_TextSize(36);

		// helper macro for shadow + main
	#define DRAW_LINE(text, x, y)                                  \
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha));         \
            CP_Font_DrawText(text, (x) + 3.0f, (y) + 3.0f);            \
            CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));   \
            CP_Font_DrawText(text, (x), (y));

		if (t >= reveal1) DRAW_LINE(line1, cx, cy);
		if (t >= reveal2) DRAW_LINE(line2, cx, cy + line_h);
		if (t >= reveal3) DRAW_LINE(line3, cx, cy + 2.0f * line_h);

	#undef DRAW_LINE
	}

	//Tuan do your sprite stuff here, alr gave you a condition and stuff - Zejin
	ui_draw_frenzy_banner(
		g_combo.frenzy_awarded,
		g_pl1.frenzy_active,
		&g_frenzy_blink_t
	);

	particleSystem_render(&rain_puddle, g_offset.x, g_offset.y);

	//render alive enemies
	for (int i = 0; i < enArrsize; ++i) {
		if (enemyArr[i].is_alive) {
			enemy_render(&enemyArr[i]);
		}
		if (g_isDebug) {
			//player hurtbox
			CP_Settings_Fill(CP_Color_CreateHex(g_pl1.hurtbox.color));
			CP_Graphics_DrawCircle(g_pl1.hurtbox.body.pos_on_screen.x, g_pl1.hurtbox.body.pos_on_screen.y, g_pl1.hurtbox.body.diameter);

			//enemy hurtox
			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hurt_box.color));
			CP_Graphics_DrawCircle(enemyArr[i].hurt_box.body.pos_on_screen.x, enemyArr[i].hurt_box.body.pos_on_screen.y, enemyArr[i].hurt_box.body.diameter);
		}
	}

	chest_render_all(&g_chests, g_offset.x, g_offset.y);
	loot_render_all(&g_loot, g_offset.x, g_offset.y);

	//player always on top and rendering player
	if (g_pl1.is_alive) {
		player_render(&g_pl1);
	}

	particleSystem_render(&blood, g_offset.x, g_offset.y);
	particleSystem_render(&rain, g_offset.x, g_offset.y);

	ui_draw_powerup_slots(&g_pl1);
	ui_draw_consumable_slots(&g_pl1);
	ui_draw_status_bar(&g_pl1);
	ui_draw_top_hud(&g_score, &Level_Timer, Level);

	if (g_isDebug) {

		char player_grid[50] = { 0 };
		if (on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, g_pl1.player_body.pos.x, g_pl1.player_body.pos.y)) {
			sprintf_s(player_grid, 50, "Grid Pos: %d:%d", grid_find_i(0.0f, MAXGRID_I, GRID_HEIGHT, g_pl1.player_body.pos.y)
				, grid_find_j(0.0f, MAXGRID_J, GRID_WIDTH, g_pl1.player_body.pos.x));
		}
		else {
			sprintf_s(player_grid, 50, "Player not on grid");
		}
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(player_grid, 30, 10, 300);

		char buffer[50] = { 0 };
		sprintf_s(buffer, 50, "Current HitboxTime: %.2f", g_pl1.hitbox.current_time);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(buffer, 30, 30, 300);

		char dt[50] = { 0 };
		sprintf_s(dt, 50, "Current DT: %.4f", CP_System_GetDt());
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(dt, 30, 50, 300);

		char playerState[50] = { 0 };
		sprintf_s(playerState, 50, "Player State: %d", g_pl1.player_body.state);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playerState, 30, 70, 300);

		char playerHP[50] = { 0 };
		sprintf_s(playerHP, 50, "Player HP: %d", (int)g_pl1.hurtbox.curHP);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playerHP, 30, 90, 300);

		char playerforce[50] = { 0 };
		sprintf_s(playerforce, 50, "Player Force: %.1f,%.1f", g_pl1.player_body.applied_force.x, g_pl1.player_body.applied_force.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playerforce, 30, 110, 300);

		char playerAcceleration[50] = { 0 };
		sprintf_s(playerAcceleration, 50, "Player Acceleration: %.1f,%.1f", g_pl1.player_body.acceleration.x, g_pl1.player_body.acceleration.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playerAcceleration, 30, 130, 300);

		char playervelo[50] = { 0 };
		sprintf_s(playervelo, 50, "Player Velocity: %.1f,%.1f", g_pl1.player_body.velocity.x, g_pl1.player_body.velocity.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playervelo, 30, 150, 300);

		//Modified by Zejin
		char playerCanAttack[128] = { 0 };
		sprintf_s(
			playerCanAttack, sizeof(playerCanAttack),
			"CanAttack: %d  curCD: %.2f  CD: %.2f  DMG: %.2f",
			g_pl1.can_attack,
			g_pl1.curattack_CD,
			g_pl1.attack_CD,
			g_pl1.hitbox.damage
		);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(playerCanAttack, 30, 170, 300);

		char global_ai[50] = { 0 };
		sprintf_s(global_ai, 50, "Global_AI: %d", g_ai_status);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(global_ai, 30, 190, 300);

		char pwr[250];
		float ohw_left = 0.0f, arms_left = 0.0f, frenzy_left = 0.0f, fknock_left = 0.0f;

		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!g_pl1.inv.slots[i].occupied) continue;
			PowerUp* it = &g_pl1.inv.slots[i].item;
			if (!it->active) continue;
			if (it->type == PU_ONE_HIT_WONDER)   ohw_left = it->time_left;
			if (it->type == PU_ARMS_NEVER_TIRED) arms_left = it->time_left;
			if (it->type == PU_FURTHER_KNOCKBACK) fknock_left = it->time_left;
			if (it->type == PU_FRENZY_MODE)      frenzy_left = it->time_left;
		}

		int s0occ = g_pl1.inv.slots[0].occupied;
		int s1occ = g_pl1.inv.slots[1].occupied;
		int s2occ = g_pl1.inv.slots[2].occupied;
		int s0act = s0occ ? g_pl1.inv.slots[0].item.active : 0;
		int s1act = s1occ ? g_pl1.inv.slots[1].item.active : 0;

		sprintf_s(pwr, sizeof(pwr),
			"PU: OHW %.1fs | ARMS %.1fs | F_K %.1fs\n"
			"S0 occ=%d act=%d |\n S1 occ=%d act=%d |\n S2 occ=%d",
			ohw_left, arms_left, fknock_left,
			s0occ, s0act, s1occ, s1act, s2occ);

		CP_Font_DrawTextBox(pwr, 30, 210, 520);

		//Frenzy State
		char frenz[64];
		sprintf_s(frenz, 50, "FRENZY: %s (%.1fs)",
			(g_pl1.frenzy_active ? "ACTIVATED" : "OFF"),
			g_pl1.frenzy_time_left);
		CP_Settings_Fill(CP_Color_CreateHex(black)); // dark red for off
		CP_Settings_TextSize(20);
		CP_Font_Set(g_font);
		CP_Font_DrawTextBox(frenz, 30, 300, 300);

		for (int i = 0; i < enArrsize; ++i) {

			//Color logic black if alive, red if dead
			CP_Color enemy_stat_color;
			if (!enemyArr[i].is_alive) {
				enemy_stat_color = CP_Color_CreateHex(red);// red when dead
			}
			else if (enemyArr[i].body.state == LAUNCHED && enemyArr[i].is_collided) {
				enemy_stat_color = CP_Color_CreateHex(blue);// blue when launched and collided
			}
			else if (enemyArr[i].body.state == LAUNCHED) {
				enemy_stat_color = CP_Color_CreateHex(green);// green when launched
			}
			else {
				enemy_stat_color = CP_Color_CreateHex(black);// black otherwise
			}

			char enemyStats[256] = { 0 };
			char stateText[48] = { 0 };

			// --- State logic ---
			sprintf_s(enemyStats, sizeof(enemyStats),
				"Enemy %d:AI: %d | IsMoving: %d | IsCollided : %d | CurDrag: %.2f | Vel(%.1f, %.1f) Acc(%.1f, %.1f) State: %d | HP: %d | Active: %d",
				i, enemyArr[i].ai_status, enemyArr[i].body.is_moving, enemyArr[i].is_collided,
				enemyArr[i].body.cur_co_drag, enemyArr[i].body.velocity.x, enemyArr[i].body.velocity.y,
				enemyArr[i].body.acceleration.x, enemyArr[i].body.acceleration.y,
				enemyArr[i].body.state,
				(int)enemyArr[i].hurt_box.curHP,
				enemyArr[i].body.is_active);

			CP_Settings_Fill(enemy_stat_color);
			CP_Settings_TextSize(20);
			CP_Font_Set(g_font);
			CP_Font_DrawTextBox(enemyStats, 900, (i * 20) + 50, 1000);
		}
	}
}

void respawn() {
	if (!g_pl1.is_alive) player_init(&g_pl1, CIRCLE, CP_Vector_Set(100.0f, 100.0f), p_maxSpeed, p_speedIncrease, p_drag, p_HP);
}

void spawn_update() {
	if (!timer_update(&Spawn_Timer)) {
		spawnEnemy();
		timer_reset(&Spawn_Timer);
	}
}

void spawnEnemy() {
	for (int i = 0; i < enArrsize; ++i) {
		if (!enemyArr[i].is_alive) {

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
			if (spawn_dist_to_pl < (width_larger) ? h_screen_width : h_screen_height) {
				//if spawn point is to the left
				if (CP_Vector_CrossProduct(g_pl1.player_body.pos, spawn_pos) > 0) {
					if (width_larger) { spawn_x -= h_screen_width; spawn_y -= h_screen_width; }
					else { spawn_x -= h_screen_height; spawn_y -= h_screen_height; }
				}
				//else if spawn point is on the right
				else if (CP_Vector_CrossProduct(g_pl1.player_body.pos, spawn_pos) < 0) {
					if (width_larger) { spawn_x += h_screen_width; spawn_y += h_screen_width; }
					else { spawn_x += h_screen_height; spawn_y += h_screen_height; }
				}
			}
			int rand_N = CP_Random_RangeInt(0, 100);
			if (rand_N >= 0 && rand_N <= 10) {
				enemy_runner_init(&enemyArr[i], CP_Vector_Set(spawn_x, spawn_y), i);
			}
			else{
				enemy_zombie_init(&enemyArr[i], CP_Vector_Set(spawn_x, spawn_y), i);
			}
		}
	}
}

void render_grid() {
	int max_i = MAXGRID_I;
	int max_j = MAXGRID_J;
	float g_w = GRID_WIDTH;
	float g_h = GRID_HEIGHT;
	//camera position is player for now. Thus uses the following code
	float camera_x = g_pl1.player_body.pos.x;
	float camera_y = g_pl1.player_body.pos.y;

	float camera_minX = camera_x - (float)CP_System_GetWindowWidth() * 0.5f;
	float camera_maxX = camera_x + (float)CP_System_GetWindowWidth() * 0.5f;

	float camera_minY = camera_y - (float)CP_System_GetWindowHeight() * 0.5f;
	float camera_maxY = camera_y + (float)CP_System_GetWindowHeight() * 0.5f;
	//on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, g_pl1.player_body.pos.x, g_pl1.player_body.pos.y);
	int start_j = (int)(CP_Math_ClampFloat(camera_minX, 0.0f, grid_total_width) / g_w) - 1;
	int end_j = (int)(CP_Math_ClampFloat(camera_maxX, 0.0f, grid_total_width) / g_w) + 1;
	int start_i = (int)(CP_Math_ClampFloat(camera_minY, 0.0f, grid_total_height) / g_h) - 1;
	int end_i = (int)(CP_Math_ClampFloat(camera_maxY, 0.0f, grid_total_height) / g_h) + 1;

	start_i = (start_i < 0) ? 0 : start_i;
	end_i = (end_i > max_i) ? max_i : end_i;
	start_j = (start_j < 0) ? 0 : start_j;
	end_j = (end_j > max_j) ? max_j : end_j;

	for (int i = start_i; i < end_i; ++i) {
		for (int j = start_j; j < end_j; ++j) {
			CP_Settings_Fill(CP_Color_CreateHex(transparent));
			CP_Settings_RectMode(CP_POSITION_CORNER);
			CP_Settings_Stroke(CP_Color_CreateHex(black));
			//CP_Graphics_DrawRect( grid_start_position.x + j * ( grid_width + padding ) , grid_start_position.y + i * (grid_height + padding),grid_width,grid_height);
			CP_Graphics_DrawRect(j * g_w + g_offset.x, i * GRID_HEIGHT + g_offset.y, g_w, g_h);
		}
	}

	//
	//environment
	for (int i = 0; i < total_size_to_render; ++i) {
		int _index = r_grid_with_collision[i];
		int render_grid_i = _index / max_i;
		int render_grid_j = _index % max_i;
		int on_screen = 0;
		on_screen = (render_grid_i >= start_i && render_grid_i <= end_i &&
					 render_grid_j >= start_j && render_grid_j <= end_j)? 1 : 0;
		//only render and update entity if on screen
		if (on_screen) {
			int _index_r1 = _index * 2;		//first index
			int _index_r2 = _index_r1 + 1;	//second index
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Settings_RectMode(CP_POSITION_CENTER);

			//update and draw first rect
			int x = collidables[_index_r1].pos_on_screen.x;
			int y = collidables[_index_r1].pos_on_screen.y;
			int w = collidables[_index_r1].area.x;
			int h = collidables[_index_r1].area.y;
			CP_Graphics_DrawRect(x + g_offset.x, y + g_offset.y, w, h);
			//update and draw second rect
			x = collidables[_index_r2].pos_on_screen.x;
			y = collidables[_index_r2].pos_on_screen.y;
			w = collidables[_index_r2].area.x;
			h = collidables[_index_r2].area.y;
			CP_Graphics_DrawRect(x + g_offset.x, y + g_offset.y, w, h);
		}

		//draw second rect
	}
}

void env_collision() {

	int p_collisions_to_be_tested[18];
	int p_arraysize = find_surrounding_tiles(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, grid_collision_layer, &p_collisions_to_be_tested);
	for (int h = 0; h < p_arraysize; ++h) {
		entity_collision_check(&g_pl1.player_body, &collidables[p_collisions_to_be_tested[h]], 0);
	}
}

void difficulty_update() {
	if (timer_update(&Level_Timer)) {
		int level_updated = 0;
		//after two minutes Level becomes 2
		if (Level == 0 && Level_Timer.current_time >= 10.0f) {
			level_updated = 1;
			Level = 1;
			e_HP = 3.0f;
		}
		else if (Level == 1 && Level_Timer.current_time >= 30.0f) {
			level_updated = 1;
			Level = 2;
			e_HP = 4.0f;
		}
		else if (Level == 2 && Level_Timer.current_time >= 40.0f) {
			level_updated = 1;
			Level = 3;
			e_HP = 5.0f;
		}
		else if (Level == 3 && Level_Timer.current_time >= 120.0f) {
			g_win = 1;
		}
		if (level_updated) {
			for (int e = 0; e < enArrsize; ++e) {
				if (enemyArr[e].is_alive) {
					float last_max_HP = enemyArr[e].hurt_box.maxHP;
					enemyArr[e].hurt_box.initial_maxHP = e_HP;
					enemyArr[e].hurt_box.maxHP = e_HP;
					enemyArr[e].hurt_box.curHP = (enemyArr[e].hurt_box.curHP == last_max_HP) ? e_HP : enemyArr[e].hurt_box.curHP;
				}
			}

			chest_refresh_every_n_levels(
				&g_chests,
				Level,
				&g_chest_last_refresh_level,
				3,                          // levels per chest cycle
				g_pl1.player_body.pos,
				grid_total_width,
				grid_total_height,
				4                           // chests per cycle
			);
		}
	}
}