#include "util.h"
#include "collision.h"
#include "entity.h"
#include "hb.h"
#include "player.h"
#include "enemy.h"
#include "tutorial.h"
#include "audio.h"
#include "menu.h"
#include "Global.h"
#include "score.h"
#include "camera.h"
#include "tilemap.h"
#include "loot.h"
#include "ui.h"
#include "combo.h"
#include "chests.h"

// ---------------- GLOBALS (tutorial-only) ----------------

#define TUT_A3_NUM_ORBS 4

static int  g_tut_paused = 0;
static int  g_tut_leave = 0;

// NEW: area transition / fade
static int   g_tut_is_transitioning = 0;   // 1 while fading
static float g_tut_transition_t = 0.0f;    // timer
static const float g_tut_transition_duration = 1.0f; // total time (sec)
static int   g_tut_pending_area = -1;      // which area to teleport to mid-fade

static int  tut_frenzy_wave_spawned = 0;

//FRENZY BLINK TIMER
static float g_frenzy_blink_t = 0.0f;

static Timer tut_leave_timer;
static Timer tut_timer;          // how long the tutorial has been running

static ComboTracker tut_combo;
static Score        tut_score;
static LootPool     tut_loot;
static ChestPool    tut_chests;

// Popup combo over player
static float tut_combo_popup_t = 0.0f;
static int   tut_combo_popup_value = 0;
static const float COMBO_POPUP_DURATION = 0.6f;  // seconds

// enemies (separate array from world.c)
Enemy tut_enemyArr[MAX_ENEMIES];
static uint8_t tut_prev_alive[MAX_ENEMIES];
static int     tut_kill_count = 0;

// grid / level data – same idea as world.c
static int       tut_grid_collision[MAXGRID_I][MAXGRID_J];
static Entity    tut_collidables[MAXGRID_I * MAXGRID_J * 2];
static int       tut_r_grid_with_collision[MAXGRID_I * MAXGRID_J];
static CP_Vector tut_grid_sprite_layer[MAXGRID_I * MAXGRID_J];

// ---------------- TUTORIAL STAGES ----------------

typedef enum TutorialStage {
    // AREA 1 – Basic Controls
    TUT_A1_MOVE = 0,
    TUT_A1_DASH,
    TUT_A1_LIGHT,
    TUT_A1_HEAVY,
    TUT_A1_CHARGED,

    // AREA 2 – Zombies & Knockback
    TUT_A2_KNOCKBACK_LAUNCH,     // hit zombie to send it flying
    TUT_A2_KILL_ONE,             // kill that zombie
    TUT_A2_HIT_ENEMIES_TOGETHER, // launched zombie bumps another
    TUT_A2_FRENZY_KILLS,         // get enough kills to unlock frenzy
    TUT_A2_FRENZY_Q,             // press Q to activate
    TUT_A2_FRENZY_WAVE,          // NEW: kill 5 zombies while in Frenzy

    // AREA 3 – Powerups
    TUT_A3_PICKUP_POWERUP,       // walk over orb (we simulate with auto-give)
    TUT_A3_USE_SLOT,             // X/C/V
    TUT_A3_STACK_AND_E,          // E to activate all
    TUT_A3_DAMAGE_KILLS,         // kill some enemies with dmg buff
    TUT_A3_INFO_HOVER,           // explain reading slots (SPACE to continue)

    // AREA 4 – Consumables
    TUT_A4_PICKUP_CONSUMABLE,    // walk over
    TUT_A4_OPEN_CHEST,           // open a chest (SPACE to continue if we can’t detect)
    TUT_A4_USE_CONSUMABLE,       // 1/2/3/4
    TUT_A4_INFO_HOVER,           // explain hover (SPACE to continue)

    TUT_DONE
} TutorialStage;

//FOR RESPAWNING ORBS
typedef struct TutOrbSlot {
    PowerUpType type;
    CP_Vector   pos;            // fixed position on the wood
    float       respawn_timer;  // >0 = counting down to respawn
    int         loot_index;     // index into tut_loot.items, -1 if none
} TutOrbSlot;

static TutOrbSlot g_tut_orb_slots[TUT_A3_NUM_ORBS];

static TutorialStage g_tut_stage = TUT_A1_MOVE;
static CP_Vector     g_tut_last_pos;
static int           g_tut_enemy_spawned = 0;
// extra tutorial tracking
static int  tut_zombie_launched = 0;
static int  tut_enemies_bumped = 0;
static int  tut_frenzy_unlocked = 0;
static int  tut_stage_kill_baseline = 0;   // kill counter at stage start
static int  tut_charged_seen = 0;
static int  tut_pair_spawned = 0;
static int  tut_a3_first_zombie_spawned = 0; //For A3

// forward decls
static void tut_render(void);
static void tut_env_collision(void);
static void tut_update_stage(void);



//helpers
static void tut_teleport_to_area(int area_index);
static void tut_spawn_single_enemy_at(float offset_x, float offset_y);
static int tut_count_alive_enemies(void);
static void tut_get_area_tile_bounds(int area_index, int* imin, int* imax, int* jmin, int* jmax);
static void tut_spawn_area3_powerup_orbs(void);
static void tut_update_area3_orb_respawns(float dt);

// --------------------------------------------------
// INIT
// --------------------------------------------------

