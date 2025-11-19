#include "player.h"
#include "World.h"
#include "cprocessing.h"
#include "camera.h"
#include "audio.h"
#include "tilemap.h"
#include "powerups.h" 
#include "score.h"
#include "timer.h"
#include "anim.h"
#include "hb.h"
#include "consumables.h"
#include "particle.h"

Timer invul_effect;
//Power-up helpers (Zej; sorry for sudden large blocks of code)
int mouse_LMB_was_down = 0;
int atk_charged = 0;
int is_charging = 0;
float charge_time = 0.8f;
float cur_charge_time = 0.0f;
int click_spent_this_press = 0;   // prevents double-attack on same LMB hold

int getCharged() {
	return atk_charged;
}
float getChargedTime() {
	return cur_charge_time;
}
int getCharging() {
	return is_charging;
}

void player_init_powerups(Player* p) {
	if (!p) return;

	// Base stats
	p->base_light_damage = 1.0f;
	p->base_heavy_damage = 2.0f;
	p->base_attack_cd = 1.0f;
	p->invincible = 0;

	// Neutral mods
	p->mod_dmg_add = 0.0f;
	p->mod_dmg_mult = 1.0f;
	p->mod_atkcd_mult = 1.0f;
	p->mod_knockback_mult = 1.0f; // -> NEW

	// Derived
	p->attack_CD = p->base_attack_cd;

	// Inventory
	powerup_slots_init(&p->inv);

	// Frenzy as a state
	p->frenzy_active = 0;
	p->frenzy_time_left = 0.0f;
	p->frenzy_duration = 0.0f;

	// Cache Frenzy modifiers from the factory (duration doesn’t matter here)
	PowerUp f = powerup_make_frenzy_mode(0.0f);
	p->frenzy_mods = f.mods;
}

static void player_start_frenzy(struct Player* p, float duration_sec) {
	if (!p) return;
	if (p->frenzy_active) return; //ignore re-trigger spam
	p->frenzy_active = 1;
	p->frenzy_duration = duration_sec;
	p->frenzy_time_left = duration_sec;
	vo_play(CP_Random_RangeInt(9, 11));

	p->player_body.cur_maxSpeed = p->player_body.initial_max_speed * 2.0f;	//set the max speed to twice the speed
	p->player_body.accel = p->player_body.initial_accel * 2.0f;				//set the accel to twice the initial value

	// recompute immediately so HUD/attacks reflect it
	player_recompute_mods(p);
}

void player_activate_powerup(Player* p, PowerUpType t, float duration_sec) {
	if (!p) return;

	// Frenzy is a state — not an inventory item
	if (t == PU_FRENZY_MODE) {
		player_start_frenzy(p, duration_sec);
		sound_play_spam(14);
		return;
	}
	// Regular slot-based powerups
	PowerUp pu = powerup_default();
	switch (t) {
	case PU_ONE_HIT_WONDER:		pu = powerup_make_one_hit_wonder(duration_sec);   break;
	case PU_ARMS_NEVER_TIRED:	pu = powerup_make_arms_never_tired(duration_sec); break;
	case PU_FURTHER_KNOCKBACK:	pu = powerup_make_further_knockback(duration_sec); break;
	case PU_INVINCIBLE:         pu = powerup_make_invincible(duration_sec);       break; // NEW
	default: return;
	}

	// If Frenzy is active, ignore new slot additions 
	if (p->frenzy_active) return;

	(void)powerup_slots_add(&p->inv, &pu);
}

void player_powerups_tick(Player* p, float dt) {
	if (!p) return;

	//Tick inventory
	for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
		if (!p->inv.slots[i].occupied) continue;
		PowerUp* it = &p->inv.slots[i].item;

		// Pause non-excusive powerups while Frenzy is active
		if (p->frenzy_active && it->type != PU_FRENZY_MODE) {
			continue;
		}

		int was_active = it->active;
		powerup_tick(it, dt);
		if (was_active && !it->active) {
			powerup_slots_remove(&p->inv, i);
		}
	}

	//Tick Frenzy (alone not part of any slots)
	if (p->frenzy_active) {
		p->frenzy_time_left -= dt;
		if (p->frenzy_time_left <= 0.0f) {
			p->frenzy_time_left = 0.0f;
			p->frenzy_active = 0;
			// Reset mods container
			p->frenzy_mods = powerup_mods_default();
			p->player_body.cur_maxSpeed = p->player_body.initial_max_speed;	//reset to initial maxSpeed
			p->player_body.accel = p->player_body.initial_accel;			//reset to initial accel
		}
	}
}

