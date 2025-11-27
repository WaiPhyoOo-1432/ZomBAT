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
#include "particle.h"
#include <stdio.h>
#include <string.h>

// FOR RESPAWNING ORBS
typedef struct TutOrbSlot
{
    PowerUpType type;
    CP_Vector pos;       // fixed position on the wood
    float respawn_timer; // >0 = counting down to respawn
    int loot_index;      // index into tut_loot.items, -1 if none
} TutOrbSlot;

typedef struct TutConsSlot
{
    ConsumableType type;
    CP_Vector pos;
    float respawn_timer; // >0 = counting down to respawn
    int loot_index;      // index into tut_loot.items, -1 if none
} TutConsSlot;

// ---------------- GLOBALS (tutorial-only) ----------------

// PARTICLES (tutorial only)
static ParticleSystem tut_blood_effect;

static char g_tut_messages[TUT_DONE + 1][TUT_MAX_MSG_LEN];

static void tut_load_messages(const char *filename);

static int g_tut_paused = 0;
static int g_tut_leave = 0;

// NEW: area transition / fade
static int g_tut_is_transitioning = 0;               // 1 while fading
static float g_tut_transition_t = 0.0f;              // timer
static const float g_tut_transition_duration = 1.0f; // total time (sec)
static int g_tut_pending_area = -1;                  // which area to teleport to mid-fade

static int tut_frenzy_wave_spawned = 0;

// FRENZY BLINK TIMER
static float g_frenzy_blink_t = 0.0f;

static Timer tut_leave_timer;
static Timer tut_timer; // how long the tutorial has been running

static ComboTracker tut_combo;
static Score tut_score;
static LootPool tut_loot;
static ChestPool tut_chests;

// Popup combo over player
static float tut_combo_popup_t = 0.0f;
static int tut_combo_popup_value = 0;
static const float COMBO_POPUP_DURATION = 0.6f; // seconds

// enemies (separate array from world.c)
Enemy tut_enemyArr[MAX_ENEMIES];
static uint8_t tut_prev_alive[MAX_ENEMIES];
static int tut_kill_count = 0;

// grid / level data – same idea as world.c
static int tut_grid_collision[MAXGRID_I][MAXGRID_J];
static Entity tut_collidables[MAXGRID_I * MAXGRID_J * 2];
static int tut_r_grid_with_collision[MAXGRID_I * MAXGRID_J];
static CP_Vector tut_grid_sprite_layer[MAXGRID_I * MAXGRID_J];

static TutOrbSlot g_tut_orb_slots[TUT_A3_NUM_ORBS];
static TutConsSlot g_tut_cons_slots[TUT_A4_NUM_CONS]; // NEW

static TutorialStage g_tut_stage = TUT_A1_MOVE;
static CP_Vector g_tut_last_pos;
static int g_tut_enemy_spawned = 0;
// extra tutorial tracking
static int tut_zombie_launched = 0;
static int tut_enemies_bumped = 0;
static int tut_frenzy_unlocked = 0;
static int tut_stage_kill_baseline = 0; // kill counter at stage start
static int tut_charged_seen = 0;
static int tut_pair_spawned = 0;
static int tut_a3_first_zombie_spawned = 0;     // For A3
static float tut_a3_enemy_respawn_timer = 0.0f; // for A3 DAMAGE_KILLS

// forward decls
static void tut_render(void);
static void tut_env_collision(void);
static void tut_update_stage(void);

// helpers
static void tut_teleport_to_area(int area_index);
static void tut_start_transition_to_area(int area_index);
static void tut_spawn_single_enemy_at(float offset_x, float offset_y);
static int tut_count_alive_enemies(void);
static void tut_get_area_tile_bounds(int area_index, int *imin, int *imax, int *jmin, int *jmax);
static void tut_spawn_area3_powerup_orbs(void);
static void tut_update_area3_orb_respawns(float dt);
static void tut_update_area4_consumable_respawns(float dt); // NEW
static void tut_spawn_area4_consumables(void);
static void tut_spawn_area4_chests(void); // NEW

static void tut_spawn_enemies_in_area(int area_index, int count);
static void tut_spawn_two_enemies_together_in_area(int area_index);

static void tut_restart_current_stage(void);
static void tut_jump_prev_area(void);
static void tut_jump_next_area(void);

static void tut_clear_enemies_and_score(void);
static void tut_effect_init(void);

// --------------------------------------------------
// INIT
// --------------------------------------------------