void tutorial_init(void)
{
    CP_Sound_StopGroup(CP_SOUND_GROUP_1);
    music_play(0);

    tut_zombie_launched = 0;
    tut_enemies_bumped = 0;
    tut_frenzy_unlocked = 0;
    tut_stage_kill_baseline = 0;
    tut_charged_seen = 0;
    tut_pair_spawned = 0;
    tut_frenzy_wave_spawned = 0;

    memset(tut_enemyArr, 0, sizeof(tut_enemyArr));
    memset(tut_prev_alive, 0, sizeof(tut_prev_alive));
    tut_kill_count = 0;

    tut_timer = timer_init(0.0f, 99999.0f);
    tut_leave_timer = timer_init(0.0f, 1.0f);

    // NOTE: pass &tut_collidables (pointer to the whole array)
    int total_size = load_level("map_tutorial",
        tut_collidables,
        tut_grid_collision,
        tut_r_grid_with_collision,
        tut_grid_sprite_layer);

    (void)total_size; // suppress unused warning if you don't use it

    camera_init();

    // Spawn player in some safe area
    player_init(&g_pl1, CIRCLE, CP_Vector_Set(800.0f, 800.0f),
        300.0f, 400.0f, 30.0f, 15.0f);

    // NEW: start in Area 1 (Quadrant 1 = top-left)
    tut_teleport_to_area(0);

    g_pl1.hurtbox.curHP = 10.0f;

    // Clean slates
    powerup_slots_init(&g_pl1.inv);
    consumable_inv_init(&g_pl1.bag);

    // Tutorial-local score / combo / loot / chests
    score_init(&tut_score);
    combo_init(&tut_combo, 7.0f);  // 7 sec window per combo
    loot_init(&tut_loot);
    chest_init(&tut_chests);

    //RESPAWN ORBS
    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i) {
        g_tut_orb_slots[i].type = PU_NONE;
        g_tut_orb_slots[i].pos = CP_Vector_Set(0.0f, 0.0f);
        g_tut_orb_slots[i].respawn_timer = 0.0f;
        g_tut_orb_slots[i].loot_index = -1;
    }

    g_tut_stage = TUT_A1_MOVE;
    g_tut_last_pos = g_pl1.player_body.pos;
    g_tut_enemy_spawned = 0;

    g_tut_paused = 0;
    g_tut_leave = 0;

    g_tut_is_transitioning = 0;
    g_tut_transition_t = 0.0f;
    g_tut_pending_area = -1;
}

// Activate powerups from slots in the tutorial.
// For simplicity we just activate any non-frenzy powerups and
// recompute the player's modifiers.


// --------------------------------------------------
// UPDATE
// --------------------------------------------------

