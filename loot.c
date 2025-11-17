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

void loot_update_all(LootPool* lp, float dt, struct Player* p) {
    if (!lp || !p) return;

    for (int i = 0; i < LOOT_MAX; ++i) {
        Loot* L = &lp->items[i];
        if (!L->alive) continue;
        L->t += dt;

        if (!p->is_alive) continue;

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
                //when inventory full, leave on ground
            }
            else if (L->kind == LOOT_KIND_CONSUMABLE) {
                //give consumable directly to bag
                player_add_consumable(p, L->ctype);
                L->alive = 0;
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
        }
    }
}
