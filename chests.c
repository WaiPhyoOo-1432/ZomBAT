#include "chests.h"
#include "Global.h"       // colors
#include "powerups.h"
#include "consumables.h"
#include "loot.h"
#include "player.h"       // g_pl1
#include "audio.h"
#include <math.h>

static float dist2(CP_Vector a, CP_Vector b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

void chest_init(ChestPool* cp) {
    if (!cp) return;
    for (int i = 0; i < CHEST_MAX; ++i) {
        cp->items[i].alive = 0;
        cp->items[i].opened = 0;
        cp->items[i].pos = CP_Vector_Set(0.0f, 0.0f);
        cp->items[i].radius = 80.0f;        // was 60.0f
        cp->items[i].open_timer = 0.0f;
        cp->items[i].open_time_needed = 1.0f;
    }
}

int chest_spawn(ChestPool* cp, CP_Vector pos) {
    if (!cp) return -1;
    for (int i = 0; i < CHEST_MAX; ++i) {
        Chest* C = &cp->items[i];
        if (!C->alive) {
            C->alive = 1;
            C->opened = 0;
            C->pos = pos;
            C->radius = 80.0f;             // was 60.0f
            C->open_timer = 0.0f;
            C->open_time_needed = 1.0f;
            return i;
        }
    }
    return -1;
}

static void chest_open(Chest* C, LootPool* loot) {
    if (!C || !loot) return;
    if (C->opened) return;

    C->opened = 1;

    CP_Vector base_pos = C->pos;

    // Number of items: 2–3
    // NOTE: If CP_Random_RangeInt is [min, max), this gives 2 or 3.
    //       If it's [min, max], you'll get 2–4; then change 4 -> 3.
    int drops = CP_Random_RangeInt(2, 4);   // 2 or 3 items

    for (int i = 0; i < drops; ++i) {
        // small spread around chest
        float ang = CP_Random_RangeFloat(0.0f, 2.0f * 3.1415926f);
        float dist = CP_Random_RangeFloat(20.0f, 70.0f);
        CP_Vector drop_pos = CP_Vector_Set(
            base_pos.x + cosf(ang) * dist,
            base_pos.y + sinf(ang) * dist
        );

        // Per-item type:
        //  0–60  → powerup (60%)
        //  60–100 → consumable (40%)
        float kind_roll = CP_Random_RangeFloat(0.0f, 100.0f);

        if (kind_roll < 60.0f) {
            // ---- POWERUP BRANCH ----
            // Chest powerup distribution (buffed OHW/Invincible):
            //   Further Knockback : 30%
            //   Arms Never Tired  : 30%
            //   Invincible        : 20%
            //   One Hit Wonder    : 20%
            float w_fk = 30.0f;
            float w_arms = 30.0f;
            float w_inv = 20.0f;
            float w_ohw = 20.0f;
            float total = w_fk + w_arms + w_inv + w_ohw; // 100

            float r = CP_Random_RangeFloat(0.0f, total);

            if (r < w_fk) {
                loot_spawn(loot, PU_FURTHER_KNOCKBACK, 5.0f, drop_pos);
            }
            else if (r < w_fk + w_arms) {
                loot_spawn(loot, PU_ARMS_NEVER_TIRED, 5.0f, drop_pos);
            }
            else if (r < w_fk + w_arms + w_inv) {
                loot_spawn(loot, PU_INVINCIBLE, 5.0f, drop_pos);
            }
            else {
                loot_spawn(loot, PU_ONE_HIT_WONDER, 5.0f, drop_pos);
            }
        }
        else {
            // CONSUMABLE (40% MED, 40% PILL, 10% WATER BOTTLE)
            float r = CP_Random_RangeFloat(0.0f, 100.0f);

            if (r < 30.0f) {
                loot_spawn_consumable(loot, CON_MEDPACK, drop_pos);
            }
            else if (r < 30.0f) {
                loot_spawn_consumable(loot, CON_DAMAGE_PILL, drop_pos);
            }
            else if (r < 50.0f) {
                loot_spawn_consumable(loot, CON_WATER_BOTTLE, drop_pos);
            }
            else {
                loot_spawn_consumable(loot, CON_MEDPACK, drop_pos);
            }
        }
    }
}
void chest_update_all(ChestPool* cp, float dt, LootPool* loot) {
    if (!cp || !loot) return;

    for (int i = 0; i < CHEST_MAX; ++i) {
        Chest* C = &cp->items[i];
        if (!C->alive) continue;

        if (C->opened) continue;

        // in-range check in WORLD space
        float r = C->radius;
        if (dist2(C->pos, g_pl1.player_body.pos) <= r * r) {
            // holding F?
            if (CP_Input_KeyDown(KEY_F)) {
                C->open_timer += dt;
                sound_play(18);
                if (C->open_timer >= C->open_time_needed) {
                    chest_open(C, loot);
                }
            }
            else {
                C->open_timer = 0.0f;
                sound_reset(18);
            }
        }
        else {
            C->open_timer = 0.0f;
        }
    }
}

void chest_render_all(const ChestPool* cp, float ox, float oy) {
    if (!cp) return;


    for (int i = 0; i < CHEST_MAX; ++i) {
        CP_Settings_RectMode(CP_POSITION_CENTER);
        const Chest* C = &cp->items[i];
        if (!C->alive) continue;

        float sx = C->pos.x + ox;
        float sy = C->pos.y + oy;

        // -------- chest body --------
        CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
        CP_Settings_StrokeWeight(3.0f);

        if (!C->opened) {
            CP_Settings_Fill(CP_Color_Create(140, 90, 40, 255));   // closed
        }
        else {
            CP_Settings_Fill(CP_Color_Create(80, 80, 80, 200));    // opened
        }

        // bigger chest
        float w = 60.0f;  // was 40
        float h = 45.0f;  // was 30
        CP_Graphics_DrawRect(sx, sy, w, h);


        // lid line
        CP_Settings_StrokeWeight(2.0f);
        CP_Graphics_DrawLine(sx - w * 0.5f, sy - h * 0.1f,
            sx + w * 0.5f, sy - h * 0.1f);

        // -------- interaction UI --------
        if (!C->opened) {
            float r = C->radius;
            if (dist2(C->pos, g_pl1.player_body.pos) <= r * r) {

                // where the "F" key icon sits
                float fx = sx - 50;
                float fy = sy - h * 2.0f;   // a bit above chest

                // progress 0..1
                float t = C->open_timer / C->open_time_needed;
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;

                CP_Settings_RectMode(CP_POSITION_CORNER);
                CP_Settings_Fill(CP_Color_Create(255,255,255,255));
                CP_Graphics_DrawRect(fx, fy + 40, 100, 10);


                CP_Settings_Fill(CP_Color_Create(50, 255, 0, 255));
                CP_Graphics_DrawRect(fx, fy + 40, 100 * t , 10);


                // --- draw key circle bg ---
                float key_r = 18.0f;

                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
                CP_Graphics_DrawCircle(sx, fy, key_r + 6.0f);   // outer soft shadow

                CP_Settings_Fill(CP_Color_Create(40, 40, 40, 230));
                CP_Graphics_DrawCircle(sx, fy, key_r);          // key background

                // "F" letter
               /* CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
                CP_Settings_TextSize(20);
                CP_Font_Set(g_font);
                CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));*/
                //CP_Font_DrawText("F", fx, fy);
                sprite_draw(g_tilemap_keyboard, sx, fy, 64, 64, 9 , 6, 16, 16, 1, FALSE, 0);



                //// --- circular progress ring around the key ---
                //float outer_r = key_r + 4.0f;
                //float inner_r = key_r - 4.0f;

                //CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 60));
                //CP_Settings_StrokeWeight(3.0f);

                //// faint full ring background
                //CP_Settings_NoFill();
                //CP_Graphics_DrawCircle(fx, fy, outer_r);

                //// --- circular progress halo around the key ---
                //float outer_r_base = key_r + 4.0f;   // min radius of halo
                //float outer_r_max = key_r + 10.0f;  // max radius when full
                //float halo_r = outer_r_base + (outer_r_max - outer_r_base) * t;

                // faint background ring
            /*    CP_Settings_NoFill();
                CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 60));
                CP_Settings_StrokeWeight(3.0f);
                CP_Graphics_DrawCircle(fx, fy, outer_r_max);*/

                // gold progress halo
               /* CP_Settings_Stroke(CP_Color_Create(255, 220, 80, 255));
                CP_Settings_StrokeWeight(4.0f);
                CP_Graphics_DrawCircle(fx, fy, halo_r);*/
            }
        }
    }
}

void chest_spawn_random_batch(
    ChestPool* cp,
    int        num_chests,
    CP_Vector  player_pos,
    float      world_w,
    float      world_h,
    float      min_dist_from_player)
{
    if (!cp) return;
    if (num_chests > CHEST_MAX)
        num_chests = CHEST_MAX;

    // derive grid size from world size and tile size
    int cols = (int)(world_w / GRID_WIDTH);   // how many cells horizontally
    int rows = (int)(world_h / GRID_HEIGHT);  // how many cells vertically

    if (cols <= 0 || rows <= 0)
        return;

    for (int i = 0; i < num_chests; ++i) {
        int tries = 0;
        while (tries < 16) {
            // pick a random grid cell
            int cell_i = CP_Random_RangeInt(0, rows); // row
            int cell_j = CP_Random_RangeInt(0, cols); // col

            // center of that grid cell
            float x = (cell_j + 0.5f) * GRID_WIDTH;
            float y = (cell_i + 0.5f) * GRID_HEIGHT;
            CP_Vector pos = CP_Vector_Set(x, y);

            // keep some distance from the player
            float dx = pos.x - player_pos.x;
            float dy = pos.y - player_pos.y;
            float d2 = dx * dx + dy * dy;

            if (d2 < min_dist_from_player * min_dist_from_player) {
                ++tries;
                continue;   // too close, try another cell
            }

            chest_spawn(cp, pos);
            break;
        }
    }
}

void chest_refresh_every_n_levels(
    ChestPool* cp,
    int        current_level,
    int* last_refresh_level,
    int        levels_per_cycle,
    CP_Vector  player_pos,
    float      world_w,
    float      world_h,
    int        num_chests)
{
    if (!cp || !last_refresh_level || levels_per_cycle <= 0)
        return;

    if (current_level - *last_refresh_level < levels_per_cycle)
        return;    // not time yet

    // wipe existing and spawn a fresh batch
    chest_init(cp);
    chest_spawn_random_batch(
        cp,
        num_chests,
        player_pos,
        world_w,
        world_h,
        400.0f   // min distance from player, tweak if you want
    );

    *last_refresh_level = current_level;
}