void tutorial_update(void)
{
    // basic pause toggle
    if (CP_Input_KeyTriggered(KEY_ESCAPE)) {
        g_tut_paused = !g_tut_paused;
    }


    // lerp factor for pause/game over transitions
    float lerp = (g_tut_leave == 1)
        ? (tut_leave_timer.max_time - tut_leave_timer.current_time)
        / tut_leave_timer.max_time
        : tut_leave_timer.current_time / tut_leave_timer.max_time;

    if (g_tut_paused) {
        tut_render();

        ui_draw_pause_menu(lerp,
            &g_tut_paused,
            &(int){ 0 },   // show_ctrls (unused for tutorial)
            & g_tut_leave,
            & tut_leave_timer);

        return;
    }

    CP_Graphics_ClearBackground(CP_Color_CreateHex(white));

    timer_update(&tut_timer);

    // ---------------- HOTKEYS (SAME AS MAIN GAME) ----------------

    // Consumables config
    if (CP_Input_KeyTriggered(KEY_1))  player_use_consumable_slot(&g_pl1, 0);
    if (CP_Input_KeyTriggered(KEY_2))  player_use_consumable_slot(&g_pl1, 1);
    if (CP_Input_KeyTriggered(KEY_3))  player_use_consumable_slot(&g_pl1, 2);
    if (CP_Input_KeyTriggered(KEY_4))  player_use_consumable_slot(&g_pl1, 3);

    // Slot Hotkeys (tutorial version)
    if (CP_Input_KeyTriggered(KEY_X)) player_activate_slot(&g_pl1, 0);
    if (CP_Input_KeyTriggered(KEY_C)) player_activate_slot(&g_pl1, 1);
    if (CP_Input_KeyTriggered(KEY_V)) player_activate_slot(&g_pl1, 2);

    if (CP_Input_KeyTriggered(KEY_Q)) {
        if (tut_combo.frenzy_awarded) {
            player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f);
            score_on_frenzy(&tut_score); //+400 on score
        }
    }

    // Activate all Powerups with E
    if (CP_Input_KeyTriggered(KEY_E)) {
        int n = powerup_activate_all_non_frenzy(&g_pl1.inv);
        if (n > 0) {
            score_add(&tut_score, n * 20);
        }
        player_recompute_mods(&g_pl1);
    }

    // ---------------- INPUTS for tutorial ----------------
    /*
    if (CP_Input_KeyTriggered(KEY_R)) {
        tut_restart_current_stage();
    }
    if (CP_Input_KeyTriggered(KEY_B)) {
        tut_jump_prev_area();
    }
    if (CP_Input_KeyTriggered(KEY_N)) {
        tut_jump_next_area();
    }
    */
    // NOTE: For Frenzy, the tutorial already has special logic in TUT_A2_FRENZY_Q
    // that uses tut_frenzy_unlocked + player_activate_powerup.
    // So we DON'T duplicate the Q handler here to avoid double-activating it.

    // ---------------- SYSTEM UPDATES (OPTIONAL IN TUTORIAL) ----------------
    float dt = CP_System_GetDt();

    // Handle area fade transition (black screen + teleport mid-way)
    if (g_tut_is_transitioning) {
        g_tut_transition_t += dt;

        float half = g_tut_transition_duration * 0.5f;

        // At halfway point, perform the teleport once
        if (g_tut_transition_t >= half && g_tut_pending_area != -1) {
            tut_teleport_to_area(g_tut_pending_area);
            g_tut_pending_area = -1;  // ensure we only teleport once
        }

        // End transition after total duration
        if (g_tut_transition_t >= g_tut_transition_duration) {
            g_tut_is_transitioning = 0;
            g_tut_transition_t = 0.0f;
        }

        // While transitioning, we don't update tutorial logic further
        // (no enemy spawns / stage progression).
        // We still fall through to rendering so we can see the fade.
    }

    if (g_tut_is_transitioning) {
        // Skip gameplay updates during fade; just render current frame + overlay
        tut_render();
        return;
    }

    // advance loot timers and handle auto-pickup
    loot_update_all(&tut_loot, dt, &g_pl1);

    // update chests (hold F, open, spawn drops)
    chest_update_all(&tut_chests, dt, &tut_loot);

    // update combo system (needed if combo UI is visible / frenzy is awarded via kills)
    combo_update(&tut_combo, dt, &g_pl1);

    // decrement combo popup timer (copy of world.c logic)
    if (tut_combo_popup_t > 0.0f) {
        tut_combo_popup_t -= dt;
        if (tut_combo_popup_t < 0.0f)
            tut_combo_popup_t = 0.0f;
    }

    // Area 3: keep powerup orbs respawning
    if (g_tut_stage == TUT_A3_PICKUP_POWERUP ||
        g_tut_stage == TUT_A3_USE_SLOT ||
        g_tut_stage == TUT_A3_STACK_AND_E ||
        g_tut_stage == TUT_A3_DAMAGE_KILLS ||
        g_tut_stage == TUT_A3_INFO_HOVER) {

        tut_update_area3_orb_respawns(dt);
    }


    // ---------------- GAME LOGIC ----------------

    if (tut_leave_timer.max_time > 0.0f && g_tut_leave == 0) {
        timer_update(&tut_leave_timer);
    }

    // update player physics and attacks
    player_update(&g_pl1);
    tut_env_collision();

    // enemy collisions + update + kill detection

    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy* e = &tut_enemyArr[i];
        if (!e->is_alive) continue;

        // ---- 1) Player hitboxes vs enemy hurtbox (KNOCKBACK HERE) ----
        for (int hb = 0; hb < 3; ++hb) {
            int enemy_hit = HB_collision_check(&g_pl1.hitbox[hb], &e->body, &e->hurt_box, 0);

            if (enemy_hit) {
                // (you can add blood particles here if you want later)

                // stop current motion + AI
                e->body.acceleration = CP_Vector_Zero();
                e->body.velocity = CP_Vector_Zero();
                e->ai_status = 0;   // disable AI chase
                e->body.is_moving = 0;

                // direction from enemy to mouse (screen space)
                float forceX = CP_Input_GetMouseX() - e->body.pos_on_screen.x;
                float forceY = CP_Input_GetMouseY() - e->body.pos_on_screen.y;
                CP_Vector dir = CP_Vector_Normalize(CP_Vector_Set(forceX, forceY));

                // knockback multiplier from player (powerups)
                float kb = g_pl1.mod_knockback_mult;

                // impulse = direction * hitbox force * kb
                CP_Vector impulse = CP_Vector_Set(
                    dir.x * g_pl1.hitbox[hb].force * kb,
                    dir.y * g_pl1.hitbox[hb].force * kb);

                if (!e->body.is_static) {
                    e->body.velocity = impulse;
                    e->body.state = LAUNCHED;
                    e->body.cur_co_drag = e->body.ini_co_drag * 0.02f;
                    e->body.launched_time = 0.001f;
                }

                // tell tutorial that we *successfully* launched one
                tut_zombie_launched = 1;

                // mark hurtbox as hit (for damage etc.)
                is_Hit_HUB(&e->hurt_box, &g_pl1.hitbox[hb]);
            }
        }

        // ---- 2) Enemy hitbox vs player hurtbox ----
        if (!g_pl1.is_dashing && !g_pl1.invincible) {
            HB_collision_check(&e->hit_box, &g_pl1.player_body, &g_pl1.hurtbox, 1);
        }

        // ---- 3) Player body vs enemy body (no push during dash) ----
        if (!g_pl1.is_dashing) {
            entity_collision_check(&g_pl1.player_body, &e->body, 0);
        }

        // ---- 4) Enemy vs walls ----
        int e_indices[18];
        int e_sz = find_surrounding_tiles(
            e->body.pos.x, e->body.pos.y,
            tut_grid_collision, e_indices);

        for (int h = 0; h < e_sz; ++h) {
            if (!e->is_alive) break;

            if (e->body.state == LAUNCHED) {
                // dynamic collision while flying
                entity_collision_check(&e->body, &tut_collidables[e_indices[h]], 1);
            }
            else {
                // normal static collision while walking
                entity_collision_check(&e->body, &tut_collidables[e_indices[h]], 0);
            }
        }

        // ---- 5) Enemy vs enemy (for future multi-zombie, safe to keep) ----
        for (int j = i + 1; j < MAX_ENEMIES; ++j) {
            Enemy* b = &tut_enemyArr[j];
            if (!b->is_alive) continue;

            int dynamic = (e->body.state == LAUNCHED || b->body.state == LAUNCHED) ? 1 : 0;

            if (dynamic)
                enemy_collision_check(e, b, 1);
            else
                entity_collision_check(&e->body, &b->body, 0);
        }

        // ---- 6) Enemy AI update ----
        enemy_update(e, tut_enemyArr);

        // ---- 7) Kill detection for tutorial counters ----
        // ---- 7) Kill detection for tutorial counters ----
        if (tut_prev_alive[i] && !e->is_alive) {
            tut_kill_count++;

            // Combo and score, same idea as world.c
            combo_on_kill(&tut_combo);
            score_on_kill(&tut_score, tut_combo.count);

            // popup duration
            if (tut_combo.count > 0) {
                tut_combo_popup_value = tut_combo.count;
                tut_combo_popup_t = COMBO_POPUP_DURATION;
            }
        }
        tut_prev_alive[i] = (uint8_t)e->is_alive;
    }

    // enemy vs enemy collisions (for "hit zombies against each other")
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy* a = &tut_enemyArr[i];
        if (!a->is_alive) continue;

        for (int j = i + 1; j < MAX_ENEMIES; ++j) {
            Enemy* b = &tut_enemyArr[j];
            if (!b->is_alive) continue;

            int dynamic = (a->body.state == LAUNCHED || b->body.state == LAUNCHED) ? 1 : 0;
            enemy_collision_check(a, b, dynamic);

            if ((a->body.state == LAUNCHED && a->is_collided) ||
                (b->body.state == LAUNCHED && b->is_collided)) {
                tut_enemies_bumped = 1;
            }
        }
    }

    // stage progression (checks inputs + tut_kill_count, spawns enemy, etc.)
    tut_update_stage();

    // ---------------- RENDER ----------------
    tut_render();

    // Tutorial “game over”: if player dies, just go back to menu
    if (!g_pl1.is_alive) {
        CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
    }
}

