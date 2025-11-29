//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#include "powerups.h"

//Internal helpers
static PowerUp make_base(PowerUpType t, float duration_sec, PowerUpMods m, int stackable) {
    PowerUp p = powerup_default();
    p.type = t;
    p.mods = m;
    p.duration = duration_sec;
    p.time_left = duration_sec;
    p.stackable = (uint8_t)(stackable ? 1 : 0);
    p.active = 1;
    return p;
}

//Public defaults
PowerUpMods powerup_mods_default(void) {
    PowerUpMods m;
    m.dmg_add = 0.0f;
    m.dmg_mult = 1.0f;
    m.atk_cd_mult = 1.0f;
    m.atk_cd_add = 0.0f;
    m.knockback_mult = 1.0f;
    m.invincible = 0;
    return m;
}

PowerUp powerup_default(void) {
    PowerUp p;
    p.type = PU_NONE;
    p.mods = powerup_mods_default();
    p.duration = 0.0f;
    p.time_left = 0.0f;
    p.stackable = 0;
    p.active = 0;
    return p;
}

//power-ups

// "One hit wonder" 
// DMG set to 999
PowerUp powerup_make_one_hit_wonder(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.dmg_mult = 999.0f;        // if base damage is 1, this becomes 999
    return make_base(PU_ONE_HIT_WONDER, duration_sec, m, 0);
}

// "Arms Never Tired": increases swing speed (2s -> 1s).
// multiplier, 0.5x CD.
PowerUp powerup_make_arms_never_tired(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.atk_cd_mult = 0.2f;       // halve the cooldown
    return make_base(PU_ARMS_NEVER_TIRED, duration_sec, m, /*stackable=*/0);
}

// "Further Knockback": increases KB distance
// multiplier, 1.5x (was 2x) on velocity
PowerUp powerup_make_further_knockback(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.knockback_mult = 1.5f;   // tune this (2.0–3.0 feels “fly far”)
    return make_base(PU_FURTHER_KNOCKBACK, duration_sec, m, /*stackable=*/0);
}

PowerUp powerup_make_invincible(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.invincible = 1;    // mark this PU as giving invincibility
    return make_base(PU_INVINCIBLE, duration_sec, m, /*stackable=*/0);
}

// "Frenzy Mode": Damage > 10, Attack Speed > 0.5s. 
//EXCLUSIVE STATE: strong damage boost + cap cooldown at 0.5s using mult.
PowerUp powerup_make_frenzy_mode(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.dmg_add = 10.0f;      // add 10 damage per hit
    m.atk_cd_mult = 0.2f;       //cd 1.0s -> 0.2s
    return make_base(PU_FRENZY_MODE, duration_sec, m, /*stackable=*/1);
}

//Slot helpers
void powerup_slots_init(PowerUpSlots* inv) {
    if (!inv) return;
    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        inv->slots[i].occupied = 0;
        inv->slots[i].item = powerup_default();
    }
}

int powerup_slots_add(PowerUpSlots* inv, const PowerUp* p) {
    if (!inv || !p) return -1;
    if (p->type == PU_FRENZY_MODE) return -1; //Frenzy is a state, not a slot item
    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        if (!inv->slots[i].occupied) {
            inv->slots[i].occupied = 1;
            inv->slots[i].item = *p;
            return i;
        }
    }
    return -1;
}

void powerup_slots_remove(PowerUpSlots* inv, int slot_index) {
    if (!inv) return;
    if (slot_index < 0 || slot_index >= MAX_POWERUP_SLOTS) return;
    inv->slots[slot_index].occupied = 0;
    inv->slots[slot_index].item = powerup_default();
}

//Lifetime tick
void powerup_tick(PowerUp* p, float dt) {
    if (!p || !p->active) return;
    if (p->duration <= 0.0f) return; // permanent
    p->time_left -= dt;
    if (p->time_left <= 0.0f) {
        p->time_left = 0.0f;
        p->active = 0; // expired
    }
}

//*****POWER SLOTS SECTION*****
//get powerup name
const char* powerup_type_name(PowerUpType t) {
    switch (t) {
    case PU_ONE_HIT_WONDER:   return "One Hit Wonder";
    case PU_ARMS_NEVER_TIRED: return "Arms Never Tired";
    case PU_FURTHER_KNOCKBACK: return "Further Knockback";  
    case PU_INVINCIBLE:        return "Invincible";
    case PU_FRENZY_MODE:      return "Frenzy";              // not used in slots per spec
    case PU_NONE:             return "Empty";
    default:                  return "Unknown";             // bug indicator
    }
}

//get powerup description
const char* powerup_type_desc(PowerUpType t) {
    switch (t) {
    case PU_ONE_HIT_WONDER:
        return "It only takes one hit.\n\n"
            "Knockback is no longer applied; take down zombies with only...\n\n"
            "ONE HIT.";
    case PU_ARMS_NEVER_TIRED:
        return "Is the bat lighter?\n\n"
            "Cooldown is reduced by 0.5×; swing faster!";
    case PU_FURTHER_KNOCKBACK:   
        return "Tense up those muscles!\n\n"
            "Zombie knockback is much further; velocity on hit significantly increased.";
    case PU_INVINCIBLE:
        return "\"THINK, MARK, THINK!\"\n\n"
            "Take no damage for a period of time;\n"
            "truly... In-";
    case PU_FRENZY_MODE:
        return "Blood rush!\n\n"
            "+10 damage and 0.2× attack cooldown for a short time.";
    case PU_NONE:
    default:
        return "";
    }
}

//Grant into a slot but keep it INACTIVE until the player presses E
void powerup_grant_unactivated(PowerUpSlots* inv, PowerUpType t, float duration_sec) {
    if (!inv) return;
    PowerUp p = powerup_default();
    switch (t) {
    case PU_ONE_HIT_WONDER:     p = powerup_make_one_hit_wonder(duration_sec);   break;
    case PU_ARMS_NEVER_TIRED:   p = powerup_make_arms_never_tired(duration_sec); break;
    case PU_FURTHER_KNOCKBACK:  p = powerup_make_further_knockback(duration_sec); break;
    case PU_INVINCIBLE:         p = powerup_make_invincible(duration_sec);       break; // NEW
    default: return;
    }
    p.active = 0;
    p.time_left = p.duration;
    (void)powerup_slots_add(inv, &p);
}

void powerup_activate_slot(PowerUpSlots* inv, int slot_index) {
    if (!inv) return;
    if (slot_index < 0 || slot_index >= MAX_POWERUP_SLOTS) return;
    if (!inv->slots[slot_index].occupied) return;

    PowerUp* it = &inv->slots[slot_index].item;
    if (it->type == PU_FRENZY_MODE) return; // exclude Frenzy from slots per spec
    it->active = 1;
    it->time_left = it->duration; // reset timer on activation
}

int powerup_activate_all_non_frenzy(PowerUpSlots* inv) {
    if (!inv) return 0;
    int activated = 0;

    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        PowerUpSlot* s = &inv->slots[i];
        if (!s->occupied) continue;
        if (s->item.type == PU_FRENZY_MODE) continue;   // exclude Frenzy
        if (!s->item.active) {
            s->item.active = 1;
            s->item.time_left = s->item.duration;
            activated += 1;
        }
    }
    return activated;
}