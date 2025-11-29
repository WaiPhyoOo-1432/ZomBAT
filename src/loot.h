//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#ifndef LOOT_H
#define LOOT_H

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
    LootKind    kind;           // powerup vs consumable

    PowerUpType    type;
    ConsumableType ctype;

    float       duration;       // duration (ignored for consumables)
    CP_Vector   pos;
    float       radius;         // pickup radius
    float       t;              // local timer
    float       max_time;       // <0 = never despawn, >0 = lifetime in seconds
} Loot;

#define LOOT_MAX          64
#define LOOT_PICK_RADIUS  60.0f     
#define LOOT_VIS_RADIUS   20.0f // draw

typedef struct LootPool {
    Loot items[LOOT_MAX];
} LootPool;

//lifespan
void loot_init(LootPool* lp);
int  loot_spawn(LootPool* lp, PowerUpType t, float duration, CP_Vector pos);

void loot_update_all(LootPool* lp, float dt, struct Player* p);

//render
void loot_render_all(const LootPool* lp, float ox, float oy);

//debug/config functions; spawner at cursor
void loot_spawn_at_cursor_world(LootPool* lp, PowerUpType t, float duration, float ox, float oy);
void loot_spawn_consumable_at_cursor_world(LootPool* lp, ConsumableType ct, float ox, float oy);

int  loot_spawn_consumable(LootPool* lp, ConsumableType ct, CP_Vector pos);
void loot_enemy_drop(LootPool* lp, CP_Vector base_pos);
#endif // !LOOT_H