// --------------------------------------------------
// EXIT
// --------------------------------------------------

void tutorial_exit(void)
{
    memset(tut_enemyArr, 0, sizeof(tut_enemyArr));
    memset(tut_prev_alive, 0, sizeof(tut_prev_alive));
}

// --------------------------------------------------
// INTERNAL HELPERS
// --------------------------------------------------

static int tut_count_alive_enemies(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (tut_enemyArr[i].is_alive) {
            ++count;
        }
    }
    return count;
}

// 64x64 grid; each area is one quadrant of 32x32 tiles
static void tut_get_area_tile_bounds(int area_index,
    int* imin, int* imax,
    int* jmin, int* jmax)
{
    switch (area_index) {
    case 0: // Area 1 – top-left
        *imin = 0;  *imax = 31;
        *jmin = 0;  *jmax = 31;
        break;

    case 1: // Area 2 – top-right
        *imin = 0;  *imax = 31;
        *jmin = 32; *jmax = 63;
        break;

    case 2: // Area 3 – bottom-left
        *imin = 32; *imax = 63;
        *jmin = 0;  *jmax = 31;
        break;

    case 3: // Area 4 – bottom-right
        *imin = 32; *imax = 63;
        *jmin = 32; *jmax = 63;
        break;

    default:
        // fallback: whole map
        *imin = 0;  *imax = 63;
        *jmin = 0;  *jmax = 63;
        break;
    }
}

// Spawn 4 powerup orbs around the centre platform in Area 3.
// Positions are given as tile offsets from g_tut_last_pos.
// Tweak the offsets (in tiles) if they are a bit off visually.
static void tut_spawn_area3_powerup_orbs(void)
{
    const float base_dx_tiles = 5.0f;
    const float base_dy_tiles = 5.0f;

    const float diag_dx_tiles = base_dx_tiles + 1.0f;  // 6
    const float diag_dy_tiles = base_dy_tiles + 1.0f;  // 6

    const float tile_offsets[TUT_A3_NUM_ORBS][2] = {
        { -diag_dx_tiles, -diag_dy_tiles }, // top-left
        {  diag_dx_tiles, -diag_dy_tiles }, // top-right
        { -diag_dx_tiles,  diag_dy_tiles }, // bottom-left
        {  diag_dx_tiles,  diag_dy_tiles }, // bottom-right
    };

    const PowerUpType orb_types[TUT_A3_NUM_ORBS] = {
        PU_INVINCIBLE,
        PU_FURTHER_KNOCKBACK,
        PU_ONE_HIT_WONDER,
        PU_ARMS_NEVER_TIRED
    };

    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i) {
        float world_x = g_tut_last_pos.x + tile_offsets[i][0] * GRID_WIDTH;
        float world_y = g_tut_last_pos.y + tile_offsets[i][1] * GRID_HEIGHT;

        CP_Vector pos = CP_Vector_Set(world_x, world_y);
        int idx = loot_spawn(&tut_loot, orb_types[i], 5.0f, pos);

        // Fill orb slot info for respawn
        g_tut_orb_slots[i].type = orb_types[i];
        g_tut_orb_slots[i].pos = pos;
        g_tut_orb_slots[i].respawn_timer = 0.0f;
        g_tut_orb_slots[i].loot_index = idx;

        if (idx >= 0) {
            tut_loot.items[idx].max_time = -1.0f; // never despawn on timer
        }
    }
}

static void tut_update_area3_orb_respawns(float dt)
{
    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i) {
        TutOrbSlot* slot = &g_tut_orb_slots[i];

        // If there is an orb assigned to this slot
        if (slot->loot_index >= 0) {
            Loot* L = &tut_loot.items[slot->loot_index];

            // It was picked up (or killed) -> start respawn timer
            if (!L->alive) {
                slot->loot_index = -1;
                slot->respawn_timer = 3.0f;   // 3 seconds until respawn
            }
        }
        else {
            // No orb currently present -> count down to respawn
            if (slot->respawn_timer > 0.0f) {
                slot->respawn_timer -= dt;

                if (slot->respawn_timer <= 0.0f) {
                    // Try to respawn at the same position & type
                    int idx = loot_spawn(&tut_loot, slot->type, 5.0f, slot->pos);
                    if (idx >= 0) {
                        tut_loot.items[idx].max_time = -1.0f;
                        slot->loot_index = idx;
                        slot->respawn_timer = 0.0f;
                    }
                    else {
                        // Loot pool was full, retry a bit later
                        slot->respawn_timer = 0.2f;
                    }
                }
            }
        }
    }
}

static void tut_spawn_single_enemy_at(float offset_x, float offset_y)
{
    // --- HARD LIMIT: only 1 zombie alive in the tutorial ---
    if (tut_count_alive_enemies() >= 1)
        return;

    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy* e = &tut_enemyArr[i];
        if (!e->is_alive) {
            CP_Vector pos = CP_Vector_Set(
                g_pl1.player_body.pos.x + offset_x,
                g_pl1.player_body.pos.y + offset_y);

            // Use the same movement stats as enemy_zombie_init,
            // but with a fixed 3 HP and NO g_Level scaling.
            e->enemy_type = ET_ZOMBIE;
            enemy_init(e,
                i,
                CIRCLE,
                pos,
                150.0f,   // max speed (same as zombie)
                200.0f,   // speed increase
                60.0f,    // drag
                3.0f);    // <<< fixed HP for tutorial

            break;
        }
    }
}

