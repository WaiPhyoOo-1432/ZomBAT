//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#ifndef CONSUMABLES_HEADER
#define CONSUMABLES_HEADER

#include <stdint.h>

//Types
typedef enum ConsumableType {
    CON_NONE = 0,
    CON_MEDPACK,        // +3 HP (clamped to max)
    CON_DAMAGE_PILL,    // +2 base damage (permanent)
    CON_WATER_BOTTLE,   // +stamina cap & regen
    CON__COUNT
} ConsumableType;

typedef struct {
    ConsumableType type;
    int            count;   // stack size
} ConsumableSlot;

#define MAX_CONSUMABLE_SLOTS 4

typedef struct {
    ConsumableSlot slots[MAX_CONSUMABLE_SLOTS];
} ConsumableInv;
struct Player;

//API
void consumable_inv_init(ConsumableInv* bag);

void player_add_consumable(struct Player* p, ConsumableType t);
void player_use_consumable(struct Player* p, ConsumableType t);

const char* consumable_short_name(ConsumableType t);
const char* consumable_desc(ConsumableType t);

#endif // !CONSUMABLES_HEADER
