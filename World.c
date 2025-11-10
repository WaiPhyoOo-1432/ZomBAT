#include "util.h"
#include "collision.h"
#include "entity.h"
#include "hb.h"
#include "player.h"
#include "enemy.h"
#include "world.h"
#include "camera.h"
#include "audio.h"
#include "menu.h"

struct Player g_pl1;
struct Enemy enemyArr[15];
int enArrsize = sizeof(enemyArr) / sizeof(enemyArr[0]);

CP_Font font;
int g_isDebug;
float p_maxSpeed = 300.0f, p_speedIncrease = 500.0f, p_drag = 20.0f, p_HP = 999.0f;
float e_maxSpeed = 200.0f, e_speedIncrease = 200.0f, e_drag = 20.0f, e_HP = 4.0f;

int grid_collision_layer[MAXGRID_I][MAXGRID_J];
//int collidable_index[];
struct Entity collidables[MAXGRID_I * MAXGRID_J * 2];
int grid_with_collision[MAXGRID_I * MAXGRID_J];
int total_size;
float grid_total_width;
float grid_total_height;
float grid_pos_X;
float grid_pos_Y;


void render();
void respawn();
//void spawnEnemy(struct Enemy* enemyarray, int arraySize);
void spawnEnemy();
void render_grid();

//AI Status
BOOL ai_status;

void world_init() {
	//float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_total_width = MAXGRID_J * GRID_WIDTH;
	grid_total_height = MAXGRID_I * GRID_HEIGHT;
	//float grid_pos_X = grid_start_position.x + grid.total_width * 0.5f;
	grid_pos_X = 0 + grid_total_width * 0.5f;
	//float grid_pos_Y = grid_start_position.y + grid.total_height * 0.5f;
	grid_pos_Y = 0 + grid_total_height * 0.5f;


	g_ai_status = 1;
	g_isDebug = 0;
	ai_status = 1; //AI on at launch
	font = CP_Font_Load("Assets/PixelAE_Regular.ttf");

	total_size = load_level("Hello", collidables, grid_collision_layer,grid_with_collision);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	camera_init();
	//when creating player look at this
	player_init(&g_pl1, CIRCLE, CP_Vector_Set(100.0f, 100.0f), p_maxSpeed, p_speedIncrease, p_drag, p_HP);

	// Clean slate
	powerup_slots_init(&g_pl1.inv);

	/*TEMP STORE OF THESE 2 POWERUPS IN POWERUPSLOTS*/
	/// Slot 0: OHW (inactive)
	g_pl1.inv.slots[0].occupied = 1;
	g_pl1.inv.slots[0].item = powerup_make_one_hit_wonder(5.0f);
	g_pl1.inv.slots[0].item.active = 0;
	g_pl1.inv.slots[0].item.time_left = g_pl1.inv.slots[0].item.duration;

	// Slot 1: Arms (inactive)
	g_pl1.inv.slots[1].occupied = 1;
	g_pl1.inv.slots[1].item = powerup_make_arms_never_tired(8.0f);
	g_pl1.inv.slots[1].item.active = 0;
	g_pl1.inv.slots[1].item.time_left = g_pl1.inv.slots[1].item.duration;

	// Slot 2 intentionally empty
	
	//initialize Enemy
	for (int i = 0; i < enArrsize; ++i) {
		float padding = 100.0f;
		float x = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowWidth() - padding);
		float y = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowHeight() - padding);
		enemy_init(&enemyArr[i], CIRCLE, CP_Vector_Set(x, y), e_maxSpeed, e_speedIncrease, e_drag, e_HP);
	}
}

