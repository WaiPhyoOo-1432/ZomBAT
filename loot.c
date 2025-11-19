#include "loot.h"
#include <math.h>

static float dist2(CP_Vector a, CP_Vector b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

void loot_init(LootPool* lp) {
    if (!lp) return;
    for (int i = 0; i < LOOT_MAX; ++i) {
        Loot* L = &lp->items[i];
        L->alive = 0;
        L->kind = LOOT_KIND_POWERUP;
        L->type = PU_NONE;
        L->ctype = CON_NONE;
        L->duration = 0.0f;
        L->pos = CP_Vector_Set(0.0f, 0.0f);
        L->radius = LOOT_VIS_RADIUS;
        L->t = 0.0f;
        L->max_time = 6.5f;   // default lifetime for normal drops
    }
}

int loot_spawn(LootPool* lp, PowerUpType t, float duration, CP_Vector pos) {
    if (!lp) return -1;
    // ignore frenzy
    if (t == PU_FRENZY_MODE || t == PU_NONE) return -1;

    for (int i = 0; i < LOOT_MAX; ++i) {
        if (!lp->items[i].alive) {
            Loot* L = &lp->items[i];
            L->alive = 1;
            L->kind = LOOT_KIND_POWERUP;
            L->type = t;
            L->ctype = CON_NONE;
            L->duration = duration;
            L->pos = pos;
            L->radius = LOOT_VIS_RADIUS;
            L->t = 0.0f;
            L->max_time = 6.5f;   // normal lifetime
            return i;
        }
    }
    return -1; //full
}

int loot_spawn_consumable(LootPool* lp, ConsumableType ct, CP_Vector pos) {
    if (!lp) return -1;
    if (ct == CON_NONE) return -1;

    for (int i = 0; i < LOOT_MAX; ++i) {
        if (!lp->items[i].alive) {
            Loot* L = &lp->items[i];
            L->alive = 1;
            L->kind = LOOT_KIND_CONSUMABLE;
            L->type = PU_NONE;
            L->ctype = ct;
            L->duration = 0.0f;           // ignore for consumables
            L->pos = pos;
            L->radius = LOOT_VIS_RADIUS;
            L->t = 0.0f;
            L->max_time = 6.5f;   // normal powerup lifetime
            return i;
        }
    }
    return -1;
}

void loot_spawn_consumable_at_cursor_world(LootPool* lp, ConsumableType ct, float ox, float oy)
{
    float sx = CP_Input_GetMouseX();
    float sy = CP_Input_GetMouseY();
    CP_Vector world = CP_Vector_Set(sx - ox, sy - oy);
    loot_spawn_consumable(lp, ct, world);
}

void loot_spawn_at_cursor_world(LootPool* lp, PowerUpType t, float duration, float ox, float oy) {
    float sx = CP_Input_GetMouseX();
    float sy = CP_Input_GetMouseY();
    CP_Vector world = CP_Vector_Set(sx - ox, sy - oy);
    (void)loot_spawn(lp, t, duration, world);
}

void loot_update_all(LootPool* lp, float dt, struct Player* p)
{
    if (!lp || !p) return;

    for (int i = 0; i < LOOT_MAX; ++i) {
        Loot* L = &lp->items[i];
        if (!L->alive)
            continue;

        L->t += dt;

        // AUTO DESPAWN only if max_time > 0
        if (L->max_time > 0.0f && L->t > L->max_time) {
            L->alive = 0;
            continue;
        }

        if (!p->is_alive)
            continue;

        float r = LOOT_PICK_RADIUS;
        if (dist2(L->pos, p->player_body.pos) <= r * r) {

            if (L->kind == LOOT_KIND_POWERUP) {
                PowerUpType t = L->type;
                float dur = L->duration;

                int before = 0, after = 0;
                for (int k = 0; k < MAX_POWERUP_SLOTS; ++k)
                    if (p->inv.slots[k].occupied) ++before;

                powerup_grant_unactivated(&p->inv, t, dur);

                for (int k = 0; k < MAX_POWERUP_SLOTS; ++k)
                    if (p->inv.slots[k].occupied) ++after;

                if (after > before) {
                    L->alive = 0;
                }
                // inventory full → leave on ground
            }
            else if (L->kind == LOOT_KIND_CONSUMABLE) {
                player_add_consumable(p, L->ctype);
                L->alive = 0;          // now ignored next frame
            }
        }
    }
}

void loot_render_all(const LootPool* lp, float ox, float oy) {
    if (!lp) return;

    for (int i = 0; i < LOOT_MAX; ++i) {
        const Loot* L = &lp->items[i];
        if (!L->alive) continue;

        float bob = 3.0f * sinf(L->t * 3.5f);
        int   a = (int)(200 + 40 * sinf(L->t * 5.2f));
        float sx = L->pos.x + ox;
        float sy = L->pos.y + oy + bob;

        if (L->kind == LOOT_KIND_POWERUP) {
            CP_Color c = CP_Color_Create(220, 220, 220, 255);
            if (L->type == PU_ONE_HIT_WONDER) {
                c = CP_Color_Create(240, 80, 80, 255);              //red
            }
            else if (L->type == PU_ARMS_NEVER_TIRED) {
                c = CP_Color_Create(120, 255, 120, 255);            //green
            }
            else if (L->type == PU_FURTHER_KNOCKBACK) {
                c = CP_Color_Create(255, 200, 80, 255);             //yellow/orange
            }
            else if (L->type == PU_INVINCIBLE) {
                c = CP_Color_Create(80, 200, 255, 255);             //blue
            }

            CP_Settings_NoStroke();
            // OUTER glow
            CP_Settings_Fill(CP_Color_Create(c.r, c.g, c.b, a));
            CP_Graphics_DrawCircle(sx, sy, L->radius * 1.4f);
            // CORE
            CP_Settings_Fill(CP_Color_Create(c.r, c.g, c.b, 255));
            CP_Graphics_DrawCircle(sx, sy, L->radius);
            // small dot
            CP_Settings_Fill(CP_Color_Create(20, 20, 20, 220));
            CP_Graphics_DrawCircle(sx + 6, sy - 6, L->radius * 0.35f);
        }
        else if (L->kind == LOOT_KIND_CONSUMABLE) {
            CP_Settings_RectMode(CP_POSITION_CENTER);
            //tuan medpack
            if (L->ctype == CON_MEDPACK) {
                // glow
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(255, 0, 0, a));
                CP_Graphics_DrawCircle(sx, sy, L->radius * 1.1f);

                // white box
                float w = 30.0f, h = 22.0f;
                CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
                CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
                CP_Settings_StrokeWeight(2.0f);
                CP_Graphics_DrawRect(sx, sy, w, h);

                // red cross
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(220, 40, 40, 255));
                float bar = 5.0f;
                CP_Graphics_DrawRect(sx, sy, w - 10.0f, bar); // horizontal
                CP_Graphics_DrawRect(sx, sy, bar, h - 6.0f);  // vertical
            }
            //tuan the pills / roids
            else if (L->ctype == CON_DAMAGE_PILL) {
                // glow
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(255, 200, 80, a));
                CP_Graphics_DrawCircle(sx, sy, L->radius * 1.1f);

                // pill bottle
                float bw = 22.0f;
                float bh = 32.0f;
                float cap_h = 8.0f;

                // body
                CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
                CP_Settings_StrokeWeight(2.0f);
                CP_Settings_Fill(CP_Color_Create(240, 240, 255, 255));
                CP_Graphics_DrawRect(sx, sy + cap_h * 0.2f, bw, bh);

                // cap
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(255, 180, 60, 255));
                CP_Graphics_DrawRect(sx, sy - bh * 0.5f + cap_h * 0.5f, bw * 0.9f, cap_h);
            }
            //tuan the water bottle
            else if (L->ctype == CON_WATER_BOTTLE) {
                // glow
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(100, 200, 255, a));  // bluish glow
                CP_Graphics_DrawCircle(sx, sy, L->radius * 1.1f);

                // bottle shape
                float bw = 18.0f;  // body width
                float bh = 30.0f;  // body height
                float neck_h = 8.0f;
                float cap_h = 4.0f;

                // body
                CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
                CP_Settings_StrokeWeight(2.0f);
                CP_Settings_Fill(CP_Color_Create(180, 230, 255, 255)); // light blue
                CP_Graphics_DrawRect(sx, sy + neck_h * 0.3f, bw, bh);

                // neck
                CP_Settings_NoStroke();
                CP_Settings_Fill(CP_Color_Create(200, 240, 255, 255));
                CP_Graphics_DrawRect(sx, sy - bh * 0.5f, bw * 0.6f, neck_h);

                // cap
                CP_Settings_Fill(CP_Color_Create(40, 120, 255, 255));
                CP_Graphics_DrawRect(sx, sy - bh * 0.5f - neck_h * 0.4f, bw * 0.7f, cap_h);
            }
        }
    }
}

