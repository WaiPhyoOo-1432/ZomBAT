#pragma once
#include <stdint.h>
#include "cprocessing.h"
#include "powerups.h"
#include "player.h"
#include "consumables.h"

typedef enum LootKind {
    LOOT_KIND_POWERUP = 0,
    LOOT_KIND_CONSUMABLE
} LootKind;

typedef struct Loot {
    uint8_t     alive;          // 1 = visible on floor
    LootKind    kind;           // NEW: powerup or consumable?

    PowerUpType    type;        // used if kind == LOOT_KIND_POWERUP
    ConsumableType ctype;       // used if kind == LOOT_KIND_CONSUMABLE

    float       duration;       // powerup duration (ignored for consumables)
    CP_Vector   pos;            // world position
    float       radius;         // pickup radius / visual size
    float       t;              // local timer for bobbing/alpha
} Loot;

#define LOOT_MAX          64
#define LOOT_PICK_RADIUS  60.0f     // world units (touch to pick up)
#define LOOT_VIS_RADIUS   20.0f     // draw size

// global-ish container (simple for now)
typedef struct LootPool {
    Loot items[LOOT_MAX];
} LootPool;

// lifecycle
void loot_init(LootPool* lp);
int  loot_spawn(LootPool* lp, PowerUpType t, float duration, CP_Vector pos);

// simulation & gameplay
void loot_update_all(LootPool* lp, float dt, struct Player* p);

// rendering
void loot_render_all(const LootPool* lp, float ox, float oy);

//debug spawner at cursor
void loot_spawn_at_cursor_world(LootPool* lp, PowerUpType t, float duration, float ox, float oy);
void loot_spawn_consumable_at_cursor_world(LootPool* lp, ConsumableType ct, float ox, float oy);

int  loot_spawn_consumable(LootPool* lp, ConsumableType ct, CP_Vector pos);

