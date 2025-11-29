//AUTHOR:	 Wai Pyoo Ooo
//			 Zejin Kendreich Dayap Chen
//EMAIL:	 w.phyooo@digipen.edu
//			 chen.z@digipen.edu

#ifndef PLAYER_HEADER
#define PLAYER_HEADER

#include "entity.h"
#include "hb.h"
#include "cprocessing.h"
#include "powerups.h"
#include "tilemap.h"
#include "anim.h"
#include "consumables.h"
#include "particle.h"

typedef enum PlayerState {
    P_UNIN,
    P_NORMAL,
    P_DASHING
}PlayerState;

typedef struct Player {

    //States
    PlayerState state;
    int is_alive;
    float invul_time;
    int can_attack;
    Entity player_body;
    HitBox hitbox[3];
    float hb_angleoffset[3];
    HurtBox hurtbox;

    //Sprites
    Sprite sprite;
    AnimationPlayer attack_animation;
    AnimationPlayer recover_animation;

    //particle
    ParticleSystem player_frenzy_effect;
    ParticleSystem player_powerup_effect;
    ParticleSystem player_consume_effect;

    //Zejin's Additions
    //Base stats
    float base_light_damage;    //1.0f
    float base_heavy_damage;    //2.0f
    float base_attack_cd;       //attack_CD will be derived from this.

    //Power Up Modifiers
    float mod_dmg_add;          //sum damage add
    float mod_dmg_mult;         //product of damage mul
    float mod_atkcd_mult;       //product of cooldown mul (<1 = faster)
    float mod_knockback_mult;   //knockback multiplier
    int   invincible;           // 1 while any Invincible PU is active


    //Power-up slots (powerups.h)
    PowerUpSlots inv;

    //Consumables (consumbles.h)
    ConsumableInv bag;

    //FRENZY MODE SAIIKYOOOO!!!!
    int   frenzy_active;
    float frenzy_time_left;
    float frenzy_duration;
    PowerUpMods frenzy_mods;    //mods applied while frenzy_active

    //Dash
    int can_dash;
    int is_dashing;
    float attack_CD, curattack_CD;
    float dashing_CD, dash_CD, curdash_CD;

    //Stamina
    float stamina;              // current stamina
    float stamina_max;          // max stamina
    float stamina_regen_rate;   // per second
    float stamina_dash_cost;    // cost per dash

}Player;

void player_init(Player* player, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease, float drag, float maxHP);
int player_update(Player* player);
void player_render(Player* player);
void player_destroy(Player* player);
void attack(Player* player);
void dash(Player* player);
//player moves
//void heavy_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult);
//void light_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult);

//Power-up helpers (Zejin; Used in player.c)
void player_init_powerups(Player* p);
void player_activate_powerup(Player* p, PowerUpType t, float duration_sec);
void player_activate_slot(struct Player* p, int slot);
void player_powerups_tick(Player* p, float dt);
void player_recompute_mods(Player* p);

//Consumable helpers
void player_use_consumable_slot(struct Player* p, int slot);

int getCharged();
float getChargedTime();
int getCharging();
#endif // !PLAYER_HEADER
