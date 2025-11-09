#include "player.h"
#include "cprocessing.h"
#include "camera.h"
#include "audio.h"
#include "tilemap.h"
#include "powerups.h" 

//Power-up helpers (Zej; sorry for sudden large blocks of code)

void player_init_powerups(struct Player* p) {
	if (!p) return;

	//Base stats
	p->base_light_damage = 1.0f;
	p->base_heavy_damage = 2.0f;
	p->base_attack_cd = 1.0f;

	//Neutral mods
	p->mod_dmg_add = 0.0f;
	p->mod_dmg_mult = 1.0f;
	p->mod_atkcd_mult = 1.0f;

	//Derived
	p->attack_CD = p->base_attack_cd;

	//Inventory/Timers
	powerup_slots_init(&p->inv);
	p->frenzy_active = 0;
}

void player_activate_powerup(struct Player* p, PowerUpType t, float duration_sec) {
	if (!p) return;

	//Build preset from powerups.c
	PowerUp pu = powerup_default();
	switch (t) {
	case PU_ONE_HIT_WONDER:   pu = powerup_make_one_hit_wonder(duration_sec);   break;
	case PU_ARMS_NEVER_TIRED: pu = powerup_make_arms_never_tired(duration_sec); break;
	case PU_FRENZY:           pu = powerup_make_frenzy_mode(duration_sec);      break;
	default: return;
	}

	if (t == PU_FRENZY) {
		//Clear others and only Frenzy
		powerup_slots_init(&p->inv);
		p->frenzy_active = 1;
		(void)powerup_slots_add(&p->inv, &pu);
		return;
	}

	//When Frenzy is active, ignore other powerups
	if (p->frenzy_active) return;

	//Add/refresh this powerup in inventory
	(void)powerup_slots_add(&p->inv, &pu);
}

void player_powerups_tick(struct Player* p, float dt) {
	if (!p) return;

	//Tick each occupied slot
	for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
		if (!p->inv.slots[i].occupied) continue;
		powerup_tick(&p->inv.slots[i].item, dt);
		if (!p->inv.slots[i].item.active) {
			//auto-clear expired slot(s)
			powerup_slots_remove(&p->inv, i);
		}
	}

	//If frenzy was on and its slot expired, drop exclusive flag
	if (p->frenzy_active) {
		int frenzy_still_on = 0;
		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!p->inv.slots[i].occupied) continue;
			if (p->inv.slots[i].item.type == PU_FRENZY && p->inv.slots[i].item.active) {
				frenzy_still_on = 1; break;
			}
		}
		if (!frenzy_still_on) p->frenzy_active = 0;
	}
}

void player_recompute_mods(struct Player* p) {
	if (!p) return;

	//Reset to neutral
	p->mod_dmg_add = 0.0f;
	p->mod_dmg_mult = 1.0f;
	p->mod_atkcd_mult = 1.0f;

	//If Frenzy is active, apply ONLY Frenzy’s mods
	if (p->frenzy_active) {
		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!p->inv.slots[i].occupied) continue;
			PowerUp* it = &p->inv.slots[i].item;
			if (it->active && it->type == PU_FRENZY) {
				p->mod_dmg_add += it->mods.dmg_add;
				p->mod_dmg_mult *= it->mods.dmg_mult;
				p->mod_atkcd_mult *= it->mods.atk_cd_mult;
			}
		}
	}
	else {
		//otherwise, combine all active non-exclusive powerups
		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!p->inv.slots[i].occupied) continue;
			PowerUp* it = &p->inv.slots[i].item;
			if (!it->active) continue;
			if (it->type == PU_FRENZY) continue; //ignore check on frenzy
			p->mod_dmg_add += it->mods.dmg_add;
			p->mod_dmg_mult *= it->mods.dmg_mult;
			p->mod_atkcd_mult *= it->mods.atk_cd_mult;
		}
	}

	//Derive current attack cooldown
	float cd = p->base_attack_cd * p->mod_atkcd_mult;
	//optional floor: if (cd < 0.10f) cd = 0.10f;
	p->attack_CD = cd;
}