void player_recompute_mods(Player* p) {
	if (!p) return;

	//reset to neutral
	p->mod_dmg_add = 0.0f;
	p->mod_dmg_mult = 1.0f;
	p->mod_atkcd_mult = 1.0f;
	p->mod_knockback_mult = 1.0f;
	p->invincible = 0;				// NEW

	//for frezy (exclusive state)
	if (p->frenzy_active) {
		p->mod_dmg_add += 10.0f;
		p->mod_dmg_mult *= 1.0f;
		p->mod_atkcd_mult *= 0.2f;   // 1.0s to 0.2s
		particleSystem_spawn(&g_pl1.player_effect,400, 0,0);
	}
	else {
		//combine all active NON-EXCLUSIVE slots
		for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
			if (!p->inv.slots[i].occupied) continue;
			PowerUp* it = &p->inv.slots[i].item;
			if (!it->active) continue;
			if (it->type == PU_FRENZY_MODE) continue; // skip frenzy
			p->mod_dmg_add += it->mods.dmg_add;
			p->mod_dmg_mult *= it->mods.dmg_mult;
			p->mod_atkcd_mult *= it->mods.atk_cd_mult;
			p->mod_knockback_mult *= it->mods.knockback_mult;


			if (it->type == PU_INVINCIBLE) {
				p->invincible = 1;
			}
		}
	}

	// derive current attack cooldown
	p->attack_CD = p->base_attack_cd * p->mod_atkcd_mult;
}

//Powr up Slots
void player_assign_slot(struct Player* p, int slot, PowerUp pu) {
	if (!p) return;
	if (slot < 0 || slot >= MAX_POWERUP_SLOTS) return;
	p->inv.slots[slot].occupied = 1;
	p->inv.slots[slot].item = pu;
	p->inv.slots[slot].item.active = 0;
	p->inv.slots[slot].item.time_left = p->inv.slots[slot].item.duration;
}

void player_activate_slot(struct Player* p, int slot) {
	if (!p) return;
	if (slot < 0 || slot >= MAX_POWERUP_SLOTS) return;

	PowerUpSlot* s = &p->inv.slots[slot];
	if (!s->occupied) return;

	// If it's already active, ignore so spam
	if (s->item.active) return;

	// Handle Frenzy exclusivity
	if (s->item.type == PU_FRENZY_MODE) {
		// If Frenzy is already active, ignore (no refresh)
		if (p->frenzy_active) return;

		// Clear others, start Frenzy fresh in this slot
		powerup_slots_init(&p->inv);
		p->frenzy_active = 1;

		// rebind s because inventory was re-init
		s = &p->inv.slots[slot];
		s->occupied = 1;
		s->item = powerup_make_frenzy_mode(s->item.duration);
		s->item.active = 1;
		s->item.time_left = s->item.duration;

		player_recompute_mods(p);
		return;
	}

	// If Frenzy is active, block non-frenzy activations
	if (p->frenzy_active && s->item.type != PU_FRENZY_MODE) return;

	// Activate only if inactive
	s->item.active = 1;
	s->item.time_left = s->item.duration;
	sound_play_spam(12);

	//scoreboard +20
	score_on_powerup_activation(&g_score);

	// Update derived stats immediately
	player_recompute_mods(p);
}

//Consumable helpers
void player_use_consumable_slot(Player* p, int slot) {
    if (!p) return;
    if (slot < 0 || slot >= MAX_CONSUMABLE_SLOTS) return;

    ConsumableSlot* s = &p->bag.slots[slot];  // use bag, not consumables

    // Slot empty or no more items
    if (s->type == CON_NONE || s->count <= 0) return;

    switch (s->type) {
    case CON_MEDPACK:
		player_use_consumable(&g_pl1, CON_MEDPACK);
        break;

    case CON_DAMAGE_PILL:
		player_use_consumable(&g_pl1, CON_DAMAGE_PILL);
        break;
	
	case CON_WATER_BOTTLE:
		player_use_consumable(&g_pl1, CON_WATER_BOTTLE);
		break;

    default:
        break;
    }

    //consume one from the stack
    s->count--;

    //clear the slot
    if (s->count <= 0) {
        s->type = CON_NONE;
    }

    player_recompute_mods(p);
}

