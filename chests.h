#pragma once
#include "cprocessing.h"
#include "loot.h"     // LootPool
#include "player.h"   // g_pl1

typedef struct Chest {
    int      alive;          // exists in world
    int      opened;         // already opened
    CP_Vector pos;           // world position
    float    radius;         // interact radius
    float    open_timer;     // how long F has been held
    float    open_time_needed; // seconds to open
} Chest;

#define CHEST_MAX 16

typedef struct ChestPool {
    Chest items[CHEST_MAX];
} ChestPool;

void chest_init(ChestPool* cp);
int  chest_spawn(ChestPool* cp, CP_Vector pos);
void chest_update_all(ChestPool* cp, float dt, LootPool* loot);
void chest_render_all(const ChestPool* cp, float ox, float oy);

void chest_spawn_random_batch(
    ChestPool* cp,
    int        num_chests,
    CP_Vector  player_pos,
    float      world_w,
    float      world_h,
    float      min_dist_from_player);

void chest_refresh_every_n_levels(
    ChestPool* cp,
    int        current_level,
    int* last_refresh_level,
    int        levels_per_cycle,
    CP_Vector  player_pos,
    float      world_w,
    float      world_h,
    int        num_chests);