void tutorial_init(void)
{
    CP_Sound_StopGroup(CP_SOUND_GROUP_1);
    CP_Sound_StopGroup(CP_SOUND_GROUP_3);
    music_play(0);
    g_alpha_flag = FALSE;

    tut_load_messages("Assets/texts/tutorial_texts.txt");

    tut_zombie_launched = 0;
    tut_enemies_bumped = 0;
    tut_frenzy_unlocked = 0;
    tut_stage_kill_baseline = 0;
    tut_charged_seen = 0;
    tut_pair_spawned = 0;
    tut_frenzy_wave_spawned = 0;
    tut_a3_enemy_respawn_timer = 0.0f;

    tut_timer = timer_init(0.0f, 99999.0f);
    tut_leave_timer = timer_init(1.0f, 1.0f);

    g_hit_timer = timer_init(0.1f, 0.1f);

    g_hit_bool = FALSE;

    tut_effect_init();

    // use the helper instead of repeating code
    tut_clear_enemies_and_score();

    // NOTE: pass &tut_collidables (pointer to the whole array)
    int total_size = load_level("map_tutorial",
                                tut_collidables,
                                tut_grid_collision,
                                tut_r_grid_with_collision,
                                tut_grid_sprite_layer);
    (void)total_size;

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

    // loot / chests
    loot_init(&tut_loot);
    chest_init(&tut_chests);

    // ORB SLOTS (Area 3)
    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i)
    {
        g_tut_orb_slots[i].type = PU_NONE;
        g_tut_orb_slots[i].pos = CP_Vector_Set(0.0f, 0.0f);
        g_tut_orb_slots[i].respawn_timer = 0.0f;
        g_tut_orb_slots[i].loot_index = -1;
    }

    // CONSUMABLE SLOTS (Area 4) – simple init
    for (int i = 0; i < TUT_A4_NUM_CONS; ++i)
    {
        g_tut_cons_slots[i].type = CON_NONE;
        g_tut_cons_slots[i].pos = CP_Vector_Set(0.0f, 0.0f);
        g_tut_cons_slots[i].respawn_timer = 0.0f;
        g_tut_cons_slots[i].loot_index = -1;
    }

    // Initialise loot spawns
    tut_spawn_area3_powerup_orbs();
    tut_spawn_area4_consumables();
    tut_spawn_area4_chests();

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
    CP_Graphics_ClearBackground(CP_Color_CreateHex(white));
    // basic pause toggle
    if (CP_Input_KeyTriggered(KEY_ESCAPE))
    {
        g_tut_paused = !g_tut_paused;
    }

    // lerp factor for pause/game over transitions
    float lerp = (g_tut_leave == 1)
                     ? (tut_leave_timer.max_time - tut_leave_timer.current_time) / tut_leave_timer.max_time
                     : tut_leave_timer.current_time / tut_leave_timer.max_time;

    if (g_tut_paused)
    {
        tut_render();

        ui_draw_pause_menu(lerp,
                           &g_tut_paused,
                           &(int){0}, // show_ctrls (unused for tutorial)
                           &g_tut_leave,
                           &tut_leave_timer,
                           0);

        return;
    }

    if (!timer_update(&g_hit_timer))
    {
        g_hit_bool = FALSE;
    }

    //freeze hit
    if (g_hit_bool == TRUE) {
        tut_render();
        return;
    }

        timer_update(&tut_timer);

        // ---------------- HOTKEYS (SAME AS MAIN GAME) ----------------

        // Consumables config
        if (CP_Input_KeyTriggered(KEY_1))
            player_use_consumable_slot(&g_pl1, 0);
        if (CP_Input_KeyTriggered(KEY_2))
            player_use_consumable_slot(&g_pl1, 1);
        if (CP_Input_KeyTriggered(KEY_3))
            player_use_consumable_slot(&g_pl1, 2);
        if (CP_Input_KeyTriggered(KEY_4))
            player_use_consumable_slot(&g_pl1, 3);

        // Slot Hotkeys (tutorial version)
        if (CP_Input_KeyTriggered(KEY_X))
            player_activate_slot(&g_pl1, 0);
        if (CP_Input_KeyTriggered(KEY_C))
            player_activate_slot(&g_pl1, 1);
        if (CP_Input_KeyTriggered(KEY_V))
            player_activate_slot(&g_pl1, 2);

        if (CP_Input_KeyTriggered(KEY_Q))
        {
            if (tut_combo.frenzy_awarded)
            {
                player_activate_powerup(&g_pl1, PU_FRENZY, 10.0f);
                score_on_frenzy(&tut_score); // +400 on score
                score_popup_spawn(g_pl1.player_body.pos_on_screen.x, g_pl1.player_body.pos_on_screen.y, 400);
            }
        }

        // Activate all Powerups with E
        if (CP_Input_KeyTriggered(KEY_E))
        {
            int n = powerup_activate_all_non_frenzy(&g_pl1.inv);
            if (n > 0)
            {
                int pts = n * 20;
                score_add(&tut_score, pts);

                score_popup_spawn(g_pl1.player_body.pos_on_screen.x, g_pl1.player_body.pos_on_screen.y, pts);
            }
            player_recompute_mods(&g_pl1);
        }

        // ---------------- INPUTS for tutorial ----------------

        if (CP_Input_KeyTriggered(KEY_R))
        {
            tut_restart_current_stage();
        }
        if (CP_Input_KeyTriggered(KEY_B))
        {
            tut_jump_prev_area();
        }
        if (CP_Input_KeyTriggered(KEY_N))
        {
            tut_jump_next_area();
        }

        // NOTE: For Frenzy, the tutorial already has special logic in TUT_A2_FRENZY_Q
        // that uses tut_frenzy_unlocked + player_activate_powerup.
        // So we DON'T duplicate the Q handler here to avoid double-activating it.

        // ---------------- SYSTEM UPDATES (OPTIONAL IN TUTORIAL) ----------------
        float dt = CP_System_GetDt();

        // Handle area fade transition (black screen + teleport mid-way)
        if (g_tut_is_transitioning)
        {
            g_tut_transition_t += dt;

            float half = g_tut_transition_duration * 0.5f;

            // At halfway point, perform the teleport once
            if (g_tut_transition_t >= half && g_tut_pending_area != -1)
            {
                tut_teleport_to_area(g_tut_pending_area);
                g_tut_pending_area = -1; // ensure we only teleport once
            }

            // End transition after total duration
            if (g_tut_transition_t >= g_tut_transition_duration)
            {
                g_tut_is_transitioning = 0;
                g_tut_transition_t = 0.0f;
            }

            // While transitioning, we don't update tutorial logic further
            // (no enemy spawns / stage progression).
            // We still fall through to rendering so we can see the fade.
        }

        if (g_tut_is_transitioning)
        {
            // Skip gameplay updates during fade; just render current frame + overlay
            tut_render();
            return;
        }

        // advance loot timers and handle auto-pickup
        loot_update_all(&tut_loot, dt, &g_pl1);

        // update chests (hold F, open, spawn drops)
        chest_update_all(&tut_chests, dt, &tut_loot);

        // update combo system (needed if combo UI is visible / frenzy is awarded via kills)
        combo_update(&tut_combo, dt);

        // decrement combo popup timer (copy of world.c logic)
        if (tut_combo_popup_t > 0.0f)
        {
            tut_combo_popup_t -= dt;
            if (tut_combo_popup_t < 0.0f)
                tut_combo_popup_t = 0.0f;
        }

        score_popup_update(dt);

        // Area 3: keep powerup orbs respawning
        if (g_tut_stage == TUT_A3_PICKUP_POWERUP ||
            g_tut_stage == TUT_A3_USE_SLOT ||
            g_tut_stage == TUT_A3_STACK_AND_E ||
            g_tut_stage == TUT_A3_DAMAGE_KILLS ||
            g_tut_stage == TUT_A3_INFO_HOVER)
        {

            tut_update_area3_orb_respawns(dt);
            g_ai_status = 0;
        }

        // Area 4: keep consumables respawning
        if (g_tut_stage == TUT_A4_PICKUP_CONSUMABLE ||
            g_tut_stage == TUT_A4_OPEN_CHEST ||
            g_tut_stage == TUT_A4_USE_CONSUMABLE ||
            g_tut_stage == TUT_A4_INFO_HOVER)
        {

            tut_update_area4_consumable_respawns(dt);
        }

        // ---------------- GAME LOGIC ----------------

        if (tut_leave_timer.max_time > 0.0f && g_tut_leave == 0)
        {
            timer_update(&tut_leave_timer);
        }

        // update player physics and attacks
        player_update(&g_pl1);
        tut_env_collision();

        // enemy collisions + update + kill detection

        for (int i = 0; i < MAX_ENEMIES; ++i)
        {
            Enemy *e = &tut_enemyArr[i];
            if (!e->is_alive)
                continue;

            // ---- 1) Player hitboxes vs enemy hurtbox (KNOCKBACK HERE) ----
            for (int hb = 0; hb < 3; ++hb)
            {
                int enemy_hit = HB_collision_check(&g_pl1.hitbox[hb], &e->body, &e->hurt_box, 0);

                if (enemy_hit)
                {
                    // BLOOD + HIT SFX (same as world.c)
                    tut_blood_effect.position.x = e->body.pos.x;
                    tut_blood_effect.position.y = e->body.pos.y;
                    particleSystem_spawn(&tut_blood_effect, 400, 0, 0);

                    sound_play_spam(1);
                    sound_play_spam(2);

                    // stop current motion + AI
                    e->body.acceleration = CP_Vector_Zero();
                    e->body.velocity = CP_Vector_Zero();
                    e->ai_status = 0; // disable AI chase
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

                    if (!e->body.is_static)
                    {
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
            if (!g_pl1.is_dashing && !g_pl1.invincible)
            {
                HB_collision_check(&e->hit_box, &g_pl1.player_body, &g_pl1.hurtbox, 1);
            }

            // ---- 3) Player body vs enemy body (no push during dash) ----
            if (!g_pl1.is_dashing)
            {
                entity_collision_check(&g_pl1.player_body, &e->body, 0);
            }

            // ---- 4) Enemy vs walls ----
            int e_indices[18];
            int e_sz = find_surrounding_tiles(
                e->body.pos.x, e->body.pos.y,
                tut_grid_collision, e_indices);

            for (int h = 0; h < e_sz; ++h)
            {
                if (!e->is_alive)
                    break;

                if (e->body.state == LAUNCHED)
                {
                    // dynamic collision while flying
                    entity_collision_check(&e->body, &tut_collidables[e_indices[h]], 1);
                }
                else
                {
                    // normal static collision while walking
                    entity_collision_check(&e->body, &tut_collidables[e_indices[h]], 0);
                }
            }

            // ---- 5) Enemy vs enemy (for future multi-zombie, safe to keep) ----
            for (int j = i + 1; j < MAX_ENEMIES; ++j)
            {
                Enemy *b = &tut_enemyArr[j];
                if (!b->is_alive)
                    continue;

                int dynamic = (e->body.state == LAUNCHED || b->body.state == LAUNCHED) ? 1 : 0;

                if (dynamic)
                    enemy_collision_check(e, b, 1);
                else
                    entity_collision_check(&e->body, &b->body, 0);
            }

            // ---- 6) Enemy AI update ----
            uint8_t was_alive = (uint8_t)e->is_alive;
            float death_x = e->body.pos.x;
            float death_y = e->body.pos.y;

            enemy_update(e, tut_enemyArr);

            // ---- 7) Kill detection for tutorial counters ----
            if (was_alive && !e->is_alive)
            {
                tut_kill_count++;

                // Combo and score, same idea as world.c
                combo_on_kill(&tut_combo);
                score_on_kill(&tut_score, tut_combo.count);

                // score popup for the kill (same style as world.c)
                int mult = (tut_combo.count > 0) ? tut_combo.count : 1;
                int pts = BASE_KILL_POINTS * mult;

                float sx = death_x + g_offset.x;
                float sy = death_y + g_offset.y;
                score_popup_spawn(sx, sy, pts);

                // popup duration for COMBO "xN"
                if (tut_combo.count > 0)
                {
                    tut_combo_popup_value = tut_combo.count;
                    tut_combo_popup_t = COMBO_POPUP_DURATION;
                }
            }

            tut_prev_alive[i] = (uint8_t)e->is_alive;
        }

        // enemy vs enemy collisions (for "hit zombies against each other")
        for (int i = 0; i < MAX_ENEMIES; ++i)
        {
            Enemy *a = &tut_enemyArr[i];
            if (!a->is_alive)
                continue;

            for (int j = i + 1; j < MAX_ENEMIES; ++j)
            {
                Enemy *b = &tut_enemyArr[j];
                if (!b->is_alive)
                    continue;

                // if someone is flying, use dynamic collision
                int dynamic = (a->body.state == LAUNCHED || b->body.state == LAUNCHED) ? 1 : 0;

                if (dynamic)
                {
                    // remember flags BEFORE collision check
                    int was_coll_a = a->is_collided;
                    int was_coll_b = b->is_collided;

                    int hit = enemy_collision_check(a, b, 1);

                    if (hit)
                    {
                        int now_coll_a = a->is_collided;
                        int now_coll_b = b->is_collided;

                        // Only count if someone JUST became collided this call
                        int newly_bumped =
                            (now_coll_a && !was_coll_a) ||
                            (now_coll_b && !was_coll_b);

                        if (newly_bumped)
                        {
                            int step_a = a->body.bump_chain_step;
                            int step_b = b->body.bump_chain_step;

                            int prev_max = (step_a > step_b) ? step_a : step_b;
                            int step = prev_max + 1; // 1, 2, 3, ...

                            int pts = 50 * step;
                            score_add(&tut_score, pts);

                            float sx = (a->body.pos_on_screen.x +
                                        b->body.pos_on_screen.x) *
                                       0.5f;
                            float sy = (a->body.pos_on_screen.y +
                                        b->body.pos_on_screen.y) *
                                       0.5f;
                            score_popup_spawn(sx, sy, pts);

                            a->body.bump_chain_step = step;
                            b->body.bump_chain_step = step;

                            // for stage progression
                            tut_enemies_bumped = 1;
                        }
                    }
                }
                else
                {
                    // normal “push” collision when nobody is launched
                    entity_collision_check(&a->body, &b->body, 0);
                }
            }
        }

        // stage progression (checks inputs + tut_kill_count, spawns enemy, etc.)
        tut_update_stage();

        // ---------------- PARTICLES UPDATE ----------------
        particleSystem_update(&tut_blood_effect);
        particleSystem_update(&g_pl1.player_frenzy_effect);
        particleSystem_update(&g_pl1.player_powerup_effect);
        particleSystem_update(&g_pl1.player_consume_effect);
   

  

    // ---------------- RENDER ----------------
    tut_render();

    // Tutorial “game over”: if player dies, just go back to menu
    if (!g_pl1.is_alive)
    {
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

static void tut_clear_enemies_and_score(void)
{
    memset(tut_enemyArr, 0, sizeof(tut_enemyArr));
    memset(tut_prev_alive, 0, sizeof(tut_prev_alive));
    tut_kill_count = 0;

    combo_init(&tut_combo, 7.0f);
    score_init(&tut_score);
}

static void tut_effect_init(void)
{
    // Same settings as world_effect_init()
    tut_blood_effect = particleSystem_initialized(0, 0, 100, 100, PARTICLE_BLOOD, 600, 2, 2, 3.0f, 0.5f, 1.0f);

    // Player aura effect
    g_pl1.player_frenzy_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y,  100.0f, 100.0f, PARTICLE_FRENZY, 600, 2.0f, 2.0f, 20.0f, 0.5f, 0.2f);
    g_pl1.player_powerup_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, 100.0f, 100.0f, PARTICLE_POWER, 400, 2.0f, 2.0f, 10.0f, 1.0f, 0.2f);
    g_pl1.player_consume_effect = particleSystem_initialized(g_pl1.player_body.pos.x, g_pl1.player_body.pos.y, 100.0f, 100.0f, PARTICLE_CONSUME,400, 2.0f, 2.0f, 5.0f, 1.0f, 0.2f);
}

static void tut_restart_current_stage(void)
{
    // Clear enemies + combo + score
    tut_clear_enemies_and_score();

    // Reset extra tutorial flags
    tut_zombie_launched = 0;
    tut_enemies_bumped = 0;
    tut_frenzy_unlocked = 0;
    tut_stage_kill_baseline = 0;
    tut_pair_spawned = 0;
    tut_a3_first_zombie_spawned = 0;
    tut_a3_enemy_respawn_timer = 0.0f;

    switch (g_tut_stage)
    {

    case TUT_A1_MOVE:
    case TUT_A1_DASH:
    case TUT_A1_LIGHT:
    case TUT_A1_HEAVY:
    case TUT_A1_CHARGED:
        tut_teleport_to_area(0);
        g_tut_stage = g_tut_stage;
        break;

    case TUT_A2_KNOCKBACK_LAUNCH:
        tut_teleport_to_area(1);
        g_tut_stage = TUT_A2_KNOCKBACK_LAUNCH;
        g_tut_enemy_spawned = 0; // will cause the single zombie to spawn again
        break;

    case TUT_A2_KILL_ONE:
        tut_teleport_to_area(1);
        g_tut_stage = TUT_A2_KILL_ONE;
        tut_spawn_enemies_in_area(1, 1); // spawn one zombie in A2
        break;

    case TUT_A2_HIT_ENEMIES_TOGETHER:
        tut_teleport_to_area(1);
        g_tut_stage = TUT_A2_HIT_ENEMIES_TOGETHER;
        tut_enemies_bumped = 0;
        tut_pair_spawned = 0;
        tut_spawn_two_enemies_together_in_area(1);
        break;

    case TUT_A2_FRENZY_KILLS:
    case TUT_A2_FRENZY_Q:
    case TUT_A2_FRENZY_WAVE:
        tut_teleport_to_area(1);
        g_tut_stage = TUT_A2_FRENZY_KILLS;
        tut_stage_kill_baseline = tut_kill_count;
        // first zombie for building combo
        tut_spawn_enemies_in_area(1, 1);
        break;

    case TUT_A3_PICKUP_POWERUP:
    case TUT_A3_USE_SLOT:
    case TUT_A3_STACK_AND_E:
    case TUT_A3_DAMAGE_KILLS:
    case TUT_A3_INFO_HOVER:
        tut_teleport_to_area(2);
        g_tut_stage = g_tut_stage;
        break;

    case TUT_A4_PICKUP_CONSUMABLE:
    case TUT_A4_OPEN_CHEST:
    case TUT_A4_USE_CONSUMABLE:
    case TUT_A4_INFO_HOVER:
    case TUT_DONE:
    default:
        tut_teleport_to_area(3);
        g_tut_stage = g_tut_stage;
        break;
    }
}

static int tut_get_area_index_from_stage(TutorialStage s)
{
    if (s <= TUT_A1_CHARGED)
        return 0; // Area 1
    if (s <= TUT_A2_FRENZY_WAVE)
        return 1; // Area 2
    if (s <= TUT_A3_INFO_HOVER)
        return 2; // Area 3
    return 3;     // Area 4 / DONE
}

static void tut_jump_prev_area(void)
{
    int area = tut_get_area_index_from_stage(g_tut_stage);

    if (area == 0)
    {
        return;
    }

    --area;

    // Clear
    tut_clear_enemies_and_score();

    switch (area)
    {
    case 0: // go to Area 1 start
        tut_start_transition_to_area(0);
        g_tut_stage = TUT_A1_MOVE;
        break;

    case 1: // go to Area 2 start
        tut_start_transition_to_area(1);
        g_tut_stage = TUT_A2_KNOCKBACK_LAUNCH;
        g_tut_enemy_spawned = 0;
        break;

    case 2: // go to Area 3 start
        tut_start_transition_to_area(2);
        g_tut_stage = TUT_A3_PICKUP_POWERUP;
        break;

    default:
        break;
    }
}

static void tut_jump_next_area(void)
{
    int area = tut_get_area_index_from_stage(g_tut_stage);

    if (area >= 3)
    {
        return;
    }

    ++area;

    tut_clear_enemies_and_score();

    switch (area)
    {
    case 1:
        tut_start_transition_to_area(1);
        g_tut_stage = TUT_A2_KNOCKBACK_LAUNCH;
        g_tut_enemy_spawned = 0;
        break;

    case 2:
        tut_start_transition_to_area(2);
        g_tut_stage = TUT_A3_PICKUP_POWERUP;
        break;

    case 3:
        tut_start_transition_to_area(3);
        g_tut_stage = TUT_A4_PICKUP_CONSUMABLE;
        break;

    default:
        break;
    }
}

static int tut_count_alive_enemies(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; ++i)
    {
        if (tut_enemyArr[i].is_alive)
        {
            ++count;
        }
    }
    return count;
}

// 64x64 grid; each area is one quadrant of 32x32 tiles
static void tut_get_area_tile_bounds(int area_index,
                                     int *imin, int *imax,
                                     int *jmin, int *jmax)
{
    switch (area_index)
    {
    case 0: // Area 1 – top-left
        *imin = 0;
        *imax = 31;
        *jmin = 0;
        *jmax = 31;
        break;

    case 1: // Area 2 – top-right
        *imin = 0;
        *imax = 31;
        *jmin = 32;
        *jmax = 63;
        break;

    case 2: // Area 3 – bottom-left
        *imin = 32;
        *imax = 63;
        *jmin = 0;
        *jmax = 31;
        break;

    case 3: // Area 4 – bottom-right
        *imin = 32;
        *imax = 63;
        *jmin = 32;
        *jmax = 63;
        break;

    default:
        // fallback: whole map
        *imin = 0;
        *imax = 63;
        *jmin = 0;
        *jmax = 63;
        break;
    }
}

// Spawn 4 powerup orbs around the centre platform in Area 3.
// Positions are given as tile offsets from g_tut_last_pos.
// Tweak the offsets (in tiles) if they are a bit off visually.
static void tut_spawn_area3_powerup_orbs(void)
{
    // Centre tile of Area 3 (bottom-left quadrant)
    const int center_i = 48; // row (Y)
    const int center_j = 16; // column (X)
    const float center_x = (center_j + 0.5f) * GRID_WIDTH;
    const float center_y = (center_i + 0.5f) * GRID_HEIGHT;

    const float base_dx_tiles = 5.0f;
    const float base_dy_tiles = 5.0f;

    const float diag_dx_tiles = base_dx_tiles + 1.0f; // 6
    const float diag_dy_tiles = base_dy_tiles + 1.0f; // 6

    const float tile_offsets[TUT_A3_NUM_ORBS][2] = {
        {-diag_dx_tiles, -diag_dy_tiles}, // top-left
        {diag_dx_tiles, -diag_dy_tiles},  // top-right
        {-diag_dx_tiles, diag_dy_tiles},  // bottom-left
        {diag_dx_tiles, diag_dy_tiles},   // bottom-right
    };

    const PowerUpType orb_types[TUT_A3_NUM_ORBS] = {
        PU_INVINCIBLE,
        PU_FURTHER_KNOCKBACK,
        PU_ONE_HIT_WONDER,
        PU_ARMS_NEVER_TIRED};

    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i)
    {
        float world_x = center_x + tile_offsets[i][0] * GRID_WIDTH;
        float world_y = center_y + tile_offsets[i][1] * GRID_HEIGHT;

        CP_Vector pos = CP_Vector_Set(world_x, world_y);
        int idx = loot_spawn(&tut_loot, orb_types[i], 5.0f, pos);

        g_tut_orb_slots[i].type = orb_types[i];
        g_tut_orb_slots[i].pos = pos;
        g_tut_orb_slots[i].respawn_timer = 0.0f;
        g_tut_orb_slots[i].loot_index = idx;

        if (idx >= 0)
        {
            tut_loot.items[idx].max_time = -1.0f; // never despawn on timer
        }
    }
}