void player_init(Player* player, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease, float drag, float maxHP) {
	player->state = P_NORMAL;
	float diameter = 50.0f;
	float padding = 10.0f;	//hurtbox padding for actual body
	// initialize the sprite to be used
	sprite_init(&player->sprite, g_tilemap_player, 0, 0, 35, 43);

	player->attack_animation = animation_init(0.5, 0, FALSE);
	player->recover_animation = animation_init(1, 0, FALSE);

	invul_effect = timer_init(0.2f, 0.2f);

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

	player->hb_angleoffset[0] = 0.0f;
	player->hb_angleoffset[1] = -20.0f;
	player->hb_angleoffset[2] = 20.0f;

	player->attack_CD = 1.0f;
	player->curattack_CD = 0.0f;
	player->dash_CD = 1.0f;
	player->dashing_CD = 0.5f;
	player->curdash_CD = 0.0f;
	player->invul_time = 2.0f;
	player->can_attack = 1;
	player->can_dash = 1;
	player->is_dashing = 0;

	//Stamina
	player->stamina_max = 40.0f;
	player->stamina = player->stamina_max;
	player->stamina_regen_rate = 6.0f;  // 20 stamina per second
	player->stamina_dash_cost = 30.0f;  // cost per dash

	player->is_alive = 1;
	circle_initialize(&player->player_body, pos, diameter, maxSpd, speedincrease, drag);

	for (int hb = 0; hb < 3; ++hb) {
		player->hitbox[hb] = hitbox_create();	//create hitbox not initialized yet
	}

	player->hurtbox = hurtbox_create();	//create hurtbox not initialized yet

	switch (shape)	//initialize hurtbox based on shape
	{
	case CIRCLE:
	{
		circle_hurtbox_initialize(&player->hurtbox, player->player_body.pos, player->player_body.diameter + padding, maxHP, player->invul_time);
		break;
	}
	case RECTANGLE:
	{
		float x = player->player_body.area.x + padding;
		float y = player->player_body.area.y + padding;
		rectangle_hurtbox_initialize(&player->hurtbox, player->player_body.pos, CP_Vector_Set(x, y), maxHP, player->invul_time);
		break;
	}
	default:
		break;
	}
}

void player_destroy(Player* player) {
	player->state = P_UNIN;
	CP_Vector player_last_pos = player->player_body.pos;
	player->invul_time = 0.0f;
	player->attack_CD = 0.0f;
	player->curattack_CD = 0.0f;
	player->curdash_CD = 0.0f;
	player->dash_CD = 0.0f;
	player->dashing_CD = 0.0f;
	player->can_attack = 0;
	player->can_dash = 0;
	player->is_dashing = 0;
	hurtbox_destroy(&player->hurtbox);
	for (int hb = 0; hb < 3; ++hb) {
		hitbox_destroy(&player->hitbox[hb], &player->player_body);
	}
	entity_destroy(&player->player_body);
	player->player_body.pos = player_last_pos;
}

int player_anim_update(Player* player) {
	animation_update(&player->attack_animation);
}

