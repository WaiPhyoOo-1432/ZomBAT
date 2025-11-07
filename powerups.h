#pragma once
#include <stdint.h>   // for uint8_t

//------------------------------
// 1) ENUMS / TYPES
//------------------------------
typedef enum PowerUpType {
    PU_NONE = 0,
    PU_ONE_HIT_WONDER,
    PU_ARMS_NEVER_TIRED,
    PU_FRENZY_MODE,       // matches powerups.c
    PU__COUNT
} PowerUpType;

// Optional alias so existing code using PU_FRENZY still compiles
#ifndef PU_FRENZY
#define PU_FRENZY PU_FRENZY_MODE
#endif

typedef struct {
    float dmg_add;      // flat damage bonus
    float dmg_mult;     // multiply damage
    float atk_cd_mult;  // multiply attack cooldown ( <1 = faster )
    float atk_cd_add;   // (optional)
} PowerUpMods;

typedef struct {
    PowerUpType type;
    uint8_t     active;     // 1 = on, 0 = expired
    uint8_t     stackable;  // 1 = can stack
    float       duration;   // total duration (seconds), 0 = permanent
    float       time_left;  // remaining time (seconds)
    PowerUpMods mods;       // modifiers this power-up grants
} PowerUp;

//------------------------------
// 2) INVENTORY (SLOTS)
//------------------------------
#define MAX_POWERUP_SLOTS 8

typedef struct {
    int      occupied;
    PowerUp  item;
} PowerUpSlot;

typedef struct {
    PowerUpSlot slots[MAX_POWERUP_SLOTS];
} PowerUpSlots;

//------------------------------
// 3) API (DECLS)
//------------------------------
void     powerup_slots_init(PowerUpSlots* ps);
int      powerup_slots_add(PowerUpSlots* ps, const PowerUp* p);
void     powerup_slots_remove(PowerUpSlots* ps, int index);
void     powerup_tick(PowerUp* p, float dt);

// Inventory helpers for UI/inactive-grant & mass-activate
void powerup_grant_unactivated(PowerUpSlots* inv, PowerUpType t, float duration_sec);
void powerup_activate_slot(PowerUpSlots* inv, int slot_index);
void powerup_activate_all_non_frenzy(PowerUpSlots* inv);

// Friendly name for UI
const char* powerup_type_name(PowerUpType t);

// Defaults and factory functions
PowerUpMods powerup_mods_default(void);
PowerUp     powerup_default(void);
PowerUp     powerup_make_one_hit_wonder(float dur);
PowerUp     powerup_make_arms_never_tired(float dur);
PowerUp     powerup_make_frenzy_mode(float dur);
