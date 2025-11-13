#pragma once
#ifndef PLAYER_HEADER
#define PLAYER_HEADER

#include "entity.h"
#include "hb.h"
#include "cprocessing.h"
#include "powerups.h"
#include "tilemap.h"
#include "anim.h"


typedef struct Player {
    int is_alive;
    float invul_time;
    int can_attack;
    float attack_CD, curattack_CD;
    Entity player_body;
    HitBox hitbox;
    HurtBox hurtbox;

    Sprite sprite;
    AnimationPlayer attack_animation;
    AnimationPlayer recover_animation;

    //Zejin's Additions
    //Base stats
    float base_light_damage;   //1.0f
    float base_heavy_damage;   //2.0f
    float base_attack_cd;      //attack_CD will be derived from this.

    //Power Up Modifiers
    float mod_dmg_add;         //sum damage add
    float mod_dmg_mult;        //product of damage mul
    float mod_atkcd_mult;      //product of cooldown mul (<1 = faster)
    float mod_knockback_mult;  //knockback multiplier


    //Power-up slots (powerups.h)
    PowerUpSlots inv;

    //


    //FRENZY MODE SAIIKYOOOO!!!!
    int   frenzy_active;
    float frenzy_time_left;
    float frenzy_duration;
    PowerUpMods frenzy_mods;    //mods applied while frenzy_active

};

void player_init(struct Player* player, enum EntityShape shape, CP_Vector pos, float maxSpd, float speedincrease, float drag, float maxHP);
int player_update(struct Player* player);
void player_render(struct Player* player);
void player_destroy(struct Player* player);
void attack(struct Player* player);

//player moves
void heavy_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult);
void light_attack(HitBox* AtkHitbox, Entity* attackerBod, float knockback_mult);

//Power-up helpers (Zejin; Used in player.c)
void player_init_powerups(struct Player* p);
void player_activate_powerup(struct Player* p, PowerUpType t, float duration_sec);
void player_powerups_tick(struct Player* p, float dt);
void player_recompute_mods(struct Player* p);

#endif // !PLAYER_HEADER