int player_update(Player* player) {

	if (player->is_alive) {

		float dt = CP_System_GetDt();

		if (!player->hurtbox.is_active) {
			player->is_alive = 0;
			player_destroy(player);
			trigger_gameover();
			return 0;
		}

		if (!player->can_attack) {
			if (player->curattack_CD >= player->attack_CD) {
				player->can_attack = 1;
				player->curattack_CD = 0.0f;
			}
			else {
				player->curattack_CD += dt; //changed to dt for conveniece (Zejin)
			}
		}
		if (!player->can_dash) {
			if (player->curdash_CD >= player->dash_CD) {
				player->can_dash = 1;
				player->curdash_CD = 0.0f;
			}
			else {
				player->curdash_CD += dt; //changed to dt for conveniece (Zejin)
			}
		}

		// Hard cap for stamina max
		const float STAMINA_MAX_CAP = 100.0f;
		if (player->stamina_max > STAMINA_MAX_CAP)
			player->stamina_max = STAMINA_MAX_CAP;

		// Stamina regen
		player->stamina += player->stamina_regen_rate * dt;

		// Clamp stamina to [0, stamina_max] (which is now <= 100)
		if (player->stamina > player->stamina_max)
			player->stamina = player->stamina_max;
		if (player->stamina < 0.0f)
			player->stamina = 0.0f;

		//power-ups tick timers & recompute modifiers for each frame
		player_powerups_tick(player, CP_System_GetDt());
		player_recompute_mods(player);

		switch (player->state)
		{
		case P_NORMAL: {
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
				if (player->player_body.state != ATTACKING) { player->player_body.state = MOVING; }
				player->player_body.is_moving = 1;
			}
			else {
				if (player->player_body.state != ATTACKING) { player->player_body.state = IDLE; }
				player->player_body.is_moving = 0;
			}
			accel_move(&player->player_body, direction);
			//update body
			entity_update(&player->player_body);
			//update hurtbox
			hurtbox_update(&player->hurtbox, player->player_body.pos);

			//check attack
			if (player->can_attack) {
				attack(player);
			}
			if (player->can_dash) {
				dash(player);
			}
			//after attack finishes
			for (int hb = 0; hb < 3; ++hb) {
				float range_offset = (hb == 0) ? 0.0f : 15.0f;
				hitbox_update(&player->hitbox[hb], &player->player_body,player->hb_angleoffset[hb],range_offset);
			}
		}
		case P_DASHING: {
			if (!player->can_dash) {
				if (player->curdash_CD >= player->dashing_CD) {
					player->state = P_NORMAL;
					player->is_dashing = 0;
					player->player_body.cur_maxSpeed = player->player_body.initial_max_speed;
				}
				else {
					//check attack
					if (player->can_attack) {
						attack(player);
					}
					entity_update(&player->player_body);
					hurtbox_update(&player->hurtbox, player->player_body.pos);
					for (int hb = 0; hb < 3; ++hb) {
						float range_offset = (hb == 0) ? 0.0f : 15.0f;
						hitbox_update(&player->hitbox[hb], &player->player_body, player->hb_angleoffset[hb], range_offset);
					}
				}
			}
		}
		default:
			break;
		}
	}
	return player->is_alive;
}

void player_render(Player* player) {
	if (player->is_alive) {

		float playerX = player->player_body.pos_on_screen.x;
		float playerY = player->player_body.pos_on_screen.y;
		switch (player->player_body.shapeType)
		{
		case CIRCLE:
		{
			player_anim_update(player);

			CP_Settings_Tint(CP_Color_Create(0, 0, 0, 0));
			CP_Settings_RectMode(CP_POSITION_CENTER);

			float rotation = angle_cal_return(playerX, playerY, playerX + 1, playerY, CP_Input_GetMouseX(), CP_Input_GetMouseY());




			CP_Settings_RectMode(CP_POSITION_CORNER);

			float bat_lerp_rotation = rotation;

			//if is charging rotate the bat  TUAN PLEASEW HELP
			if (is_charging) {
				bat_lerp_rotation = rotation - 30;
			}

			switch (player->hitbox[0].type)
			{
			case HT_LA: {
				switch (player->hitbox[0].state) {
				case STARTUP:
					animation_play(&player->attack_animation);
					player->attack_animation.animation_lerp = cur_charge_time / charge_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation, rotation - 30, math_ease_in_out_cubic(player->attack_animation.animation_lerp) - 0.2);
					break;
				case ACTIVE:
					animation_play(&player->attack_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation - 30, rotation + 90, math_ease_out_elastic(player->attack_animation.animation_lerp) - 0.2);
					break;
				case RECOVERY:
					animation_play(&player->recover_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation + 90, rotation, math_ease_in_out_cubic(player->attack_animation.animation_lerp));
					break;
				default:
					break;
				}
			}
			case HT_HA: {
				switch (player->hitbox[0].state) {
				case STARTUP:
					bat_lerp_rotation = rotation - 30;
					break;
				case ACTIVE:
					animation_play(&player->attack_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation - 30, rotation + 90, math_ease_out_elastic(player->attack_animation.animation_lerp) - 0.2);
					break;
				case RECOVERY:
					animation_play(&player->recover_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation + 90, rotation, math_ease_in_out_cubic(player->attack_animation.animation_lerp));
					break;
				default:
					break;
				}
			}
			case HT_CA: {
				switch (player->hitbox[0].state) {
				case STARTUP:
					bat_lerp_rotation = rotation - 30;
					break;
				case ACTIVE:
					animation_play(&player->attack_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation - 30, rotation + 90, math_ease_out_elastic(player->attack_animation.animation_lerp) - 0.2);
					break;
				case RECOVERY:
					animation_play(&player->recover_animation);
					player->attack_animation.animation_lerp = player->attack_animation.timer.current_time / player->attack_animation.timer.max_time;
					bat_lerp_rotation = CP_Math_LerpFloat(rotation + 90, rotation, math_ease_in_out_cubic(player->attack_animation.animation_lerp));
					break;
				default:
					break;
				}
			}
			default:
				break;
			}
				CP_Vector bat_position = math_rotation_matrix(50, 0, bat_lerp_rotation);

				sprite_draw(g_bat, bat_position.x + playerX, bat_position.y + playerY, 64, 64, 0, 0, 1, 1, 2, FALSE, bat_lerp_rotation);
				if (player->hurtbox.can_be_hit == 0) {
					if (!timer_update(&invul_effect)) {
						timer_reset(&invul_effect);
					}
					if (invul_effect.current_time <= invul_effect.max_time / 2) {
						sprite_draw(g_tilemap_player_hit, playerX, playerY, player->sprite.size.x, player->sprite.size.y, player->sprite.index.x, player->sprite.index.y, 1, 1, 2, FALSE, rotation);
					}
					else {
						sprite_draw(player->sprite.spritesheet, playerX, playerY, player->sprite.size.x, player->sprite.size.y, player->sprite.index.x, player->sprite.index.y, 1, 1, 2, FALSE, rotation);
					}
				}
				else {
					sprite_draw(player->sprite.spritesheet, playerX, playerY, player->sprite.size.x, player->sprite.size.y, player->sprite.index.x, player->sprite.index.y, 1, 1, 2, FALSE, rotation);

				}
				//sprite_draw(g_fx_circle, playerX, playerY, CP_System_GetWindowWidth(), CP_System_GetWindowHeight(), player->sprite.index.x, player->sprite.index.y, 1, 1, 2, FALSE, rotation);

				break;
			
		case RECTANGLE:
		{
			CP_Settings_Fill(CP_Color_CreateHex(white));
			CP_Graphics_DrawRect(playerX, playerY, player->player_body.area.x, player->player_body.area.y);
			break;
		}
		default:
			break;
		}

		for (int hb = 0; hb < 3; ++hb) {
			if (player->hitbox[hb].is_active && g_isDebug) {
				CP_Settings_RectMode(CP_POSITION_CENTER);
				CP_Settings_NoStroke();
				CP_Settings_Fill(CP_Color_CreateHex(player->hitbox[hb].color));
				CP_Graphics_DrawRect(player->hitbox[hb].body.pos_on_screen.x, player->hitbox[hb].body.pos_on_screen.y, player->hitbox[hb].body.area.x, player->hitbox[hb].body.area.y);
			}
		}
		}
	}
}