void world_update() {
	CP_Graphics_ClearBackground(CP_Color_CreateHex(white));
	//user inputs
	if (CP_Input_KeyTriggered(KEY_F2)) {
		ai_status = !ai_status;
	}
	if (CP_Input_KeyTriggered(KEY_F1)) {
		g_isDebug = !g_isDebug;
	}
	if (CP_Input_KeyDown(KEY_Q)) {
		CP_Engine_SetNextGameState(menu_start,menu_update,menu_exit);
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

	//Power-up hotkeys
	if (CP_Input_KeyTriggered(KEY_2)) {
		player_activate_powerup(&g_pl1, PU_ONE_HIT_WONDER, 5.0f);
	}
	if (CP_Input_KeyTriggered(KEY_3)) {
		player_activate_powerup(&g_pl1, PU_ARMS_NEVER_TIRED, 5.0f);
	}
	if (CP_Input_KeyTriggered(KEY_4)) {
		player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f); // exclusive
	}
	//Active all Powerups with E
	if (CP_Input_KeyTriggered(KEY_E)) {
		powerup_activate_all_non_frenzy(&g_pl1.inv);
		player_recompute_mods(&g_pl1);
	}

	//update player
	player_update(&g_pl1);

	float dt = CP_System_GetDt();

	//check collision for hitboxes and hurtboxes 
	for (int i = 0; i < enArrsize; ++i) {
		int enemy_hit = 0;
		//scenario 0 : player hit zombie, scenario 1: zombie hit player
		enemy_hit = HB_collision_check(&g_pl1.hitbox, &enemyArr[i].body, &enemyArr[i].hurt_box,0);	//check if player hits enemies

		//if enemy is hit then launch the enemy.
		if (enemy_hit) { 
			enemyArr[i].body.acceleration = CP_Vector_Zero();
			enemyArr[i].body.velocity = CP_Vector_Zero();
			enemyArr[i].ai_status = 0;	//disable AI
			enemyArr[i].body.is_moving = 0;

			float forceX = (enemyArr[i].body.pos.x - g_pl1.hitbox.body.pos.x);
			float forceY = (enemyArr[i].body.pos.y - g_pl1.hitbox.body.pos.y);
			CP_Vector forceDirection = CP_Vector_Normalize(CP_Vector_Set(forceX, forceY));
			CP_Vector acceleratedForce = CP_Vector_Set(forceDirection.x * g_pl1.hitbox.force, forceDirection.y * g_pl1.hitbox.force);

			//apply force and add launched time;
			if (!enemyArr[i].body.is_static) {
				enemyArr[i].body.velocity = acceleratedForce;
				enemyArr[i].body.state = LAUNCHED;
				enemyArr[i].body.launched_time = 0.001f;
			}

			is_Hit_HUB(&enemyArr[i].hurt_box, &g_pl1.hitbox);
		}

		HB_collision_check(&enemyArr[i].hit_box, &g_pl1.player_body, &g_pl1.hurtbox, 1);	//check if enemy hits player

		//check if the zombies collide
		for (int j = i + 1/*to compare 2 enemies*/; j < enArrsize; ++j) {
			if (enemyArr[i].is_alive && enemyArr[j].is_alive && &enemyArr[i] != &enemyArr[j]) {
				if (enemyArr[i].body.state == LAUNCHED || enemyArr[j].body.state == LAUNCHED) {
					int ent_overlap = entity_collision_check(&enemyArr[i].body, &enemyArr[j].body, 1);
					if (ent_overlap) {
						if (enemyArr[i].body.state == LAUNCHED && enemyArr[j].body.state != LAUNCHED) {
							enemyArr[j].body.cur_co_drag = enemyArr[j].body.ini_co_drag * 0.02f;
							enemyArr[j].is_collided = 1;
							enemyArr[j].body.state = LAUNCHED;
							enemyArr[j].body.launched_time = 0.001f;
						}
						else if (enemyArr[j].body.state == LAUNCHED && enemyArr[i].body.state != LAUNCHED) {
							enemyArr[i].body.cur_co_drag = enemyArr[i].body.ini_co_drag * 0.02f;
							enemyArr[i].is_collided = 1;
							enemyArr[i].body.state = LAUNCHED;
							enemyArr[i].body.launched_time = 0.001f;
						}
					}
				}
				else {
					entity_collision_check(&enemyArr[i].body, &enemyArr[j].body, 0);
				}
			}
		}
		// integrate AFTER steering
		enemy_update(&enemyArr[i]);
	}
	//render
	render();
}
void world_exit() {
	CP_Font_Free(font);
}

//=====================================================