// Spawn 3 consumables around the centre platform in Area 4 (Q4).
// We reuse the "diamond" layout from Area 3 but without top-left.
static void tut_spawn_area4_consumables(void)
{
    // Centre tile of Area 4 (bottom-right quadrant)
    const int center_i = 48; // row (Y)
    const int center_j = 48; // column (X)
    const float center_x = (center_j + 0.5f) * GRID_WIDTH;
    const float center_y = (center_i + 0.5f) * GRID_HEIGHT;

    const float base_dx_tiles = 5.0f;
    const float base_dy_tiles = 5.0f;

    const float diag_dx_tiles = base_dx_tiles + 1.0f; // 6 tiles
    const float diag_dy_tiles = base_dy_tiles + 1.0f; // 6 tiles

    // No top-left, only top-right, bottom-left, bottom-right
    const float tile_offsets[TUT_A4_NUM_CONS][2] = {
        {diag_dx_tiles, -diag_dy_tiles}, // top-right
        {-diag_dx_tiles, diag_dy_tiles}, // bottom-left
        {diag_dx_tiles, diag_dy_tiles},  // bottom-right
    };

    const ConsumableType cons_types[TUT_A4_NUM_CONS] = {
        CON_WATER_BOTTLE,
        CON_MEDPACK,
        CON_DAMAGE_PILL};

    for (int i = 0; i < TUT_A4_NUM_CONS; ++i)
    {
        float world_x = center_x + tile_offsets[i][0] * GRID_WIDTH;
        float world_y = center_y + tile_offsets[i][1] * GRID_HEIGHT;

        CP_Vector pos = CP_Vector_Set(world_x, world_y);
        int idx = loot_spawn_consumable(&tut_loot, cons_types[i], pos);

        g_tut_cons_slots[i].type = cons_types[i];
        g_tut_cons_slots[i].pos = pos;
        g_tut_cons_slots[i].respawn_timer = 0.0f;
        g_tut_cons_slots[i].loot_index = idx;

        if (idx >= 0)
        {
            // Never despawn on timer in the tutorial
            tut_loot.items[idx].max_time = -1.0f;
        }
    }
}