void player_init(struct Player* player, enum EntityShape shape, CP_Vector pos,float maxSpd, float speedincrease,float drag,float maxHP) {
	float diameter = 50.0f;
	float padding = 0.0f;	//hurtbox padding for actual body
	float playerVelocityClamp = 3.0f;


	// initialize the sprite to be used
	sprite_init(&player->sprite, g_tilemap_player, 0, 0, 35, 43);

	// Preserve any pre-seeded inventory (e.g., from world_init)
	PowerUpSlots saved_inv = player->inv;
	int had_any = 0;
	for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
		if (saved_inv.slots[i].occupied) { had_any = 1; break; }
	}

	// (Re)initialize power-up bookkeeping
	player_init_powerups(player);
	if (had_any) {
		player->inv = saved_inv;
	}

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

		//power-ups tick timers & recompute modifiers for each frame
		player_powerups_tick(player, CP_System_GetDt());
		player_recompute_mods(player);

		float dx = 0.0f;
		float dy = 0.0f;
		if ((CP_Input_KeyDown(KEY_W))) { dy--; }
		if ((CP_Input_KeyDown(KEY_S))) { dy++; }
		if ((CP_Input_KeyDown(KEY_A))) { dx--; }
		if ((CP_Input_KeyDown(KEY_D))) { dx++; }

		CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
		int movingInput = (dx != 0 || dy != 0);

		//Moving and Attacking States Modified by Zejin (alllows moving while in frenzy)
		if (movingInput) {
			// During Frenzy, allow movement even while "attacking"
			if (player->frenzy_active) {
				player->player_body.state = MOVING;   // override the attack-lock
				player->player_body.is_moving = 1;
			}
			else {
				if (player->player_body.state != ATTACKING) {
					player->player_body.state = MOVING;
					player->player_body.is_moving = 1;
				}
			}
			move(&player->player_body, direction);
		}
		else {
			// Idle only if we're not currently attacking (and not in Frenzy override)
			if (!player->frenzy_active && player->player_body.state != ATTACKING) {
				player->player_body.is_moving = 0;
				player->player_body.state = IDLE;
			}
		}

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
			//CP_Settings_Fill(CP_Color_CreateHex(white));
			//CP_Graphics_DrawCircle(playerX, playerY, player->player_body.diameter);

			////draw a line the indicate the direction to mouse from player
			//CP_Settings_Fill(CP_Color_CreateHex(white));
			//CP_Graphics_DrawCircle(playerX, playerY, player->player_body.diameter);

			////draw a line the indicate the direction to mouse from player
			////if (player->player_body.state != ATTACKING) {
			//float x = CP_Input_GetMouseX() - playerX;
			//float y = CP_Input_GetMouseY() - playerY;
			//CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(x, y));
			//float lineEndPointX = playerX + direction.x * player->player_body.diameter * 0.5f;
			//float lineEndPointY = playerY + direction.y * player->player_body.diameter * 0.5f;

			//float EndPointX = playerX + direction.x * player->player_body.diameter;
			//float EndPointY = playerY + direction.y * player->player_body.diameter;

			//CP_Settings_Fill(CP_Color_CreateHex(black));
			//CP_Graphics_DrawLine(playerX, playerY, lineEndPointX, lineEndPointY);

			float rotation = angle_cal_return(playerX, playerY, playerX + 1, playerY, CP_Input_GetMouseX(), CP_Input_GetMouseY());
			sprite_draw(player->sprite.spritesheet, playerX, playerY, player->sprite.size.x, player->sprite.size.y, player->sprite.index.x, player->sprite.index.y, 1, 1, 2, FALSE, rotation);
			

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

//this was modified by Zejin, I removed your hardcoded light and heavy atks.
void attack(struct Player* player) {
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_1)) {
		player->can_attack = 0;
		light_attack(&player->hitbox, &player->player_body);
		// apply power-up–modified damage
		player->hitbox.damage = (player->base_light_damage + player->mod_dmg_add) * player->mod_dmg_mult;
	}
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_2)) {
		player->can_attack = 0;
		heavy_attack(&player->hitbox, &player->player_body);
		// apply power-up–modified damage
		player->hitbox.damage = (player->base_heavy_damage + player->mod_dmg_add) * player->mod_dmg_mult;
	}
}
void heavy_attack(struct HitBox* AtkHitbox, struct Entity* attackerBod) {
	attackerBod->state = ATTACKING;
	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.5f, 0.3f, 0.2f, 1000.0f);
	//REMOVED: AtkHitbox->damage = 2.0f; -Zejin
}

void light_attack(struct HitBox* AtkHitbox, struct Entity* attackerBod) {
	attackerBod->state = ATTACKING;
	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.3f, 0.3f, 0.1f, 500.0f);
	//REMOVED: AtkHitbox->damage = 1.0f; -Zejin
}