void render() {

	camera_update(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y);
	if (g_isDebug) {
		render_grid();
	}
	//Settign strokes of entities (had to because when i added my powerup slots it made everything
	//THIN LOL -ZEJ
	CP_Settings_Stroke(CP_Color_CreateHex(black));
	CP_Settings_StrokeWeight(3.0f);   //thickness for player/enemies
	CP_Settings_Fill(CP_Color_CreateHex(white));

	//render alive enemies
	for (int i = 0; i < enArrsize; ++i) {
		if (enemyArr[i].is_alive) {
			enemy_render(&enemyArr[i]);
		}
		if (g_isDebug) {
			//environment
			for (int i = 0; i < total_size; ++i) {
				int _index = grid_with_collision[i];
				int _index_r1 = _index * 2;		//first index
				int _index_r2 = _index_r1 + 1;	//second index
				CP_Settings_Fill(CP_Color_CreateHex(white));
				CP_Settings_RectMode(CP_POSITION_CENTER);

				//update and draw first rect
				entity_update(&collidables[_index_r1]);
				int x = collidables[_index_r1].pos_on_screen.x;
				int y = collidables[_index_r1].pos_on_screen.y;
				int w = collidables[_index_r1].area.x;
				int h = collidables[_index_r1].area.y;
				CP_Graphics_DrawRect(x, y, w, h);
				//update and draw second rect
				entity_update(&collidables[_index_r2]);
				x = collidables[_index_r2].pos_on_screen.x;
				y = collidables[_index_r2].pos_on_screen.y;
				w = collidables[_index_r2].area.x;
				h = collidables[_index_r2].area.y;
				CP_Graphics_DrawRect(x, y, w, h);

				//draw second rect
			}
			//player hurtbox
			CP_Settings_Fill(CP_Color_CreateHex(g_pl1.hurtbox.color));
			CP_Graphics_DrawCircle(g_pl1.hurtbox.body.pos_on_screen.x, g_pl1.hurtbox.body.pos_on_screen.y, g_pl1.hurtbox.body.diameter);

			//enemy hurtox
			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hurt_box.color));
			CP_Graphics_DrawCircle(enemyArr[i].hurt_box.body.pos_on_screen.x, enemyArr[i].hurt_box.body.pos_on_screen.y, enemyArr[i].hurt_box.body.diameter);

			//enemy hitbox
			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hit_box.color));
			CP_Graphics_DrawCircle(enemyArr[i].hit_box.body.pos_on_screen.x, enemyArr[i].hit_box.body.pos_on_screen.y, enemyArr[i].hit_box.body.diameter);
		}
	}
	//player always on top and rendering player
	if (g_pl1.is_alive) {
		player_render(&g_pl1);
	}

	const float w = CP_System_GetWindowWidth();
	const float h = CP_System_GetWindowHeight();
	const int   slots_to_show = 3;
	const float slot_size = 70.0f;
	const float gap = 10.0f;

	const float total_w = slots_to_show * slot_size + (slots_to_show - 1) * gap;
	const float start_x = (w - total_w) * 0.5f + slot_size * 0.5f;
	const float y = h - 60.0f;

	CP_Font_Set(font);
	CP_Settings_Stroke(CP_Color_CreateHex(0x222222));
	CP_Settings_StrokeWeight(3.0f);

	for (int i = 0; i < slots_to_show; ++i) {
		float x = start_x + i * (slot_size + gap);

		const PowerUpSlot* s = &g_pl1.inv.slots[i];
		int   occ = s->occupied;
		int   act = occ ? s->item.active : 0;
		float tleft = occ ? s->item.time_left : 0.0f;
		const char* name = occ ? powerup_type_name(s->item.type) : "Empty";

		// Fill color
		CP_Color col = CP_Color_CreateHex(0xDDDDDD);
		if (occ && !act) col = CP_Color_CreateHex(0xBBBBBB);
		if (occ && act) col = CP_Color_CreateHex(0x88EE88);

		// Filled square
		CP_Settings_Fill(col);
		CP_Graphics_DrawRect(x, y, slot_size, slot_size);

		// Border (NoFill -> DrawRect)
		CP_Settings_NoFill();
		CP_Graphics_DrawRect(x, y, slot_size, slot_size);

		// Name inside
		CP_Settings_Fill(CP_Color_CreateHex(0x000000));
		CP_Settings_TextSize(16);
		CP_Font_DrawTextBox(name, x - slot_size * 0.45f, y - 8.0f, (int)(slot_size * 0.9f));

		// Time left if active
		if (occ && act) {
			char buf[32];
			sprintf_s(buf, sizeof(buf), "%.1fs", tleft);
			CP_Settings_TextSize(14);
			CP_Font_DrawTextBox(buf, x - slot_size * 0.45f, y + slot_size * 0.15f, (int)(slot_size * 0.9f));
		}
	}

	// Restore for entities after UI
	CP_Settings_Stroke(CP_Color_CreateHex(black));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_CreateHex(white));

	// Set font
	CP_Font_Set(font);

	for (int i = 0; i < slots_to_show; ++i) {
		float x = start_x + i * (slot_size + gap);

		const PowerUpSlot* s = &g_pl1.inv.slots[i];
		int   occupied = s->occupied;
		int   active = occupied ? s->item.active : 0;
		float tleft = occupied ? s->item.time_left : 0.0f;
		const char* name = occupied ? powerup_type_name(s->item.type) : "Empty";

		// Slot color
		CP_Color col = CP_Color_CreateHex(0xDDDDDD);
		if (occupied && !active) col = CP_Color_CreateHex(0xBBBBBB);
		if (occupied && active) col = CP_Color_CreateHex(0x88EE88);

		// Draw filled box
		CP_Settings_Fill(col);
		CP_Graphics_DrawRect(x, y, slot_size, slot_size);

		// Draw border (this replaces DrawRectOutline)
		CP_Settings_NoFill();
		CP_Graphics_DrawRect(x, y, slot_size, slot_size);

		// Restore FILL for name
		CP_Settings_Fill(CP_Color_CreateHex(0x000000));
		CP_Settings_TextSize(16);
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);

		// Draw powerup name
		CP_Font_DrawText(name, x + slot_size * 0.0f, y + slot_size * 0.1f);

		// Draw time left if active
		if (occupied && active) {
			char buf[32];
			sprintf_s(buf, sizeof(buf), "%.1fs", tleft);
			CP_Settings_TextSize(14);
			CP_Font_DrawText(buf, x, y + slot_size * 0.4f);
		}

		// Reset alignment back to normal
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
	}

	// Restore entity stroke/fill so your player/enemy outlines stay thick
	CP_Settings_Stroke(CP_Color_CreateHex(black));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_CreateHex(white));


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
		CP_Font_Set(font);
		CP_Font_DrawTextBox(player_grid, 30, 10, 300);

		char buffer[50] = { 0 };
		sprintf_s(buffer, 50, "Current HitboxTime: %.2f", g_pl1.hitbox.current_time);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(buffer, 30, 30, 300);

		char dt[50] = { 0 };
		sprintf_s(dt, 50, "Current DT: %.4f", CP_System_GetDt());
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(dt, 30, 50, 300);

		char playerState[50] = { 0 };
		sprintf_s(playerState, 50, "Player State: %d", g_pl1.player_body.state);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerState, 30, 70, 300);

		char playerHP[50] = { 0 };
		sprintf_s(playerHP, 50, "Player HP: %d", (int)g_pl1.hurtbox.curHP);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerHP, 30, 90, 300);

		char playerforce[50] = { 0 };
		sprintf_s(playerforce, 50, "Player Force: %.1f,%.1f", g_pl1.player_body.applied_force.x, g_pl1.player_body.applied_force.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerforce, 30, 110, 300);

		char playerAcceleration[50] = { 0 };
		sprintf_s(playerAcceleration, 50, "Player Acceleration: %.1f,%.1f", g_pl1.player_body.acceleration.x, g_pl1.player_body.acceleration.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerAcceleration, 30, 130, 300);

		char playervelo[50] = { 0 };
		sprintf_s(playervelo, 50, "Player Velocity: %.1f,%.1f", g_pl1.player_body.velocity.x, g_pl1.player_body.velocity.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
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
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerCanAttack, 30, 170, 300);

		char global_ai[50] = { 0 };
		sprintf_s(global_ai, 50, "Global_AI: %d",g_ai_status);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(global_ai, 30, 190, 300);

		char pwr[200];
		float ohw_left = 0.0f, arms_left = 0.0f, frenzy_left = 0.0f;

		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!g_pl1.inv.slots[i].occupied) continue;
			PowerUp* it = &g_pl1.inv.slots[i].item;
			if (!it->active) continue;
			if (it->type == PU_ONE_HIT_WONDER)   ohw_left = it->time_left;
			if (it->type == PU_ARMS_NEVER_TIRED) arms_left = it->time_left;
			if (it->type == PU_FRENZY_MODE)      frenzy_left = it->time_left;
		}

		int s0occ = g_pl1.inv.slots[0].occupied;
		int s1occ = g_pl1.inv.slots[1].occupied;
		int s2occ = g_pl1.inv.slots[2].occupied;
		int s0act = s0occ ? g_pl1.inv.slots[0].item.active : 0;
		int s1act = s1occ ? g_pl1.inv.slots[1].item.active : 0;

		sprintf_s(pwr, sizeof(pwr),
			"PU: OHW %.1fs | ARMS %.1fs | FRENZY %.1fs | Exclusive=%d | \n"
			"S0 occ=%d act=%d |\n S1 occ=%d act=%d |\n S2 occ=%d",
			ohw_left, arms_left, frenzy_left, g_pl1.frenzy_active,
			s0occ, s0act, s1occ, s1act, s2occ);

		CP_Font_DrawTextBox(pwr, 30, 210, 520);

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
			CP_Font_Set(font);
			CP_Font_DrawTextBox(enemyStats, 600, (i * 20) + 50, 1000);
		}
	}
}

