//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#ifndef POWERUPS_H
#define POWERUPS_H


#include <stdint.h> //for unsigned innt, dont want neg values

//enum
typedef enum PowerUpType {
    PU_NONE = 0,
    PU_ONE_HIT_WONDER,
    PU_ARMS_NEVER_TIRED,
    PU_FURTHER_KNOCKBACK, 
    PU_INVINCIBLE,          //NEW
    PU_FRENZY_MODE,
    PU__COUNT
} PowerUpType;

#ifndef PU_FRENZY
#define PU_FRENZY PU_FRENZY_MODE //make it easier to code
#endif

//base stats for player
typedef struct {
    float dmg_add;                  // damage bonus
    float dmg_mult;                 // multiply damage
    float atk_cd_mult;              // multiply attack cooldown
    float atk_cd_add;               // incase (debuff)
    float knockback_mult;           // multiply force
    int   invincible;               // 1 = invincibility
} PowerUpMods;

//powerup structure
typedef struct {
    PowerUpType type;
    uint8_t     active;     // 1 = on, 0 = expired
    uint8_t     stackable;  // 1 = can stack ; 0 = exclusive (i.e. frenzy)
    float       duration;   // total duration (seconds), 0 = permanent
    float       time_left;  // remaining time (seconds)
    PowerUpMods mods;       // modifiers this power-up grants
} PowerUp;

//Invensotry slots
#define MAX_POWERUP_SLOTS 3

typedef struct {
    int      occupied;
    PowerUp  item;
} PowerUpSlot;

typedef struct {
    PowerUpSlot slots[MAX_POWERUP_SLOTS];
} PowerUpSlots;

//API (init, add, remove, tick, clear)
void     powerup_slots_init(PowerUpSlots* ps);
int      powerup_slots_add(PowerUpSlots* ps, const PowerUp* p);
void     powerup_slots_remove(PowerUpSlots* ps, int index);
void     powerup_tick(PowerUp* p, float dt);

// Inventory helpers for UI/inactive-grant & mass-activate
void powerup_grant_unactivated(PowerUpSlots* inv, PowerUpType t, float duration_sec);
void powerup_activate_slot(PowerUpSlots* inv, int slot_index);
int powerup_activate_all_non_frenzy(PowerUpSlots* inv);


//Name & Desc of PowerUp for display 
const char* powerup_type_name(PowerUpType t);
const char* powerup_type_desc(PowerUpType t);

//Defaults and factory functions
PowerUpMods powerup_mods_default(void);
PowerUp     powerup_default(void);
PowerUp     powerup_make_one_hit_wonder(float dur);
PowerUp     powerup_make_arms_never_tired(float dur);
PowerUp     powerup_make_frenzy_mode(float dur);
PowerUp     powerup_make_further_knockback(float dur);
PowerUp     powerup_make_invincible(float dur);   // NEW
#endif // !POWERUPS_H