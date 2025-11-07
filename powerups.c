#include "powerups.h"
#include <string.h> // for memset if needed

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

// "One hit wonder": One shot
// Choice: set huge flat add OR huge multiplier.
// Using multiplier keeps numbers readable across systems.
PowerUp powerup_make_one_hit_wonder(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.dmg_mult = 999.0f;        // if base damage is 1, this becomes 999
    return make_base(PU_ONE_HIT_WONDER, duration_sec, m, 0);
}

// "Arms Never Tired": increases swing speed (2s -> 1s).
// If attack_cd is multiplied, we want 0.5x CD.
PowerUp powerup_make_arms_never_tired(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.atk_cd_mult = 0.5f;       // halve the cooldown
    return make_base(PU_ARMS_NEVER_TIRED, duration_sec, m, /*stackable=*/0);
}

// "Frenzy Mode": Damage > 10, Attack Speed > 0.5s.
// Interpret as: strong damage boost + cap cooldown at 0.5s using mult (approx).
PowerUp powerup_make_frenzy_mode(float duration_sec) {
    PowerUpMods m = powerup_mods_default();
    m.dmg_add = 10.0f;      // add 10 damage per hit
    m.atk_cd_mult = 0.2f;       // at least twice as fast (cap to 0.5s in your player code if needed)
    return make_base(PU_FRENZY_MODE, duration_sec, m, /*stackable=*/1);
}

// --------- Slot helpers ---------
void powerup_slots_init(PowerUpSlots* inv) {
    if (!inv) return;
    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        inv->slots[i].occupied = 0;
        inv->slots[i].item = powerup_default();
    }
}

int powerup_slots_add(PowerUpSlots* inv, const PowerUp* p) {
    if (!inv || !p) return -1;
    // simple rule: put it in the first empty slot
    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        if (!inv->slots[i].occupied) {
            inv->slots[i].occupied = 1;
            inv->slots[i].item = *p;
            return i;
        }
    }
    return -1; // no space
}

void powerup_slots_remove(PowerUpSlots* inv, int slot_index) {
    if (!inv) return;
    if (slot_index < 0 || slot_index >= MAX_POWERUP_SLOTS) return;
    inv->slots[slot_index].occupied = 0;
    inv->slots[slot_index].item = powerup_default();
}

// --------- Lifetime tick ---------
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
const char* powerup_type_name(PowerUpType t) {
    switch (t) {
    case PU_ONE_HIT_WONDER:   return "One Hit Wonder";
    case PU_ARMS_NEVER_TIRED: return "Arms Never Tired";
    case PU_FRENZY_MODE:      return "Frenzy";          // not used in slots per spec
    case PU_NONE:             return "Empty";
    default:                  return "Unknown";
    }
}

// Grant into a slot but keep it INACTIVE until the player presses E
void powerup_grant_unactivated(PowerUpSlots* inv, PowerUpType t, float duration_sec) {
    if (!inv) return;
    PowerUp p = powerup_default();
    switch (t) {
    case PU_ONE_HIT_WONDER:   p = powerup_make_one_hit_wonder(duration_sec); break;
    case PU_ARMS_NEVER_TIRED: p = powerup_make_arms_never_tired(duration_sec); break;
    case PU_FRENZY_MODE:      p = powerup_make_frenzy_mode(duration_sec); break;
    default: return;
    }
    // keep it inactive in inventory until user activates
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

void powerup_activate_all_non_frenzy(PowerUpSlots* inv) {
    if (!inv) return;
    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        if (!inv->slots[i].occupied) continue;
        if (inv->slots[i].item.type == PU_FRENZY_MODE) continue; // exclude
        inv->slots[i].item.active = 1;
        inv->slots[i].item.time_left = inv->slots[i].item.duration;
    }
}