static void tut_spawn_area4_chests(void)
{
    // Same centre as Area 4 consumables
    const int center_i = 48; // row (Y)
    const int center_j = 48; // column (X)
    const float center_x = (center_j + 0.5f) * GRID_WIDTH;
    const float center_y = (center_i + 0.5f) * GRID_HEIGHT;

    const float base_dx_tiles = 5.0f;
    const float base_dy_tiles = 5.0f;

    const float diag_dx_tiles = base_dx_tiles + 1.0f; // 6 tiles
    const float diag_dy_tiles = base_dy_tiles + 1.0f; // 6 tiles

    // "0" position: the missing top-left consumable
    float cons0_x = center_x + (-diag_dx_tiles) * GRID_WIDTH;
    float cons0_y = center_y + (-diag_dy_tiles) * GRID_HEIGHT;

    // Chests around that "0" in a 3x3 pattern:
    // [x] [ ] [x]
    // [ ] [0] [ ]
    // [x] [ ] [x]
    const float chest_offsets[4][2] = {
        {-GRID_WIDTH, -GRID_HEIGHT}, // top-left of 0
        {+GRID_WIDTH, -GRID_HEIGHT}, // top-right of 0
        {-GRID_WIDTH, +GRID_HEIGHT}, // bottom-left of 0
        {+GRID_WIDTH, +GRID_HEIGHT}  // bottom-right of 0
    };

    for (int i = 0; i < 4; ++i)
    {
        float x = cons0_x + chest_offsets[i][0];
        float y = cons0_y + chest_offsets[i][1];

        CP_Vector pos = CP_Vector_Set(x, y);
        chest_spawn(&tut_chests, pos);
    }
}

