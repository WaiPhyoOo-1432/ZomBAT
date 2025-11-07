#include "player.h"
#include "cprocessing.h"
#include "camera.h"
#include "audio.h"
#include "tilemap.h"

void player_init(struct Player* player, enum EntityShape shape, CP_Vector pos,float maxSpd, float speedincrease,float drag,float maxHP) {
	float diameter = 50.0f;
	float padding = 0.0f;	//hurtbox padding for actual body
	float playerVelocityClamp = 3.0f;

	player->attack_CD = 1.0f;
	player->curattack_CD = 0.0f;
	player->invul_time = 2.0f;
	player->can_attack = 1;

	player->is_alive = 1;
	circle_initialize(&player->player_body,pos,diameter,maxSpd,speedincrease,drag,playerVelocityClamp);

	player->hitbox = hitbox_create();	//create hitbox not initialized yet

	player->hurtbox = hurtbox_create();	//create hurtbox not initialized yet

	switch (shape)	//initialize hurtbox based on shape
	{
		case CIRCLE:
		{
			circle_hurtbox_initialize(&player->hurtbox, player->player_body.pos, player->player_body.diameter - padding ,maxHP,player->invul_time);
			break;
		}
		case RECTANGLE:
		{
			float x = player->player_body.area.x - padding;
			float y = player->player_body.area.y - padding;
			rectangle_hurtbox_initialize(&player->hurtbox, player->player_body.pos, CP_Vector_Set(x, y),maxHP, player->invul_time);
			break;
		}
		default:
			break;
	}
}

void player_destroy(struct Player* player) {
	player->invul_time = 0.0f;
	player->attack_CD = 0.0f;
	player->curattack_CD = 0.0f;
	player->can_attack = 0;
	hurtbox_destroy(&player->hurtbox);
	entity_destroy(&player->player_body);
}

int player_update(struct Player* player) {

	if (player->is_alive) {
		if (!player->hurtbox.is_active) {
			player->is_alive = 0;
			player_destroy(player);
		}

		if (!player->can_attack) {
			if (player->curattack_CD >= player->attack_CD) {
				player->can_attack = 1;
				player->curattack_CD = 0.0f;
			}
			else {
				player->curattack_CD += CP_System_GetDt();
			}
		}

		float dx = 0.0f;
		float dy = 0.0f;
		if ((CP_Input_KeyDown(KEY_W))) { dy--; }
		if ((CP_Input_KeyDown(KEY_S))) { dy++; }
		if ((CP_Input_KeyDown(KEY_A))) { dx--; }
		if ((CP_Input_KeyDown(KEY_D))) { dx++; }

		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
		if (dx != 0 || dy != 0) {
			if(player->player_body.state != ATTACKING) {
			player->player_body.state = MOVING; //entity
			}
			move(&player->player_body, direction);
		}
		if (player->player_body.state != ATTACKING && (dx == 0 && dy == 0)) player->player_body.state = IDLE;

		//update body
		entity_update(&player->player_body);
		//update hurtbox
		hurtbox_update(&player->hurtbox, player->player_body.pos);

		//check attack
		if (player->can_attack) {
			attack(player);
		}
		//after attack finishes
		hitbox_update(&player->hitbox, &player->player_body);

		return player->is_alive;
	}
}

void player_render(struct Player* player){
	if (player->is_alive) {
		float playerX = player->player_body.pos_on_screen.x;
		float playerY = player->player_body.pos_on_screen.y;
		switch (player->player_body.shapeType)
		{
		case CIRCLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Graphics_DrawCircle(playerX, playerY, player->player_body.diameter);

			//draw a line the indicate the direction to mouse from player
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Graphics_DrawCircle(playerX, playerY, player->player_body.diameter);

			//draw a line the indicate the direction to mouse from player
			//if (player->player_body.state != ATTACKING) {
			float x = CP_Input_GetMouseX() - playerX;
			float y = CP_Input_GetMouseY() - playerY;
			CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(x, y));
			float lineEndPointX = playerX + direction.x * player->player_body.diameter * 0.5f;
			float lineEndPointY = playerY + direction.y * player->player_body.diameter * 0.5f;

			float EndPointX = playerX + direction.x * player->player_body.diameter;
			float EndPointY = playerY + direction.y * player->player_body.diameter;

			float rotation = angle_cal_return(playerX, playerY, playerX + 1, playerY, CP_Input_GetMouseX(), CP_Input_GetMouseY());
			CP_Settings_Fill(CP_Color_CreateHex(black));
			CP_Graphics_DrawLine(playerX, playerY, lineEndPointX, lineEndPointY);


			sprite_draw(g_tilemap_player, playerX, playerY, 0, 0, 1, 1, 2, FALSE, rotation);
			

			break;
		}
		case RECTANGLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Graphics_DrawRect(playerX, playerY, player->player_body.area.x, player->player_body.area.y);
			break;
		}
		default:
			break;
		}

		if (player->hitbox.is_active) {
			CP_Settings_Fill(CP_Color_CreateHex(player->hitbox.color));
			CP_Graphics_DrawRect(player->hitbox.body.pos_on_screen.x, player->hitbox.body.pos_on_screen.y, player->hitbox.body.area.x, player->hitbox.body.area.y);
		}
	}
}

void attack(struct Player* player) {
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_1)) {
		player->can_attack = 0;
		light_attack(&player->hitbox, &player->player_body);
	}
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_2)) {
		player->can_attack = 0;
		heavy_attack(&player->hitbox, &player->player_body);
	}
}
void heavy_attack(struct HitBox* AtkHitbox,struct Entity* attackerBod) {
	attackerBod->state = ATTACKING;
	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.5f, 0.3f, 0.2f,1000.0f);
}
void light_attack(struct HitBox* AtkHitbox, struct Entity* attackerBod) {
	attackerBod->state = ATTACKING;
	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.3, 0.3f, 0.1f,500.0f);
}