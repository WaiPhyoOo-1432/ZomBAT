//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#include "consumables.h"
#include "player.h"
#include "audio.h"
#include "particle.h"

//Basic inventory helpers
void consumable_inv_init(ConsumableInv* bag)
{
    if (!bag) return;
    for (int i = 0; i < MAX_CONSUMABLE_SLOTS; ++i) {
        bag->slots[i].type = CON_NONE;
        bag->slots[i].count = 0;
    }
}

static void consumable_consume_slot(ConsumableSlot* s)
{
    if (!s) return;
    if (s->count > 0)
        s->count--;
    if (s->count <= 0) {
        s->count = 0;
        s->type = CON_NONE;
    }
}

//Player API
void player_add_consumable(struct Player* p, ConsumableType t)
{
    if (!p || t == CON_NONE) return;
    //Try to stack onto existing slot
    for (int i = 0; i < MAX_CONSUMABLE_SLOTS; ++i) {
        ConsumableSlot* s = &p->bag.slots[i];
        if (s->type == t && s->count < 3) {
            s->count++;
            return;
        }
    }

    //use empty slot if max stack/different type
    for (int i = 0; i < MAX_CONSUMABLE_SLOTS; ++i) {
        ConsumableSlot* s = &p->bag.slots[i];
        if (s->type == CON_NONE || s->count <= 0) {
            s->type = t;
            s->count = 1;
            return;
        }
    }
}

//consume consumable
void player_use_consumable(struct Player* p, ConsumableType t)
{
    if (!p || t == CON_NONE) return;

    //Find a slot that has this consumable
    ConsumableSlot* slot = NULL;
    for (int i = 0; i < MAX_CONSUMABLE_SLOTS; ++i) {
        if (p->bag.slots[i].type == t && p->bag.slots[i].count > 0) {
            slot = &p->bag.slots[i];
            break;
        }
    }
    if (!slot) return; // none to use
    sound_play_spam(19);

    switch (t) {
    case CON_MEDPACK:
        // heal 1 HP, clamp to max HP
        p->hurtbox.curHP += 2.0f;
        if (p->hurtbox.curHP > p->hurtbox.maxHP)
            p->hurtbox.curHP = p->hurtbox.maxHP;
        break;

    case CON_DAMAGE_PILL:
        // permanent +2 base damage
        p->base_light_damage += 2.0f;
        p->base_heavy_damage += 2.0f;
        break;

    case CON_WATER_BOTTLE: {
        // increase stamina cap & regen, with hard cap 100
        const float STAM_CAP = 100.0f;

        p->stamina_max += 20.0f;
        if (p->stamina_max > STAM_CAP)
            p->stamina_max = STAM_CAP;

        // boost regen a bit
        // p->stamina_regen_rate += 5.0f;

        // feel-good effect: refill to new max
        p->stamina = p->stamina_max;
        break;
    }

    default:
        break;
    }

    consumable_consume_slot(slot);
}

//name of consumable
const char* consumable_short_name(ConsumableType t)
{
    switch (t) {
    case CON_MEDPACK:      return "MED";
    case CON_DAMAGE_PILL:  return "PILL";
    case CON_WATER_BOTTLE: return "H2O";
    default:               return "";
    }
}

const char* consumable_desc(ConsumableType t)
{
    switch (t)
    {
    case CON_MEDPACK:
        return  "Med Pack\n\n"
            "Yeowchh! That's a Deep Wound. Better Patch it up Quick!\n\n"
            "Heals HP by 3";
    case CON_DAMAGE_PILL:
        return  "Pills\n\n"
            "I don't think this is Legal... But the world is already ending soooo...\n\n"
            "Increases DMG by 1 (Permanent)";
    case CON_WATER_BOTTLE:
        return  "H20\n\n"
            "Remember to drink it everyday!\n\n"
            "Increases Max Stamina & Stamina Regen\n"
            "(Permanent)";
    case CON_NONE:
    default:
        return "";
    }
}