//this was modified by Zejin, I removed your hardcoded light and heavy atks.
void attack(Player* player) {

	// check left click
	int   mouse_LMB_down = CP_Input_MouseDown(MOUSE_BUTTON_1);
	int   mouse_released = mouse_LMB_was_down && !mouse_LMB_down;
	float dt = CP_System_GetDt();

	//how fast charging consumes stamina
	const float charge_stamina_drain = 30.0f;  //30 stamina/s

	//Charging Logic
	if (mouse_LMB_down && !click_spent_this_press) {  //dont attack if already auto-attacking
		
		is_charging = 1;

		//drain stamina continuously while holding LMB
		player->stamina -= charge_stamina_drain * dt;
		if (player->stamina < 0.0f) player->stamina = 0.0f;

		// if stamina hit zero while holding -> auto light attack
		if (player->stamina <= 0.0f) {
			// fail the charge atk
			is_charging = 0;
			cur_charge_time = 0.0f;
			atk_charged = 0;

			// auto light attack
			player->can_attack = 0;
			for (int hb = 0; hb < 3; ++hb) {
				player->player_body.state = ATTACKING;
				float baseForce = 400.0f;
				float F = baseForce * player->mod_knockback_mult;
				hitbox_initialize(&player->hitbox[hb], &player->player_body,
					CP_Vector_Set(50, 50),
					0.5f, 0.3f, 0.2f, F, HT_LA);
				// still apply modded damage (if there is)
				player->hitbox[hb].damage =
					(player->base_light_damage + player->mod_dmg_add) * player->mod_dmg_mult;
			}

			//mark as used to stop auto attacking again
			click_spent_this_press = 1;
		}
		else {
			// still have stamina = keep building charge time
			if (cur_charge_time < charge_time) {
				cur_charge_time += dt;
				if (cur_charge_time >= charge_time) {
					cur_charge_time = charge_time;
					atk_charged = 1;    //fully charged
				}
			}
		}
	}

	// RELEASE LOGIC
	if (mouse_released && !click_spent_this_press) {
		// charged vs light based on charge flag & remaining stamina
		if (atk_charged && player->stamina > 0.0f) {
			// CHARGED ATTACK
			player->can_attack = 0;
			for (int hb = 0; hb < 3; ++hb) {
				player->player_body.state = ATTACKING;
				float baseForce = 1500.0f;
				float F = baseForce * player->mod_knockback_mult;
				hitbox_initialize(&player->hitbox[hb], &player->player_body,
					CP_Vector_Set(90, 90),
					0.0f, 0.3f, 0.2f, F, HT_CA);
				// charged attack = heavier damage (use heavy base)
				player->hitbox[hb].damage =
					(player->base_heavy_damage + player->mod_dmg_add) * player->mod_dmg_mult;
			}
		}
		else {
			// normal light atk (failed stamina or charge time)
			player->can_attack = 0;
			for (int hb = 0; hb < 3; ++hb) {
				player->player_body.state = ATTACKING;
				float baseForce = 400.0f;
				float F = baseForce * player->mod_knockback_mult;
				hitbox_initialize(&player->hitbox[hb], &player->player_body,
					CP_Vector_Set(50, 50),
					0.5f, 0.3f, 0.2f, F, HT_LA);
				player->hitbox[hb].damage =
					(player->base_light_damage + player->mod_dmg_add) * player->mod_dmg_mult;
			}
		}

		// reset charge state
		cur_charge_time = 0.0f;
		atk_charged = 0;
		is_charging = 0;
	}
	// RIGHT-CLICK HEAVY ATTACK
	else if (CP_Input_MouseTriggered(MOUSE_BUTTON_2)) {
		player->can_attack = 0;
		for (int hb = 0; hb < 3; ++hb) {
			player->player_body.state = ATTACKING;
			float baseForce = 800.0f;
			float F = baseForce * player->mod_knockback_mult;
			hitbox_initialize(&player->hitbox[hb], &player->player_body,
				CP_Vector_Set(60, 60),
				0.5f, 0.3f, 0.2f, F, HT_HA);
			player->hitbox[hb].damage =
				(player->base_heavy_damage + player->mod_dmg_add) * player->mod_dmg_mult;
		}
	}

	mouse_LMB_was_down = mouse_LMB_down;

	// when LMB is fully released, allow next press to attack again
	if (!mouse_LMB_down) {
		click_spent_this_press = 0;
	}
}