// Spawn exactly ONE zombie inside a given area index (0–3),
// with fixed tutorial HP = 3. Only spawns if no enemy alive.
static void tut_spawn_enemy_in_area(int area_index)
{
    if (tut_count_alive_enemies() >= 1)
        return;

    int imin, imax, jmin, jmax;
    tut_get_area_tile_bounds(area_index, &imin, &imax, &jmin, &jmax);

    int tile_i, tile_j;

    if (area_index == 1) {
        // ----- AREA 2 (Q2): circular-ish region around the quadrant centre -----
        int center_i = (imin + imax) / 2;  // rows
        int center_j = (jmin + jmax) / 2;  // cols

        int radius_tiles = 5;  // how "tight" you want it

        imin = center_i - radius_tiles;
        imax = center_i + radius_tiles;
        jmin = center_j - radius_tiles;
        jmax = center_j + radius_tiles;

        // Clamp to valid grid range [0, 63]
        if (imin < 0)  imin = 0;
        if (imax > 63) imax = 63;
        if (jmin < 0)  jmin = 0;
        if (jmax > 63) jmax = 63;

        tile_i = CP_Random_RangeInt(imin, imax + 1);
        tile_j = CP_Random_RangeInt(jmin, jmax + 1);
    }
    else if (area_index == 2) {
        // ----- AREA 3 (Q3): small left room -----
        // Z spot: (i=48, j=10); room vertical span: i = 44..52, j = 10
        // For a single spawn we can keep it random in that vertical strip:
        tile_j = 10;
        tile_i = 48;
    }
    else {
        // Default: anywhere in that quadrant
        tile_i = CP_Random_RangeInt(imin, imax + 1);
        tile_j = CP_Random_RangeInt(jmin, jmax + 1);
    }

    // Convert tile (i,j) -> world-space centre
    float cx = (tile_j + 0.5f) * GRID_WIDTH;
    float cy = (tile_i + 0.5f) * GRID_HEIGHT;

    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy* e = &tut_enemyArr[i];
        if (!e->is_alive) {
            e->enemy_type = ET_ZOMBIE;
            enemy_init(e,
                i,
                CIRCLE,
                CP_Vector_Set(cx, cy),
                150.0f,   // movement stats like normal zombie
                200.0f,
                60.0f,
                3.0f);    // fixed HP for tutorial
            break;
        }
    }
}



static void tut_spawn_n_enemies_in_area(int area_index, int count)
{
    if (count <= 0)
        return;

    int imin, imax, jmin, jmax;
    tut_get_area_tile_bounds(area_index, &imin, &imax, &jmin, &jmax);

    if (area_index == 1) {
        // ----- AREA 2 (Q2): tighten around centre -----
        int center_i = (imin + imax) / 2;
        int center_j = (jmin + jmax) / 2;
        int radius_tiles = 5;

        imin = center_i - radius_tiles;
        imax = center_i + radius_tiles;
        jmin = center_j - radius_tiles;
        jmax = center_j + radius_tiles;

        if (imin < 0)  imin = 0;
        if (imax > 63) imax = 63;
        if (jmin < 0)  jmin = 0;
        if (jmax > 63) jmax = 63;
    }
    else if (area_index == 2) {
        // ----- AREA 3 (Q3): left room strip -----
        imin = 44;   // rows
        imax = 52;
        jmin = 10;   // single column
        jmax = 10;
    }

    int spawned = 0;

    for (int n = 0; n < count; ++n) {
        if (spawned >= count)
            break;

        int tile_i = CP_Random_RangeInt(imin, imax + 1);
        int tile_j = CP_Random_RangeInt(jmin, jmax + 1);

        float cx = (tile_j + 0.5f) * GRID_WIDTH;
        float cy = (tile_i + 0.5f) * GRID_HEIGHT;

        for (int i = 0; i < MAX_ENEMIES; ++i) {
            Enemy* e = &tut_enemyArr[i];
            if (!e->is_alive) {
                e->enemy_type = ET_ZOMBIE;
                enemy_init(e,
                    i,
                    CIRCLE,
                    CP_Vector_Set(cx, cy),
                    150.0f,
                    200.0f,
                    60.0f,
                    3.0f);
                spawned++;
                break;
            }
        }
    }
}

// Spawn TWO zombies close to each other inside a given area (used for "bump them together" stage)
static void tut_spawn_two_enemies_together_in_area(int area_index)
{
    // We only want exactly 2 enemies for this exercise.
    // Clear any leftovers just in case.
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        tut_enemyArr[i].is_alive = 0;
        tut_prev_alive[i] = 0;
    }

    int imin, imax, jmin, jmax;
    tut_get_area_tile_bounds(area_index, &imin, &imax, &jmin, &jmax);

    // Use the center of the area as a base position
    int center_i = (imin + imax) / 2;
    int center_j = (jmin + jmax) / 2;

    float cx = (center_j + 0.5f) * GRID_WIDTH;
    float cy = (center_i + 0.5f) * GRID_HEIGHT;

    // Place 2 zombies side by side
    CP_Vector pos1 = CP_Vector_Set(cx - 80.0f, cy);
    CP_Vector pos2 = CP_Vector_Set(cx + 80.0f, cy);

    int spawned = 0;
    for (int i = 0; i < MAX_ENEMIES && spawned < 2; ++i) {
        Enemy* e = &tut_enemyArr[i];
        if (!e->is_alive) {
            CP_Vector pos = (spawned == 0) ? pos1 : pos2;

            e->enemy_type = ET_ZOMBIE;
            enemy_init(e,
                i,
                CIRCLE,
                pos,
                150.0f,   // same movement stats as zombies
                200.0f,
                60.0f,
                3.0f);    // fixed 3 HP for tutorial

            spawned++;
        }
    }
}

// Begin fade-out -> teleport -> fade-in transition to a given area
static void tut_start_transition_to_area(int area_index)
{
    g_tut_is_transitioning = 1;
    g_tut_transition_t = 0.0f;
    g_tut_pending_area = area_index;
}

