#include "util.h"
#include "Collision.h"
#include "Entity.h"
#include "hb.h"
#include "Player.h"
#include "Enemy.h"
#include "World.h"

struct Player pl1;
struct Enemy enemyArr[15];
int enArrsize = sizeof(enemyArr) / sizeof(enemyArr[0]);

CP_Font font;
int isDebug = 0;

float p_maxSpeed = 150.0f, p_speedIncrease = 200.0f, p_drag = 1.8f, p_HP = 3.0f;
float e_maxSpeed = 200.0f, e_speedIncrease = 200.0f, e_drag = 0.8f, e_HP = 3.0f;

void render();
void checkHBCollision(struct hitbox* hib, struct hurtbox* hub);
void respawn();
//void spawnEnemy(struct Enemy* enemyarray, int arraySize);
void spawnEnemy();

void world_init() {
	font = CP_Font_Load("Assets/PixelAE_Regular.ttf");
	
	//when creating player look at this
	initializePlayer(&pl1, circle, CP_Vector_Set(100.0f, 100.0f),p_maxSpeed,p_speedIncrease,p_drag,p_HP);
	
	//initialize Enemy
	for (int i = 0; i < enArrsize; ++i) {
		float padding = 100.0f;
		float x = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowWidth() - padding);
		float y = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowHeight() - padding);
		initializeEnemy(&enemyArr[i],circle,CP_Vector_Set(x,y),e_maxSpeed,e_speedIncrease,e_drag,e_HP);
	}
	//initializeEnemy(&enemy, circle, CP_Vector_Set(800, 450), 200.0f, 200.0f, 2.0f);
}
void world_update() {
	CP_Graphics_ClearBackground(CP_Color_CreateHex(white));
	//user inputs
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
	//look here when u code player
	updatePlayer(&pl1);

	//check collision for hitboxes and hurtboxes
	//for (int i = 0; i < enArrsize; ++i) {

	//	for (int j = i + 1; j < enArrsize; ++j) {
	//		int intersect = interSectCircleToCircle(enemyArr[i].Bod.pos.x, enemyArr[i].Bod.pos.y, enemyArr[i].Bod.diameter,
	//												enemyArr[j].Bod.pos.x, enemyArr[j].Bod.pos.y, enemyArr[j].Bod.diameter);
	//		//bodies intersect
	//		if (intersect) 
	//		{
	//			CollisionResolveCTC(&enemyArr[i],&enemyArr[j]);
	//		}
	//	}

	//	checkHBCollision(&pl1.hitbox,&enemyArr[i].Bod, &enemyArr[i].hurtbox);	//check if player hits enemies
	//	checkHBCollision(&enemyArr[i].hitbox, &pl1.PlayerBod , &pl1.hurtbox);
	//	updateEnemy(&enemyArr[i]);
	//}

	//checkHBCollision(&pl1.hitbox, &enemy.Bod, &enemy.hurtbox);	//check if player hits enemies
	//checkHBCollision(&enemy.hitbox, &pl1.PlayerBod , &pl1.hurtbox);
	//updateEnemy(&enemy);

	//render
	render();
}
void world_exit() {
	CP_Font_Free(font);
}

//=====================================================

