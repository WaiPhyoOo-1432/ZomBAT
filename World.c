#include "util.h"
#include "collision.h"
#include "entity.h"
#include "hb.h"
#include "player.h"
#include "enemy.h"
#include "world.h"
#include "camera.h"
#include "audio.h"

struct Player g_pl1;
struct Enemy enemyArr[15];
int enArrsize = sizeof(enemyArr) / sizeof(enemyArr[0]);

CP_Font font;
int isDebug = 0;
float p_maxSpeed = 200.0f, p_speedIncrease = 500.0f, p_drag = 5.0f, p_HP = 3.0f;
float e_maxSpeed = 200.0f, e_speedIncrease = 200.0f, e_drag = 0.8f, e_HP = 2.0f;

int grid_collision_layer[MAXGRID_I][MAXGRID_J];
//int collidable_index[];
struct Entity collidables[MAXGRID_I * MAXGRID_J * 2];
int grid_with_collision[MAXGRID_I * MAXGRID_J];
int total_size;

void render();
void respawn();
//void spawnEnemy(struct Enemy* enemyarray, int arraySize);
void spawnEnemy();

//AI Status
BOOL ai_status;

void world_init() {
	ai_status = 1; //AI on at launch
	font = CP_Font_Load("Assets/PixelAE_Regular.ttf");

	total_size = load_level("Hello", collidables, grid_collision_layer,grid_with_collision);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	camera_init();
	//when creating player look at this
	player_init(&g_pl1, CIRCLE, CP_Vector_Set(100.0f, 100.0f), p_maxSpeed, p_speedIncrease, p_drag, p_HP);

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
		isDebug = !isDebug;
	}
	if (CP_Input_KeyDown(KEY_Q)) {
		CP_Engine_Terminate();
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

	//update player
	player_update(&g_pl1);

	float dt = CP_System_GetDt();
	CP_Vector playerPos = g_pl1.player_body.pos;

	//check collision for hitboxes and hurtboxes
	for (int i = 0; i < enArrsize; ++i) {
		HB_collision_check(&g_pl1.hitbox, &enemyArr[i].body, &enemyArr[i].hurt_box);	//check if player hits enemies
		HB_collision_check(&enemyArr[i].hit_box, &g_pl1.player_body, &g_pl1.hurtbox);	//check if enemy hits player
		for (int j = i + 1/*to compare 2 enemies*/; j < enArrsize; ++j) {
			if (enemyArr[i].is_alive && enemyArr[j].is_alive && &enemyArr[i] != &enemyArr[j]) {
				//enemy_stun_on_collision(&enemyArr[i], &enemyArr[j]); //Stun (Zejin)
				entity_collision_check(&enemyArr[i].body, &enemyArr[j].body);
			}
		}
		entity_collision_check(&enemyArr[i].hit_box, &g_pl1.player_body);

		CP_Vector enemyPos = enemyArr[i].body.pos;

		// squared distance (faster, no sqrt unless you want it)
		float dx = playerPos.x - enemyPos.x;
		float dy = playerPos.y - enemyPos.y;
		float d2 = dx * dx + dy * dy;

		// squared thresholds
		float detect2 = enemyArr[i].detect_radius * enemyArr[i].detect_radius;
		float lose2 = enemyArr[i].lose_radius * enemyArr[i].lose_radius;

		//blind vs alerted
		if (!enemyArr[i].alerted) {
			//become alerted if player is close enough
			if (d2 <= detect2) enemyArr[i].alerted = 1;
		}
		else {
			//stay alerted; chase until player is far enough away
			if (d2 > lose2) enemyArr[i].alerted = 0;
		}

		//AI CD
		float curHP = enemyArr[i].hurt_box.curHP;
		int   wasHit = (curHP + 1e-4f) < enemyArr[i].last_HP;
		enemyArr[i].last_HP = curHP;
		if (wasHit) {
			enemyArr[i].ai_cd.max_time = 3.0f;
			timer_reset(&enemyArr[i].ai_cd);
		}
		int cooldownActive = timer_update(&enemyArr[i].ai_cd);

		//Only chase if: AI on, alerted, not cooling down, not launched
		if (ai_status && enemyArr[i].alerted && !cooldownActive && enemyArr[i].body.state != LAUNCHED) {
			const float move_speed = 100.0f;
			enemy_chase_vel(&enemyArr[i], playerPos, move_speed, 25.0f, dt);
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
	//render alive enemies
	for (int i = 0; i < enArrsize; ++i) {
		if (enemyArr[i].is_alive) {
			enemy_render(&enemyArr[i]);
		}
		if (isDebug) {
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

			//enemy hirtox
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

	if (isDebug) {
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

		char playerCanAttack[50] = { 0 };
		sprintf_s(playerCanAttack, 50, "Player CanAttack: %.d, Player AttackCD: %.2f", g_pl1.can_attack,g_pl1.curattack_CD);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerCanAttack, 30, 170, 300);

		char AI_STATUS[50] = { 0 };
		sprintf_s(AI_STATUS, 50, "AI STATUS: %s", (ai_status) ? "ON" : "OFF");
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(AI_STATUS, 30, 190, 300);

		for (int i = 0; i < enArrsize; ++i) {

			//Color logic black if alive, red if dead
			CP_Color isEnemy_alive= enemyArr[i].is_alive
				? CP_Color_CreateHex(black)     // red when alive
				: CP_Color_CreateHex(red);  // black or dark gray when dead

			char enemyStats[256] = { 0 };
			char stateText[48] = { 0 };

			// --- State logic ---
			if (enemyArr[i].body.state == LAUNCHED) {
				float stunRemain = enemyArr[i].body.launched_time;
				if (stunRemain < 0.0f) stunRemain = 0.0f;
				sprintf_s(stateText, sizeof(stateText), "Stunned %.1fs", stunRemain);
			}
			else if (enemyArr[i].ai_cd.start && enemyArr[i].ai_cd.current_time < enemyArr[i].ai_cd.max_time) {
				float cdRemain = enemyArr[i].ai_cd.max_time - enemyArr[i].ai_cd.current_time;
				if (cdRemain < 0.0f) cdRemain = 0.0f;
				sprintf_s(stateText, sizeof(stateText), "Recover %.1fs", cdRemain);
			}
			else {
				const char* chaseState = enemyArr[i].alerted ? "Chasing" : "Idle";
				sprintf_s(stateText, sizeof(stateText), "%s", chaseState);
			}

			sprintf_s(enemyStats, sizeof(enemyStats),
				"Enemy %d: Vel(%.1f, %.1f) Acc(%.1f, %.1f) State: %s | HP: %d | Active: %d",
				i,
				enemyArr[i].body.velocity.x, enemyArr[i].body.velocity.y,
				enemyArr[i].body.acceleration.x, enemyArr[i].body.acceleration.y,
				stateText,
				(int)enemyArr[i].hurt_box.curHP,
				enemyArr[i].body.is_active);

			CP_Settings_Fill(isEnemy_alive);
			CP_Settings_TextSize(20);
			CP_Font_Set(font);
			CP_Font_DrawTextBox(enemyStats, 1000, (i * 20) + 100, 600);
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

void update_position() {

}