// --------------------------------------------------
// TELEPORT BETWEEN AREAS (QUADRANTS)
// --------------------------------------------------
// area_index: 0 = Area1 (top-left)
//             1 = Area2 (top-right)
//             2 = Area3 (bottom-left)
//             3 = Area4 (bottom-right)
static void tut_teleport_to_area(int area_index)
{
    // Choose tile coordinates (row = i, col = j) for each area.
    // 64x64 grid, so 0..63 are valid.
    int tile_i = 16; // default
    int tile_j = 16;

    switch (area_index) {
    case 0: // Area 1 – top-left
        tile_i = 16;
        tile_j = 16;
        break;

    case 1: // Area 2 – top-right
        tile_i = 16;
        tile_j = 48;
        break;

    case 2: // Area 3 – bottom-left
        tile_i = 48;
        tile_j = 16;
        break;

    case 3: // Area 4 – bottom-right
        tile_i = 48;
        tile_j = 48;
        break;

    default:
        break;
    }

    // Convert tile (i,j) -> world position (center of that tile)
    float cx = (tile_j + 0.5f) * GRID_WIDTH;
    float cy = (tile_i + 0.5f) * GRID_HEIGHT;

    // move player
    g_pl1.player_body.pos.x = cx;
    g_pl1.player_body.pos.y = cy;

    // clear enemies so old ones don't follow across areas
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        tut_enemyArr[i].is_alive = 0;
        tut_prev_alive[i] = 0;
    }

    // remember for distance checks in that new area
    g_tut_last_pos = g_pl1.player_body.pos;
}