void render() {
	//render alive enemies
	for (int i = 0; i < enArrsize; ++i) {
		if (enemyArr[i].isAlive) {
			renderEnemy(&enemyArr[i]);
		}
		if (isDebug) {
			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hurtbox.color));
			CP_Graphics_DrawCircle(enemyArr[i].hurtbox.body.pos.x, enemyArr[i].hurtbox.body.pos.y, enemyArr[i].hurtbox.body.diameter);

			CP_Settings_Fill(CP_Color_CreateHex(enemyArr[i].hitbox.color));
			CP_Graphics_DrawCircle(enemyArr[i].hitbox.body.pos.x, enemyArr[i].hitbox.body.pos.y, enemyArr[i].hitbox.body.diameter);
		}
	}

	/*if (enemy.isAlive) {
		renderEnemy(&enemy);
	}
	if (isDebug) {
		CP_Settings_Fill(CP_Color_CreateHex(enemy.hurtbox.color));
		CP_Graphics_DrawCircle(enemy.hurtbox.body.pos.x, enemy.hurtbox.body.pos.y, enemy.hurtbox.body.diameter);

		CP_Settings_Fill(CP_Color_CreateHex(enemy.hitbox.color));
		CP_Graphics_DrawCircle(enemy.hitbox.body.pos.x, enemy.hitbox.body.pos.y, enemy.hitbox.body.diameter);
	}*/

	//player always on top and rendering player
	if (pl1.isAlive) {
		renderPlayer(&pl1);
	}

	if (isDebug) {
		CP_Settings_Fill(CP_Color_CreateHex(pl1.hurtbox.color));
		CP_Graphics_DrawCircle(pl1.hurtbox.body.pos.x, pl1.hurtbox.body.pos.y, pl1.hurtbox.body.diameter);

		char buffer[50] = { 0 };
		sprintf_s(buffer, 50, "Current HitboxTime: %.2f", pl1.hitbox.currenttime);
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
		sprintf_s(playerState, 50, "Player State: %d", pl1.PlayerBod.state);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerState, 30, 70, 300);

		char playerHP[50] = { 0 };
		sprintf_s(playerHP, 50, "Player HP: %d", (int)pl1.hurtbox.curHP);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerHP, 30, 90, 300);

		char playerAcceleration[50] = { 0 };
		sprintf_s(playerAcceleration, 50, "Player Acceleration: %.1f,%.1f", pl1.PlayerBod.acceleration.x,pl1.PlayerBod.acceleration.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playerAcceleration, 30, 110, 300);

		char playervelo[50] = { 0 };
		sprintf_s(playervelo, 50, "Player Velocity: %.1f,%.1f", pl1.PlayerBod.velocity.x, pl1.PlayerBod.velocity.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(playervelo, 30, 130, 300);

		//enemy delete later
		/*char enemyState[50] = { 0 };
		sprintf_s(enemyState, 50, "Player State: %d", enemy.Bod.state);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(enemyState, 1400, 70, 300);

		char enemyHP[50] = { 0 };
		sprintf_s(enemyHP, 50, "Enemy HP: %d", (int)enemy.hurtbox.curHP);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(enemyHP, 1400, 90, 300);

		char enemyAcceleration[50] = { 0 };
		sprintf_s(enemyAcceleration, 50, "Enemy Acceleration: %.1f,%.1f", enemy.Bod.acceleration.x, enemy.Bod.acceleration.y);
		CP_Settings_Fill(CP_Color_CreateHex(black));
		CP_Settings_TextSize(20);
		CP_Font_Set(font);
		CP_Font_DrawTextBox(enemyAcceleration, 1400, 110, 300);*/
	}
}

void checkHBCollision(struct hitbox* hib, struct Entity* victimBody,struct hurtbox* hub) {
	int intersect = 0;
	switch (hib->body.shapeType)
	{
	case rectangle: {
		if (hib->isActive && hub->isActive) {
			intersect = (interSectRectToCircle(hib->body.pos.x, hib->body.pos.y, hib->body.area.x, hib->body.area.y, hub->body.pos.x, hub->body.pos.y, hub->body.diameter));
			//if hitbox is in active frame and hurtbox can be hit
		}
		break;
	}
	case circle: {
		if (hib->isActive && hub->isActive) {
			intersect = interSectCircleToCircle(hib->body.pos.x,hib->body.pos.y,hib->body.diameter,hub->body.pos.x, hub->body.pos.y, hub->body.diameter);
			//if hitbox is in active frame and hurtbox can be hit
		}
		break;
	}
	default:
		break;
	}
	if ((hib->state == Active) && (hub->canBehit) && intersect) {
		isHitHUB(hub, victimBody ,hib);
	}
}

void respawn() {
	if (!pl1.isAlive) initializePlayer(&pl1, circle, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY()), p_maxSpeed, p_speedIncrease, p_drag, p_HP);
}

void spawnEnemy() {
	for (int i = 0; i < enArrsize; ++i) {

		float padding = 100.0f;
		float x = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowWidth() - padding);
		float y = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowHeight() - padding);

		if (!enemyArr[i].isAlive) {
			//initializeEnemy(&enemyArr[i], circle, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY()), 200.0f, 200.0f, 2.0f);
			initializeEnemy(&enemyArr[i], circle, CP_Vector_Set(x, y), e_maxSpeed, e_speedIncrease, e_drag, e_HP);
			break;
		}
	}
}

//void spawnEnemy(struct Enemy* enemyarray,int arraySize) {
//	for (int i = 0; i < arraySize; ++i) {
//		if (!enemyarray[i]->isAlive) {
//			initializeEnemy(&enemyarray[i], circle, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY()), 200.0f, 200.0f, 2.0f);
//		}
//	}
//}