static void tut_update_area3_orb_respawns(float dt)
{
    for (int i = 0; i < TUT_A3_NUM_ORBS; ++i)
    {
        TutOrbSlot *slot = &g_tut_orb_slots[i];

        // If there is an orb assigned to this slot
        if (slot->loot_index >= 0)
        {
            Loot *L = &tut_loot.items[slot->loot_index];

            // It was picked up (or killed) -> start respawn timer
            if (!L->alive)
            {
                slot->loot_index = -1;
                slot->respawn_timer = 3.0f; // 3 seconds until respawn
            }
        }
        else
        {
            // No orb currently present -> count down to respawn
            if (slot->respawn_timer > 0.0f)
            {
                slot->respawn_timer -= dt;

                if (slot->respawn_timer <= 0.0f)
                {
                    // Try to respawn at the same position & type
                    int idx = loot_spawn(&tut_loot, slot->type, 5.0f, slot->pos);
                    if (idx >= 0)
                    {
                        tut_loot.items[idx].max_time = -1.0f;
                        slot->loot_index = idx;
                        slot->respawn_timer = 0.0f;
                    }
                    else
                    {
                        // Loot pool was full, retry a bit later
                        slot->respawn_timer = 0.2f;
                    }
                }
            }
        }
    }
}

static void tut_update_area4_consumable_respawns(float dt)
{
    for (int i = 0; i < TUT_A4_NUM_CONS; ++i)
    {
        TutConsSlot *slot = &g_tut_cons_slots[i];

        if (slot->loot_index >= 0)
        {
            // There is a consumable in this slot, check if it got picked up
            Loot *L = &tut_loot.items[slot->loot_index];

            if (!L->alive)
            {
                // picked up -> clear and start respawn timer
                slot->loot_index = -1;
                slot->respawn_timer = 3.0f; // 3s until respawn
            }
        }
        else
        {
            // No consumable currently, count down respawn timer
            if (slot->respawn_timer > 0.0f)
            {
                slot->respawn_timer -= dt;

                if (slot->respawn_timer <= 0.0f)
                {
                    // Try to respawn the same type at the same position
                    int idx = loot_spawn_consumable(&tut_loot, slot->type, slot->pos);
                    if (idx >= 0)
                    {
                        tut_loot.items[idx].max_time = -1.0f; // never timer-despawn
                        slot->loot_index = idx;
                        slot->respawn_timer = 0.0f;
                    }
                    else
                    {
                        // loot pool full, retry a bit later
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

    for (int i = 0; i < MAX_ENEMIES; ++i)
    {
        Enemy *e = &tut_enemyArr[i];
        if (!e->is_alive)
        {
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
                       150.0f, // max speed (same as zombie)
                       200.0f, // speed increase
                       60.0f,  // drag
                       3.0f);  // <<< fixed HP for tutorial

            break;
        }
    }
}

// Spawn `count` zombies inside the given area index (0–3).
// Uses tighter bounds for Area 2 and the left-room strip for Area 3.
static void tut_spawn_enemies_in_area(int area_index, int count)
{
    if (count <= 0)
        return;

    int imin, imax, jmin, jmax;
    tut_get_area_tile_bounds(area_index, &imin, &imax, &jmin, &jmax);

    // -----------------------
    // AREA 2 (Q2)
    // -----------------------
    if (area_index == 1)
    {
        int center_i = (imin + imax) / 2;
        int center_j = (jmin + jmax) / 2;
        int radius_tiles = 5;

        imin = center_i - radius_tiles;
        imax = center_i + radius_tiles;
        jmin = center_j - radius_tiles;
        jmax = center_j + radius_tiles;

        // Clamp
        if (imin < 0)
            imin = 0;
        if (imax > 63)
            imax = 63;
        if (jmin < 0)
            jmin = 0;
        if (jmax > 63)
            jmax = 63;
    }

    int spawned = 0;

    while (spawned < count)
    {
        int tile_i, tile_j;

        // -----------------------
        // AREA 3 (Q3)
        // -----------------------
        if (area_index == 2)
        {
            // ALWAYS spawn here:
            tile_i = 48;
            tile_j = 10;
        }
        else
        {
            // Default behavior (Area 2, Area 1, Area 4)
            tile_i = CP_Random_RangeInt(imin, imax + 1);
            tile_j = CP_Random_RangeInt(jmin, jmax + 1);
        }

        float cx = (tile_j + 0.5f) * GRID_WIDTH;
        float cy = (tile_i + 0.5f) * GRID_HEIGHT;

        // place zombie
        for (int i = 0; i < MAX_ENEMIES; ++i)
        {
            Enemy *e = &tut_enemyArr[i];
            if (!e->is_alive)
            {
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
    for (int i = 0; i < MAX_ENEMIES; ++i)
    {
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
    for (int i = 0; i < MAX_ENEMIES && spawned < 2; ++i)
    {
        Enemy *e = &tut_enemyArr[i];
        if (!e->is_alive)
        {
            CP_Vector pos = (spawned == 0) ? pos1 : pos2;

            e->enemy_type = ET_ZOMBIE;
            enemy_init(e,
                       i,
                       CIRCLE,
                       pos,
                       150.0f, // same movement stats as zombies
                       200.0f,
                       60.0f,
                       3.0f); // fixed 3 HP for tutorial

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

    switch (area_index)
    {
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
    for (int i = 0; i < MAX_ENEMIES; ++i)
    {
        tut_enemyArr[i].is_alive = 0;
        tut_prev_alive[i] = 0;
    }

    // remember for distance checks in that new area
    g_tut_last_pos = g_pl1.player_body.pos;
}

static void tut_update_stage(void)
{
    switch (g_tut_stage)
    {

        // ---------------- AREA 1 : BASIC CONTROLS ----------------
    case TUT_A1_MOVE:
    {
        if (CP_Input_KeyDown(KEY_W) ||
            CP_Input_KeyDown(KEY_A) ||
            CP_Input_KeyDown(KEY_S) ||
            CP_Input_KeyDown(KEY_D))
        {
            g_tut_stage = TUT_A1_DASH;
        }
        break;
    }

    case TUT_A1_DASH:
    {
        if (g_pl1.is_dashing || CP_Input_KeyTriggered(KEY_LEFT_SHIFT))
        {
            g_tut_stage = TUT_A1_LIGHT;
        }
        break;
    }

    case TUT_A1_LIGHT:
    {
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_1))
        {
            g_tut_stage = TUT_A1_HEAVY;
        }
        break;
    }

    case TUT_A1_HEAVY:
    {
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_2))
        {
            g_tut_stage = TUT_A1_CHARGED;
            tut_charged_seen = 0;
        }
        break;
    }

    case TUT_A1_CHARGED:
    {
        // rely on player.c's charged flag
        if (!tut_charged_seen && getCharged())
        {
            tut_charged_seen = 1;
        }
        if (tut_charged_seen && !CP_Input_MouseDown(MOUSE_BUTTON_1))
        {
            // FINISHED AREA 1 -> go to AREA 2 (quadrant 2)
            tut_zombie_launched = 0;
            tut_kill_count = 0;
            tut_start_transition_to_area(1); // NEW: fade transition
            g_tut_stage = TUT_A2_KNOCKBACK_LAUNCH;
        }
        break;
    }

        // ---------------- AREA 2 : ZOMBIES & KNOCKBACK ----------------
    case TUT_A2_KNOCKBACK_LAUNCH:
    {
        // spawn exactly one zombie in front of the player
        if (!g_tut_enemy_spawned)
        {
            tut_spawn_single_enemy_at(300.0f, 0.0f);
            g_tut_enemy_spawned = 1;
        }

        // once knockback system marks it as launched, move on
        if (tut_zombie_launched)
        {
            g_tut_stage = TUT_A2_KILL_ONE;
        }
        break;
    }

    case TUT_A2_KILL_ONE:
    {
        if (tut_kill_count >= 1)
        {
            g_ai_status = 0;
            g_tut_stage = TUT_A2_HIT_ENEMIES_TOGETHER;
            tut_enemies_bumped = 0;
            tut_pair_spawned = 0; // reset so the pair is spawned once
            g_tut_enemy_spawned = 0;
        }
        break;
    }

    case TUT_A2_HIT_ENEMIES_TOGETHER:
    {
        g_ai_status = 1;
        // Spawn 2 zombies once, close to each other in Area 2
        if (!tut_pair_spawned)
        {
            tut_spawn_two_enemies_together_in_area(1); // Area 2 = index 1
            tut_pair_spawned = 1;
        }

        // When a launched zombie collides with another, the main loop sets tut_enemies_bumped = 1
        if (tut_enemies_bumped)
        {
            // Move on to Frenzy build-up
            g_tut_stage = TUT_A2_FRENZY_KILLS;
            tut_stage_kill_baseline = tut_kill_count;

            // optional clean-up
            tut_pair_spawned = 0;
            tut_enemies_bumped = 0;
        }
        break;
    }

    case TUT_A2_FRENZY_KILLS:
    {
        if (tut_combo.frenzy_awarded)
        {
            tut_frenzy_unlocked = 1;
            g_tut_stage = TUT_A2_FRENZY_Q;
        }
        else
        {
            // keep exactly 0 or 1 zombie alive: spawn only if none are alive
            if (tut_count_alive_enemies() == 0)
            {
                // Area 2 is quadrant index 1
                tut_spawn_enemies_in_area(1, 1);
            }
        }
        break;
    }

    case TUT_A2_FRENZY_Q:
    {
        // Wait for player to press Q to activate frenzy once
        if (tut_frenzy_unlocked && g_pl1.frenzy_active)
        {

            // NEW: start Frenzy wave instead of going straight to Area 3
            g_tut_stage = TUT_A2_FRENZY_WAVE;

            // Reset wave state
            tut_frenzy_wave_spawned = 0; // we haven't spawned the wave yet

            // (Optional: also reset kill baseline if you still use it elsewhere)
            // tut_stage_kill_baseline = tut_kill_count;
        }
        break;
    }

    case TUT_A2_FRENZY_WAVE:
    {
        // 1) Spawn the wave ONCE when we first enter this stage
        if (!tut_frenzy_wave_spawned)
        {
            // Area 2 = index 1; spawn 5 zombies in that tightened area
            tut_spawn_enemies_in_area(1, 5);
            tut_frenzy_wave_spawned = 1;
        }

        // 2) Check if all enemies from this wave are dead
        if (tut_count_alive_enemies() == 0)
        {
            // clear any leftovers just in case
            for (int i = 0; i < MAX_ENEMIES; ++i)
            {
                tut_enemyArr[i].is_alive = 0;
                tut_prev_alive[i] = 0;
            }

            // reset combo
            combo_init(&tut_combo, 7.0f);
            // Move on to Area 3 (Powerups)
            g_tut_stage = TUT_A3_PICKUP_POWERUP;

            // Use your fade transition helper to teleport to Area 3 (index 2)
            tut_start_transition_to_area(2);
        }
        break;
    }

        // ---------------- AREA 3 : POWERUPS ----------------
    case TUT_A3_PICKUP_POWERUP:
    {
        float dist = CP_Vector_Distance(g_pl1.player_body.pos, g_tut_last_pos);
        if (dist > 480.0f)
        {
            g_tut_stage = TUT_A3_USE_SLOT;
        }
        break;
    }

    case TUT_A3_USE_SLOT:
    {
        if (CP_Input_KeyTriggered(KEY_X) ||
            CP_Input_KeyTriggered(KEY_C) ||
            CP_Input_KeyTriggered(KEY_V))
        {
            g_tut_stage = TUT_A3_STACK_AND_E;
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            powerup_grant_unactivated(&g_pl1.inv, PU_FURTHER_KNOCKBACK, 5.0f);
            tut_stage_kill_baseline = tut_kill_count;
        }
        break;
    }

    case TUT_A3_STACK_AND_E:
    {
        if (!tut_a3_first_zombie_spawned)
        {
            // Area 3 (index 2) – will use the left-room rules
            tut_spawn_enemies_in_area(2, 1);
            tut_a3_first_zombie_spawned = 1;
        }

        if (CP_Input_KeyTriggered(KEY_E))
        {
            player_recompute_mods(&g_pl1);
            g_tut_stage = TUT_A3_DAMAGE_KILLS;
            powerup_grant_unactivated(&g_pl1.inv, PU_ONE_HIT_WONDER, 5.0f);
        }
        break;
    }

    case TUT_A3_DAMAGE_KILLS:
    {
        int kills_since = tut_kill_count - tut_stage_kill_baseline;

        if (kills_since >= 4)
        {
            g_tut_stage = TUT_A3_INFO_HOVER;
        }
        else
        {
            int alive = tut_count_alive_enemies();

            // If no enemies are alive, start / run the respawn timer
            if (alive == 0)
            {
                // If timer is not already counting, start it
                if (tut_a3_enemy_respawn_timer <= 0.0f)
                {
                    tut_a3_enemy_respawn_timer = 0.6f; // delay before next spawn
                }
            }

            // Count down the timer if it's active
            if (tut_a3_enemy_respawn_timer > 0.0f)
            {
                tut_a3_enemy_respawn_timer -= CP_System_GetDt();
                if (tut_a3_enemy_respawn_timer <= 0.0f)
                {
                    // Time to spawn the next zombie in Area 3 (Q3 left room)
                    tut_spawn_enemies_in_area(2, 1);
                    tut_a3_enemy_respawn_timer = 0.0f;
                }
            }
        }
        break;
    }

    case TUT_A3_INFO_HOVER:
    {
        if (CP_Input_KeyTriggered(KEY_SPACE))
        {
            // FINISHED AREA 3 -> go to AREA 4 (quadrant 4)
            g_tut_stage = TUT_A4_PICKUP_CONSUMABLE;
            tut_start_transition_to_area(3);
        }
        break;
    }

        // ---------------- AREA 4 : CONSUMABLES ----------------
    case TUT_A4_PICKUP_CONSUMABLE:
    {
        // Consumables now exist as loot in Area 4.
        // Player walks over them to pick them up.
        float dist = CP_Vector_Distance(g_pl1.player_body.pos, g_tut_last_pos);

        // You can keep this simple distance check:
        // "once they've moved away into the arena, assume they've picked at least one."
        if (dist > 480.0f)
        {
            g_tut_stage = TUT_A4_USE_CONSUMABLE; // NEXT: teach using 1–4
        }
        break;
    }

    case TUT_A4_USE_CONSUMABLE:
    {
        // Wait until the player actually uses one consumable
        if (CP_Input_KeyTriggered(KEY_1) ||
            CP_Input_KeyTriggered(KEY_2) ||
            CP_Input_KeyTriggered(KEY_3) ||
            CP_Input_KeyTriggered(KEY_4))
        {

            g_tut_stage = TUT_A4_OPEN_CHEST; // NEXT: chests
        }
        break;
    }

    case TUT_A4_OPEN_CHEST:
    {
        // Progress when the player has successfully opened ANY chest
        int any_opened = 0;
        for (int i = 0; i < CHEST_MAX; ++i)
        {
            Chest *C = &tut_chests.items[i];
            if (C->alive && C->opened)
            {
                any_opened = 1;
                break;
            }
        }

        if (any_opened)
        {
            g_tut_stage = TUT_A4_INFO_HOVER; // NEXT: hover to read
        }
        break;
    }

    case TUT_A4_INFO_HOVER:
    {
        // Just wait for them to acknowledge after reading descriptions
        if (CP_Input_KeyTriggered(KEY_SPACE))
        {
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

    for (int h = 0; h < sz; ++h)
    {
        entity_collision_check(&g_pl1.player_body, &tut_collidables[indices[h]], 0);
    }
}

static void tut_render(void)
{
    CP_Settings_Tint(CP_Color_Create(200, 20, 20, 100));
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

    if (tut_combo.count > 0)
    {
        char buf[64];
        sprintf_s(buf, sizeof(buf), "COMBO x%d (%.1fs)", tut_combo.count, tut_combo.time_left);
        CP_Settings_Fill(CP_Color_CreateHex(white));
        CP_Settings_TextSize(CP_Math_LerpFloat(40, 60, easeInExpo((tut_combo.time_left / 3.5f))));
        CP_Font_Set(g_font);

        // anchor
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_MIDDLE);

        CP_Font_DrawTextBox(buf, (float)CP_System_GetWindowWidth() - 420.0f, 100.0f, 400.0f);
    }

    // combo popup over player
    if (tut_combo_popup_t > 0.0f && tut_combo_popup_value > 0 && g_pl1.is_alive)
    {
        float px = g_pl1.player_body.pos_on_screen.x;
        float py = g_pl1.player_body.pos_on_screen.y;

        float t = tut_combo_popup_t / COMBO_POPUP_DURATION; // 1 → 0 over time
        float rise = 30.0f;                                 // how far it floats up
        float y = py - 60.0f - (1.0f - t) * rise;
        int alpha = (int)(255 * t); // fade out

        char popup_buf[32];
        sprintf_s(popup_buf, sizeof(popup_buf), "x%d", tut_combo_popup_value);

        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
        CP_Settings_TextSize(24);
        CP_Font_Set(g_font);
        CP_Settings_Fill(CP_Color_Create(255, 255, 0, alpha)); // yellow, fading

        CP_Font_DrawText(popup_buf, px, y);
    }

    // player + enemies
    CP_Settings_Stroke(CP_Color_CreateHex(black));
    CP_Settings_StrokeWeight(3.0f);
    CP_Settings_Fill(CP_Color_CreateHex(white));

    for (int i = 0; i < MAX_ENEMIES; ++i)
    {
        if (tut_enemyArr[i].is_alive)
        {
            enemy_render(&tut_enemyArr[i]);
        }
    }

    if (g_pl1.is_alive)
    {
        // player aura (same as world.c)
        g_pl1.player_frenzy_effect.position.x = g_pl1.player_body.pos.x - g_pl1.player_body.diameter * 0.5f;
        g_pl1.player_frenzy_effect.position.y = g_pl1.player_body.pos.y - g_pl1.player_body.diameter * 0.5f;
        particleSystem_render(&g_pl1.player_frenzy_effect, g_offset.x, g_offset.y);

        player_render(&g_pl1);
    }

    // blood splats on top of everything
    particleSystem_render(&tut_blood_effect, g_offset.x, g_offset.y);

    ui_draw_frenzy_banner(
        tut_combo.frenzy_awarded,
        g_pl1.frenzy_active,
        &g_frenzy_blink_t);

    // NEW: render tutorial chests & loot
    chest_render_all(&tut_chests, g_offset.x, g_offset.y);
    loot_render_all(&tut_loot, g_offset.x, g_offset.y);

    // basic HUD (reusing your UI)
    ui_draw_status_bar(&g_pl1);
    ui_draw_top_hud(&tut_score, &tut_timer, 0);
    ui_draw_powerup_slots(&g_pl1);
    ui_draw_consumable_slots(&g_pl1);
    ui_draw_score_popups();

    // Tutorial message bar
    const char *msg = "";

    if (g_tut_stage >= 0 && g_tut_stage <= TUT_DONE)
    {
        msg = g_tut_messages[g_tut_stage];
    }

    // If we are currently in a fade / teleport, override the hint text
    if (g_tut_is_transitioning)
    {
        msg = "AREA COMPLETE: TELEPORTING...";
    }

    if (msg && msg[0])
    {
        float w = (float)CP_System_GetWindowWidth();
        float h = (float)CP_System_GetWindowHeight();
        float panel_w = w * 0.7f;
        float panel_h = 150.0f;
        float panel_y = h - 700.0f; // higher than the bottom UI bar

      /*  CP_Settings_RectMode(CP_POSITION_CENTER);
        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
        CP_Graphics_DrawRect(w * 0.5f, panel_y, w, panel_h);*/



        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
        CP_Settings_TextSize(50);
        CP_Font_Set(g_font);
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Font_DrawTextBox(msg, 250.f, panel_y + 5, panel_w);
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Font_DrawTextBox(msg, 250.f, panel_y, panel_w);
    }

    // --- AREA TRANSITION FADE OVERLAY ---
    if (g_tut_is_transitioning)
    {
        float half = g_tut_transition_duration * 0.5f;
        float alpha = 0.0f;

        if (g_tut_transition_t <= half)
        {
            // fade out: 0 -> 255
            alpha = (g_tut_transition_t / half) * 255.0f;
        }
        else
        {
            // fade in: 255 -> 0
            float t2 = (g_tut_transition_t - half) / half; // 0..1
            alpha = (1.0f - t2) * 255.0f;
        }

        if (alpha < 0.0f)
            alpha = 0.0f;
        if (alpha > 255.0f)
            alpha = 255.0f;

        float w = (float)CP_System_GetWindowWidth();
        float h = (float)CP_System_GetWindowHeight();

        CP_Settings_RectMode(CP_POSITION_CORNER);
        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, (int)alpha));
        CP_Graphics_DrawRect(0.0f, 0.0f, w, h);
    }
    alpha_update(&g_alpha, g_alpha_flag, 2, 2);
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, g_alpha));
    CP_Graphics_DrawRect((float)CP_System_GetWindowWidth() / 2.0f, (float)CP_System_GetWindowHeight() / 2.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
}

static void tut_load_messages(const char *filename)
{
    for (int i = 0; i <= TUT_DONE; ++i)
    {
        g_tut_messages[i][0] = '\0';
    }

    FILE *f = NULL;
    errno_t err = fopen_s(&f, filename, "r"); // ✅ note the &f

    if (err != 0 || !f)
    {
        // Fallback: put something safe for a few key stages
        strncpy_s(g_tut_messages[TUT_A1_MOVE],
                  TUT_MAX_MSG_LEN,
                  "Use W A S D to move around.",
                  _TRUNCATE);
        g_tut_messages[TUT_A1_MOVE][TUT_MAX_MSG_LEN - 1] = '\0';
        return;
    }

    char line[TUT_MAX_MSG_LEN];
    int idx = 0;

    while (idx <= TUT_DONE && fgets(line, sizeof(line), f))
    {
        if (line[0] == '\n' || line[0] == '\r')
            continue;

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';
        }

        strncpy_s(g_tut_messages[idx], TUT_MAX_MSG_LEN, line, _TRUNCATE);
        g_tut_messages[idx][TUT_MAX_MSG_LEN - 1] = '\0';
        ++idx;
    }

    fclose(f);
}