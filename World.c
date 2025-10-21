#include "util.h"
#include "Entity.h"
#include "hb.h"
#include "Player.h"
#include "Enemy.h"
#include "World.h"

struct Player pl1;
struct Enemy enemyArr[5];
int enArrsize = sizeof(enemyArr) / sizeof(enemyArr[0]);

CP_Font font;
int isDebug = 0;

void render();
void checkHBCollision(struct hitbox* hib, struct hurtbox* hub);

void world_init() {
	font = CP_Font_Load("Assets/PixelAE_Regular.ttf");
	
	//when creating player look at this
	/*PlayerAttackHitbox = createHitbox();*/
	initializePlayer(&pl1, circle, CP_Vector_Set(100.0f, 100.0f),150.0f,300.0f);
	
	//initialize Enemy
	for (int i = 0; i < enArrsize; ++i) {
		float padding = 100.0f;
		float x = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowWidth() - padding);
		float y = CP_Random_RangeFloat(0.0f + padding, CP_System_GetWindowHeight() - padding);
		initializeEnemy(&enemyArr[i],circle,CP_Vector_Set(x,y),200.0f,200.0f);
	}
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
	
	//look here when u code player
	updatePlayer(&pl1);
	//check collision for enemy
	for (int i = 0; i < enArrsize; ++i) {
		checkHBCollision(&pl1.hitbox, &enemyArr[i].hurtbox);	//check if player hits enemies
		
		updateEnemy(&enemyArr[i]);
	}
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
	}
}

void checkHBCollision(struct hitbox* hib, struct hurtbox* hub) {
	switch (hib->body.shapeType)
	{
	case rectangle: {
		if (hib->isActive && hub->isActive) {
			int intersect = (interSectRectToCircle(hib->body.pos.x, hib->body.pos.y, hib->body.area.x, hib->body.area.y, hub->body.pos.x, hub->body.pos.y, hub->body.diameter));
			//if hitbox is in active frame and hurtbox can be hit
			if ((hib->state == Active) && (hub->canBehit) && intersect) {
				isHitHUB(hub);
			}
		}
		break;
	}
	case circle: {
		if (hib->isActive && hub->isActive) {
			int intersect = interSectCircleToCircle(hib->body.pos.x,hib->body.pos.y,hib->body.diameter,hub->body.pos.x, hub->body.pos.y, hub->body.diameter);
			//if hitbox is in active frame and hurtbox can be hit
			if ((hib->state == Active) && (hub->canBehit) && intersect) {
				isHitHUB(hub);
			}
		}
		break;
	}
	default:
		break;
	}
}