static void tut_update_stage(void)
{
    switch (g_tut_stage) {

        // ---------------- AREA 1 : BASIC CONTROLS ----------------
    case TUT_A1_MOVE: {
        if (CP_Input_KeyDown(KEY_W) ||
            CP_Input_KeyDown(KEY_A) ||
            CP_Input_KeyDown(KEY_S) ||
            CP_Input_KeyDown(KEY_D)) {
            g_tut_stage = TUT_A1_DASH;
        }
        break;
    }

    case TUT_A1_DASH: {
        if (g_pl1.is_dashing || CP_Input_KeyTriggered(KEY_LEFT_SHIFT)) {
            g_tut_stage = TUT_A1_LIGHT;
        }
        break;
    }

    case TUT_A1_LIGHT: {
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_1)) {
            g_tut_stage = TUT_A1_HEAVY;
        }
        break;
    }

    case TUT_A1_HEAVY: {
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_2)) {
            g_tut_stage = TUT_A1_CHARGED;
            tut_charged_seen = 0;
        }
        break;
    }

    case TUT_A1_CHARGED: {
        // rely on player.c's charged flag
        if (!tut_charged_seen && getCharged()) {
            tut_charged_seen = 1;
        }
        if (tut_charged_seen && !CP_Input_MouseDown(MOUSE_BUTTON_1)) {
            // FINISHED AREA 1 -> go to AREA 2 (quadrant 2)
            tut_zombie_launched = 0;
            tut_kill_count = 0;
            // OLD: tut_teleport_to_area(1);
            tut_start_transition_to_area(1);   // NEW: fade transition
            g_tut_stage = TUT_A2_KNOCKBACK_LAUNCH;
        }
        break;
    }

                       // ---------------- AREA 2 : ZOMBIES & KNOCKBACK ----------------
    case TUT_A2_KNOCKBACK_LAUNCH: {
        // spawn exactly one zombie in front of the player
        if (!g_tut_enemy_spawned) {
            tut_spawn_single_enemy_at(300.0f, 0.0f);
            g_tut_enemy_spawned = 1;
        }

        // once knockback system marks it as launched, move on
        if (tut_zombie_launched) {
            g_tut_stage = TUT_A2_KILL_ONE;
        }
        break;
    }

    case TUT_A2_KILL_ONE: {
        if (tut_kill_count >= 1) {
            g_tut_stage = TUT_A2_HIT_ENEMIES_TOGETHER;
            tut_enemies_bumped = 0;
            tut_pair_spawned = 0;  // reset so the pair is spawned once
            g_tut_enemy_spawned = 0;
        }
        break;
    }

    case TUT_A2_HIT_ENEMIES_TOGETHER: {
        // Spawn 2 zombies once, close to each other in Area 2
        if (!tut_pair_spawned) {
            tut_spawn_two_enemies_together_in_area(1);  // Area 2 = index 1
            tut_pair_spawned = 1;
        }

        // When a launched zombie collides with another, the main loop sets tut_enemies_bumped = 1
        if (tut_enemies_bumped) {
            // Move on to Frenzy build-up
            g_tut_stage = TUT_A2_FRENZY_KILLS;
            tut_stage_kill_baseline = tut_kill_count;

            // optional clean-up
            tut_pair_spawned = 0;
            tut_enemies_bumped = 0;
        }
        break;
    }

    case TUT_A2_FRENZY_KILLS: {
        if (tut_combo.frenzy_awarded) {
            tut_frenzy_unlocked = 1;
            g_tut_stage = TUT_A2_FRENZY_Q;
        }
        else {
            // keep exactly 0 or 1 zombie alive: spawn only if none are alive
            if (tut_count_alive_enemies() == 0) {
                // Area 2 is quadrant index 1
                tut_spawn_enemy_in_area(1);
            }
        }
        break;
    }

    case TUT_A2_FRENZY_Q: {
        // Wait for player to press Q to activate frenzy once
        if (tut_frenzy_unlocked && g_pl1.frenzy_active) {

            // NEW: start Frenzy wave instead of going straight to Area 3
            g_tut_stage = TUT_A2_FRENZY_WAVE;

            // Reset wave state
            tut_frenzy_wave_spawned = 0;      // we haven't spawned the wave yet

            // (Optional: also reset kill baseline if you still use it elsewhere)
            // tut_stage_kill_baseline = tut_kill_count;
        }
        break;
    }

    case TUT_A2_FRENZY_WAVE: {
        // 1) Spawn the wave ONCE when we first enter this stage
        if (!tut_frenzy_wave_spawned) {
            // Area 2 = index 1; spawn 5 zombies in that tightened area
            tut_spawn_n_enemies_in_area(1, 5);
            tut_frenzy_wave_spawned = 1;
        }

        // 2) Check if all enemies from this wave are dead
        if (tut_count_alive_enemies() == 0) {
            // clear any leftovers just in case
            for (int i = 0; i < MAX_ENEMIES; ++i) {
                tut_enemyArr[i].is_alive = 0;
                tut_prev_alive[i] = 0;
            }
            
            //reset combo
            combo_init(&tut_combo, 7.0f);
            // Move on to Area 3 (Powerups)
            g_tut_stage = TUT_A3_PICKUP_POWERUP;

            // Use your fade transition helper to teleport to Area 3 (index 2)
            tut_start_transition_to_area(2);
        }
        break;
    }

                        // ---------------- AREA 3 : POWERUPS ----------------
    case TUT_A3_PICKUP_POWERUP: {
        static int orbs_spawned = 0;

        if (!orbs_spawned) {
            tut_spawn_area3_powerup_orbs();
            orbs_spawned = 1;
        }

        float dist = CP_Vector_Distance(g_pl1.player_body.pos, g_tut_last_pos);
        if (dist > 150.0f) {
            g_tut_stage = TUT_A3_USE_SLOT;
        }
        break;
    }

    case TUT_A3_USE_SLOT: {
        if (CP_Input_KeyTriggered(KEY_X) ||
            CP_Input_KeyTriggered(KEY_C) ||
            CP_Input_KeyTriggered(KEY_V)) {
            g_tut_stage = TUT_A3_STACK_AND_E;
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            tut_stage_kill_baseline = tut_kill_count;
        }
        break;
    }

    case TUT_A3_STACK_AND_E: {
        if (!tut_a3_first_zombie_spawned) {
            // Area 3 (index 2) – will use the left-room rules
            tut_spawn_enemy_in_area(2);
            tut_a3_first_zombie_spawned = 1;
        }

        if (CP_Input_KeyTriggered(KEY_E)) {
            player_recompute_mods(&g_pl1);
            g_tut_stage = TUT_A3_DAMAGE_KILLS;
            powerup_grant_unactivated(&g_pl1.inv, PU_ONE_HIT_WONDER, 5.0f);
        }
        break;
    }

    case TUT_A3_DAMAGE_KILLS: {
        int kills_since = tut_kill_count - tut_stage_kill_baseline;

        if (kills_since >= 4) {
            g_tut_stage = TUT_A3_INFO_HOVER;
        }
        else {
            // keep at most 1 alive at a time, always in Q3 left room
            if (tut_count_alive_enemies() == 0) {
                tut_spawn_enemy_in_area(2);
            }
        }
        break;
    }

    case TUT_A3_INFO_HOVER: {
        if (CP_Input_KeyTriggered(KEY_SPACE)) {
            // FINISHED AREA 3 -> go to AREA 4 (quadrant 4)
            g_tut_stage = TUT_A4_PICKUP_CONSUMABLE;
            // OLD: tut_teleport_to_area(3);
            tut_start_transition_to_area(3);    // NEW
        }
        break;
    }

                          // ---------------- AREA 4 : CONSUMABLES ----------------
    case TUT_A4_PICKUP_CONSUMABLE: {
        static int given = 0;
        if (!given) {
            player_add_consumable(&g_pl1, CON_WATER_BOTTLE);
            player_add_consumable(&g_pl1, CON_MEDPACK);
            player_add_consumable(&g_pl1, CON_DAMAGE_PILL);
            given = 1;
        }
        float dist = CP_Vector_Distance(g_pl1.player_body.pos, g_tut_last_pos);
        if (dist > 150.0f) {
            g_tut_stage = TUT_A4_OPEN_CHEST;
        }
        break;
    }

    case TUT_A4_OPEN_CHEST: {
        // Later you can hook actual chest-open detection here.
        if (CP_Input_KeyTriggered(KEY_SPACE)) {
            g_tut_stage = TUT_A4_USE_CONSUMABLE;
        }
        break;
    }

    case TUT_A4_USE_CONSUMABLE: {
        if (CP_Input_KeyTriggered(KEY_1) ||
            CP_Input_KeyTriggered(KEY_2) ||
            CP_Input_KeyTriggered(KEY_3) ||
            CP_Input_KeyTriggered(KEY_4)) {
            g_tut_stage = TUT_A4_INFO_HOVER;
        }
        break;
    }

    case TUT_A4_INFO_HOVER: {
        if (CP_Input_KeyTriggered(KEY_SPACE)) {
            g_tut_stage = TUT_DONE;
        }
        break;
    }

    case TUT_DONE:
    default:
        break;
    }
}

static void tut_env_collision(void)
{
    int indices[18];
    int sz = find_surrounding_tiles(
        g_pl1.player_body.pos.x,
        g_pl1.player_body.pos.y,
        tut_grid_collision,
        indices);

    for (int h = 0; h < sz; ++h) {
        entity_collision_check(&g_pl1.player_body, &tut_collidables[indices[h]], 0);
    }
}