void loot_enemy_drop(LootPool* lp, CP_Vector base_pos)
{
    if (!lp) return;

    // random position around the given point (player)
    float ang = CP_Random_RangeFloat(0.0f, 2.0f * 3.1415926f);
    float dist = CP_Random_RangeFloat(40.0f, 120.0f);
    CP_Vector drop_pos = CP_Vector_Set(
        base_pos.x + cosf(ang) * dist,
        base_pos.y + sinf(ang) * dist
    );

    // kind_roll:
    //   < 20  → 20% powerup
    //   20-50 → 30% consumable
    //   ≥ 50  → 50% nothing
    float kind_roll = CP_Random_RangeFloat(0.0f, 100.0f);

    if (kind_roll < 20.0f) {
        //POWERUP DROP PROBABILITY
        // Weights:
        //      Further Knockback : 50
        //      Arms Never Tired  : 35
        //      Invincible        : 10
        //      One Hit Wonder    : 5
        //
        // Total = 100
        float w_fk = 50.0f;
        float w_arms = 35.0f;
        float w_inv = 10.0f;
        float w_ohw = 5.0f;
        float total = w_fk + w_arms + w_inv + w_ohw; // 100

        float r = CP_Random_RangeFloat(0.0f, total);

        if (r < w_fk) {
            // Further Knockback (50%)
            loot_spawn(lp, PU_FURTHER_KNOCKBACK, 5.0f, drop_pos);
        }
        else if (r < w_fk + w_arms) {
            // Arms Never Tired (35%)
            loot_spawn(lp, PU_ARMS_NEVER_TIRED, 5.0f, drop_pos);
        }
        else if (r < w_fk + w_arms + w_inv) {
            // Invincible (10%)
            loot_spawn(lp, PU_INVINCIBLE, 5.0f, drop_pos);
        }
        else {
            // One Hit Wonder (5%)
            loot_spawn(lp, PU_ONE_HIT_WONDER, 5.0f, drop_pos);
        }
    }
    else if (kind_roll < 50.0f) {
        //CONSUMABLE DROP PROBABILITY
        // 50/50 between Medpack & Damage Pill
        float r = CP_Random_RangeFloat(0.0f, 100.0f);

        if (r < 40.0f) {
            loot_spawn_consumable(lp, CON_MEDPACK, drop_pos);
        }
        else if (r < 80.0f) {
            loot_spawn_consumable(lp, CON_DAMAGE_PILL, drop_pos);
        }
        else if (r < 90.0f) {
            loot_spawn_consumable(lp, CON_WATER_BOTTLE, drop_pos);
        }
        else {
            // small extra MEDPACK chance
            loot_spawn_consumable(lp, CON_MEDPACK, drop_pos);
        }
    }
}