void respawn() {
	if (!g_pl1.is_alive) player_init(&g_pl1, CIRCLE, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY()), p_maxSpeed, p_speedIncrease, p_drag, p_HP);
}

void spawnEnemy() {
	for (int i = 0; i < enArrsize; ++i) {

		float padding = 100.0f;
		float x = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowWidth() - padding);
		float y = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowHeight() - padding);

		if (!enemyArr[i].is_alive) {
			//initializeEnemy(&enemyArr[i], circle, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY()), 200.0f, 200.0f, 2.0f);
			enemy_init(&enemyArr[i], CIRCLE, CP_Vector_Set(x, y), e_maxSpeed, e_speedIncrease, e_drag, e_HP);
			break;
		}
	}
}

void render_grid() {
	//camera position is player for now. Thus uses the following code
	float camera_x = g_pl1.player_body.pos.x;
	float camera_y = g_pl1.player_body.pos.y;

	float camera_minX = camera_x - (float)CP_System_GetWindowWidth() * 0.5f;
	float camera_maxX = camera_x + (float)CP_System_GetWindowWidth() * 0.5f;

	float camera_minY = camera_y - (float)CP_System_GetWindowHeight() * 0.5f;
	float camera_maxY = camera_y + (float)CP_System_GetWindowHeight() * 0.5f;
	//on_grid(grid_pos_X, grid_pos_Y, grid_total_width, grid_total_height, g_pl1.player_body.pos.x, g_pl1.player_body.pos.y);
	int start_j = (int)(CP_Math_ClampFloat(camera_minX, 0.0f, grid_total_width) / GRID_WIDTH) - 1;
	int end_j	= (int)(CP_Math_ClampFloat(camera_maxX, 0.0f, grid_total_width) / GRID_WIDTH) + 1;  
	int start_i	= (int)(CP_Math_ClampFloat(camera_minY, 0.0f, grid_total_height)/ GRID_HEIGHT) - 1;
	int end_i	= (int)(CP_Math_ClampFloat(camera_maxY, 0.0f, grid_total_height)/ GRID_HEIGHT) + 1;

	start_i = (start_i < 0) ? 0 : start_i;
	end_i = (end_i > MAXGRID_I) ? MAXGRID_I : end_i;
	start_j = (start_j < 0) ? 0 : start_j;
	end_j = (end_j > MAXGRID_J) ? MAXGRID_J : end_j;

	for (int i = start_i; i < end_i; ++i) {
		for (int j = start_j; j < end_j; ++j) {
			CP_Settings_Fill(CP_Color_CreateHex(transparent));
			CP_Settings_RectMode(CP_POSITION_CORNER);
			CP_Settings_Stroke(CP_Color_CreateHex(black));
			//CP_Graphics_DrawRect( grid_start_position.x + j * ( grid_width + padding ) , grid_start_position.y + i * (grid_height + padding),grid_width,grid_height);
			CP_Graphics_DrawRect(j * GRID_WIDTH + g_offset.x, i * GRID_HEIGHT + g_offset.y, GRID_WIDTH, GRID_HEIGHT);

		}
	}
}