void dash(Player* player) {
	//only start dash if=enough stamina
	if (!CP_Input_KeyTriggered(KEY_LEFT_SHIFT))
		return;

	if (player->stamina < player->stamina_dash_cost)
		return;  //not enough stamina

	float dx = 0.0f;
	float dy = 0.0f;
	if (CP_Input_KeyDown(KEY_W)) dy--;
	if (CP_Input_KeyDown(KEY_S)) dy++;
	if (CP_Input_KeyDown(KEY_A)) dx--;
	if (CP_Input_KeyDown(KEY_D)) dx++;

	if (dx == 0.0f && dy == 0.0f)
		return; // no direction = no dash

	//stamina cost
	player->stamina -= player->stamina_dash_cost;
	if (player->stamina < 0.0f)
		player->stamina = 0.0f;

	//Steven's existing dash behaviour
	player->can_dash = 0;
	player->is_dashing = 1;
	player->state = P_DASHING;
	player->player_body.acceleration = CP_Vector_Zero();

	CP_Vector direction = CP_Vector_Normalize(CP_Vector_Set(dx, dy));
	player->player_body.velocity = CP_Vector_Zero();
	player->player_body.velocity = CP_Vector_Set(direction.x * 500.0f, direction.y * 500.0f);
	player->player_body.cur_maxSpeed = 500.0f;
	sound_play_spam(15);
}
//
//void heavy_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult) {
//	attackerBod->state = ATTACKING;
//	float baseForce = 1500.0f;
//	float F = baseForce * knockback_mult;
//	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.5f, 0.3f, 0.2f, F);
//}
//
//void light_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult) {
//	attackerBod->state = ATTACKING;
//	float baseForce = 800.0f;
//	float F = baseForce * knockback_mult;
//	hitbox_initialize(AtkHitbox, attackerBod, CP_Vector_Set(20, 20), 0.5f, 0.3f, 0.2f, F);
//}