static void tut_render(void)
{
    camera_update(g_pl1.player_body.pos.x,
        g_pl1.player_body.pos.y,
        MAXGRID_J * GRID_WIDTH,
        MAXGRID_I * GRID_HEIGHT);

    // draw tile grid – NOTE: &tut_grid_sprite_layer
    tile_grid_render(tut_grid_sprite_layer,
        g_tilemap_map,
        32, 32, 64, 64, 64,
        MAXGRID_I, MAXGRID_J,
        &g_offset,
        FALSE);

    if (tut_combo.count > 0) {
        char buf[64];
        sprintf_s(buf, sizeof(buf), "COMBO x%d (%.1fs)", tut_combo.count, tut_combo.time_left);

        CP_Settings_Fill(CP_Color_CreateHex(black));
        CP_Settings_TextSize(20);
        CP_Font_Set(g_font);

        // anchor
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);

        CP_Font_DrawTextBox(buf, 30, 300, 300);
    }

    // player + enemies
    CP_Settings_Stroke(CP_Color_CreateHex(black));
    CP_Settings_StrokeWeight(3.0f);
    CP_Settings_Fill(CP_Color_CreateHex(white));

    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (tut_enemyArr[i].is_alive) {
            enemy_render(&tut_enemyArr[i]);
        }
    }

    if (g_pl1.is_alive) {
        player_render(&g_pl1);
    }

    ui_draw_frenzy_banner(
        tut_combo.frenzy_awarded,
        g_pl1.frenzy_active,
        &g_frenzy_blink_t
    );

    // NEW: render tutorial chests & loot
    chest_render_all(&tut_chests, g_offset.x, g_offset.y);
    loot_render_all(&tut_loot, g_offset.x, g_offset.y);

    // basic HUD (reusing your UI)
    ui_draw_powerup_slots(&g_pl1);
    ui_draw_consumable_slots(&g_pl1);
    ui_draw_status_bar(&g_pl1);
    ui_draw_top_hud(&tut_score, &tut_timer, 0);

    // Tutorial message bar
    const char* msg = "";

    switch (g_tut_stage) {
        // Area 1
    case TUT_A1_MOVE:
        msg = "Use W A S D to move around.";
        break;
    case TUT_A1_DASH:
        msg = "While moving, Hold SHIFT to DASH.";
        break;
    case TUT_A1_LIGHT:
        msg = "Left Click for LIGHT ATTACK.";
        break;
    case TUT_A1_HEAVY:
        msg = "Right Click for HEAVY ATTACK.";
        break;
    case TUT_A1_CHARGED:
        msg = "Hold Left Click to CHARGE, then release for a CHARGED ATTACK.";
        break;

        // Area 2
    case TUT_A2_KNOCKBACK_LAUNCH:
        msg = "Hit the zombie to send it flying. (TIP: Right-Click = Fly Further)";
        break;
    case TUT_A2_KILL_ONE:
        msg = "Now ELIMINATE the zombie.";
        break;
    case TUT_A2_HIT_ENEMIES_TOGETHER:
        msg = "Launch one zombie into another to STUN them.";
        break;
    case TUT_A2_FRENZY_KILLS:
        msg = "(DEFEAT ZOMBIES) Get a 6x combo to achieve FRENZY MODE.";
        break;
    case TUT_A2_FRENZY_Q:
        msg = "Frenzy ready! Press Q to activate it.";
        break;
    case TUT_A2_FRENZY_WAVE:
        msg = "FRENZY ACTIVATED! Use it to wipe out the horde effectively!";
        break;

        // Area 3
    case TUT_A3_PICKUP_POWERUP:
        msg = "Walk over powerup orbs to pick them up.";
        break;
    case TUT_A3_USE_SLOT:
        msg = "Use X / C / V to activate powerups in your slots.";
        break;
    case TUT_A3_STACK_AND_E:
        msg = "Powerups stack! Press E to activate ALL stored powerups at once.";
        break;
    case TUT_A3_DAMAGE_KILLS:
        msg = "Use your boosted knockback/damage to defeat 4 zombies.";
        break;
    case TUT_A3_INFO_HOVER:
        msg = "Hover the mouse over a powerup slot to read its description.\nPress SPACE to continue.";
        break;

        // Area 4
    case TUT_A4_PICKUP_CONSUMABLE:
        msg = "Walk towards consumables to pick them up.";
        break;
    case TUT_A4_OPEN_CHEST:
        msg = "Open chests to get loot and powerups. (Press SPACE after you understand.)";
        break;
    case TUT_A4_USE_CONSUMABLE:
        msg = "Use consumables with 1 / 2 / 3 / 4.";
        break;
    case TUT_A4_INFO_HOVER:
        msg = "Hover over consumable slots to read what they do.\nPress SPACE to finish the tutorial.";
        break;

    case TUT_DONE:
        msg = "Tutorial complete! Press ESC to return to the main menu.";
        break;
    default:
        break;
    }

    // If we are currently in a fade / teleport, override the hint text
    if (g_tut_is_transitioning) {
        msg = "AREA COMPLETE: TELEPORTING...";
    }

    if (msg && msg[0]) {
        float w = (float)CP_System_GetWindowWidth();
        float h = (float)CP_System_GetWindowHeight();
        float panel_w = w * 0.7f;
        float panel_h = 60.0f;
        float panel_y = h - 700.0f;   // higher than the bottom UI bar

        CP_Settings_RectMode(CP_POSITION_CENTER);
        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
        CP_Graphics_DrawRect(w * 0.5f, panel_y, panel_w, panel_h);

        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
        CP_Settings_TextSize(22);
        CP_Font_Set(g_font);
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Font_DrawText(msg, w * 0.5f, panel_y);
    }

    // --- AREA TRANSITION FADE OVERLAY ---
    if (g_tut_is_transitioning) {
        float half = g_tut_transition_duration * 0.5f;
        float alpha = 0.0f;

        if (g_tut_transition_t <= half) {
            // fade out: 0 -> 255
            alpha = (g_tut_transition_t / half) * 255.0f;
        }
        else {
            // fade in: 255 -> 0
            float t2 = (g_tut_transition_t - half) / half;  // 0..1
            alpha = (1.0f - t2) * 255.0f;
        }

        if (alpha < 0.0f)   alpha = 0.0f;
        if (alpha > 255.0f) alpha = 255.0f;

        float w = (float)CP_System_GetWindowWidth();
        float h = (float)CP_System_GetWindowHeight();

        CP_Settings_RectMode(CP_POSITION_CORNER);
        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, (int)alpha));
        CP_Graphics_DrawRect(0.0f, 0.0f, w, h);
    }
}
