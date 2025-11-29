//AUTHOR:	 Zejin Kendreich Dayap Chen
//           PHAM MINH TUAN
//           Wai Phyo Oo
//EMAIL:	 chen.z@digipen.edu
//           minhtuan.pham@digipen.edu
//           w.phyooo@digipen.edu

#include "cprocessing.h"
#include <stdio.h>
#include <math.h>           // for fmodf
#include "ui.h"
#include "Global.h"         // g_offset, g_font
#include "player.h"         // Player, PowerUpSlot, ConsumableSlot
#include "score.h"          // Score
#include "util.h"           // Timer, timer_reset, timer_update
#include "menu.h"           // menu_init/menu_update/menu_exit
#include "powerups.h"       // powerup_type_name, powerup_type_desc
#include "consumables.h"    // consumable_short_name
#include "world.h" 
#include "collision.h"      // for on_grid, grid_find_i, grid_find_j (same header world.c uses)
#include "tilemap.h"

extern ScorePopup g_score_popups[SCORE_POPUP_MAX];

//Inputbox
void inputbox_rect_init(Inputbox* inputbox, CP_Font font, float x, float y,
    float width, float height,float text_size, int text_count ,int has_stroke, int color) {
    inputbox->text[0] = '\0';   //initialize the text as null terminator 
    inputbox->text_count = (text_count > 255) ? 255 : text_count; // 255 as max is 256 and must leave room for '\0'
    inputbox->is_active = 1;
    inputbox->activated = 0;
    inputbox->font = font;
    inputbox->x = x;
    inputbox->y = y;
    inputbox->w = width;
    inputbox->h = height;
    inputbox->inicolor = color;
    inputbox->has_stroke = has_stroke;
    inputbox->text_size = text_size;
}

void inputbox_update(Inputbox* inputbox) {
    
    int lmb_mouse_clicked = CP_Input_MouseTriggered(MOUSE_BUTTON_1);
    int rmb_mouse_clicked = CP_Input_MouseTriggered(MOUSE_BUTTON_2);
    int intersect = point2rect_intersect(inputbox->x,inputbox->y,inputbox->w,inputbox->h,
                    CP_Input_GetMouseX(),CP_Input_GetMouseY());
    if (!inputbox->activated  && intersect && lmb_mouse_clicked) { inputbox->activated = 1; }  //set the become activated flag
    if (intersect && rmb_mouse_clicked) inputbox_destroy(inputbox);
    if (inputbox->activated && CP_Input_KeyTriggered(KEY_ESCAPE)) {inputbox->activated = 0;}
    if (inputbox->activated) {
        inputbox_update_text(inputbox);
    }

    inputbox->curcolor = (inputbox->activated) ? green : inputbox->inicolor;
}

void inputbox_render(Inputbox* inputbox) {
    if (inputbox->is_active) {
        float padding_w = inputbox->w * 0.1f;
        float padding_h = inputbox->h * 0.1f;
        CP_Settings_Fill(CP_Color_Create(0,0,0,200));
        if(inputbox->has_stroke)CP_Settings_Stroke(CP_Color_CreateHex(white));
        CP_Settings_RectMode(CP_POSITION_CENTER);
        CP_Graphics_DrawRectAdvanced(inputbox->x,inputbox->y,inputbox->w,inputbox->h, 0 , 10);

        CP_Settings_Fill(CP_Color_CreateHex(white));
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT,CP_TEXT_ALIGN_V_TOP);
        //CP_Settings_TextSize((inputbox->w + inputbox->h) * 0.08f);
        CP_Settings_TextSize(inputbox->text_size);
        CP_Font_DrawText(inputbox->text, inputbox->x - inputbox->w * 0.5f + padding_w, inputbox->y - inputbox->h * 0.5f + padding_h);

        CP_Settings_Fill(CP_Color_Create(255,255,255,255));
        CP_Graphics_DrawPoint(inputbox->x - inputbox->w * 0.5f + padding_w, inputbox->y - inputbox->h * 0.5f + padding_h);
    }
}

void inputbox_destroy(Inputbox* inputbox) {
    inputbox->is_active = 0;
    inputbox->activated = 0;
    inputbox->text_count = 0;
    memset(inputbox->text, 0, sizeof(inputbox->text));
    inputbox->font = g_font;
    inputbox->x = 0.0f;
    inputbox->y = 0.0f;
    inputbox->w = 0.0f;
    inputbox->h = 0.0f;
    inputbox->curcolor = 0;
    inputbox->inicolor = 0;
    inputbox->has_stroke = 0;
    inputbox->text_size = 0;
}

void inputbox_update_text(Inputbox* inputbox) {
    int shift_held = CP_Input_KeyDown(KEY_LEFT_SHIFT);
    int pressed = 0;
    CP_KEY pressed_key = 0;
    int char_value;

    int len = (int)strlen(inputbox->text);

    //from '0' to '~'
    for (int i = 33; i < 127; ++i) {
        //space is not within the range therfore special exception
        if (CP_Input_KeyTriggered(KEY_SPACE)) {
            pressed_key = KEY_SPACE;
            pressed = 1;
            break;
        }
        if (CP_Input_KeyTriggered(KEY_BACKSPACE)) {
            if(len > 0) { inputbox->text[len - 1] = '\0'; }//to make the strlen work 
            break;
        }
        if (CP_Input_KeyTriggered((CP_KEY)i)) { 
            pressed_key = (CP_KEY)i; 
            pressed = 1;
        }
    }
    if (pressed && len < inputbox->text_count) {
        //find the int value of pressed key
        char_value = (int)pressed_key;
        if(char_value >= (int)'A' && char_value <= (int)'Z') {
            char_value = (!shift_held) ? char_value + (int)'a' - (int)'A' : char_value;   
        }
        inputbox->text[len] = (char)char_value;
        inputbox->text[len + 1] = '\0'; //to make the strlen work
    }
    
}

//HP bar (steven ur code)
void init_HP_BAR(HP_BAR* hp_bar, float x, float y, float w, float h) {
    hp_bar->x = x;
    hp_bar->y = y;
    hp_bar->width = w;
    hp_bar->height = h;
}

void update_HP_BAR(HP_BAR* hp_bar, float new_pos_x, float new_pos_y) {
    hp_bar->x = new_pos_x;
    hp_bar->y = new_pos_y;
}

void render_HP_BAR(HP_BAR* hp_bar, float curHP, float maxHP) {
    CP_Settings_RectMode(CP_POSITION_CORNER);

    //background
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_CreateHex(0x8B0000FF));
    CP_Graphics_DrawRect(hp_bar->x + g_offset.x,
        hp_bar->y + g_offset.y,
        hp_bar->width,
        hp_bar->height);

    //clamp ratio
    float ratio = (maxHP > 0.0f) ? (curHP / maxHP) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    //foreground
    CP_Settings_Fill(CP_Color_CreateHex(0xFF0000FF));
    CP_Graphics_DrawRect(hp_bar->x + g_offset.x,
        hp_bar->y + g_offset.y,
        hp_bar->width * ratio,
        hp_bar->height);
}

void destroy_HP_BAR(HP_BAR* hp_bar) {
    hp_bar->x = 0.0f;
    hp_bar->y = 0.0f;
    hp_bar->width = 0.0f;
    hp_bar->height = 0.0f;
}

//generic button

int ui_button(float x, float y, float w, float h, const char* label)
{
    float mx = CP_Input_GetMouseX();
    float my = CP_Input_GetMouseY();
    int hovered = (mx >= x && mx <= x + w && my >= y && my <= y + h);

    // Background
    CP_Settings_NoStroke();
    CP_Settings_Fill(hovered
        ? CP_Color_Create(100, 100, 100, 255)
        : CP_Color_Create(60, 60, 60, 255));
    CP_Graphics_DrawRect(x + w * 0.5f, y + h * 0.5f, w, h);

    // Border
    CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_StrokeWeight(2.0f);
    CP_Graphics_DrawRect(x + w * 0.5f, y + h * 0.5f, w, h);

    // Label
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_TextSize(24);
    CP_Font_Set(g_font);
    CP_Font_DrawText(label, x + w * 0.5f, y + h * 0.5f);

    // Click
    return hovered && CP_Input_MouseTriggered(MOUSE_BUTTON_1);
}

//TOP UI HUD (Timer, FPS, LEVEL, Scoreboard

void ui_draw_top_hud(const Score* score, const Timer* level_timer, int level) {
    // score (top-right)
    char scbuf[32];
    sprintf_s(scbuf, sizeof(scbuf), "%09d", score->points);

    float hud_margin = 20.0f;
    float hud_x = CP_System_GetWindowWidth() - hud_margin;
    float hud_y = hud_margin;

    CP_Font_Set(g_font);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_TextSize(40);

    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));           // shadow
    CP_Font_DrawText(scbuf, hud_x + 2.0f, hud_y + 2.0f);

    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));     // main
    CP_Font_DrawText(scbuf, hud_x, hud_y);

    int fps_val = (int)CP_System_GetFrameRate();

    int elapsed = (int)level_timer->current_time;
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;

    char timer_str[32];
    sprintf_s(timer_str, sizeof(timer_str), "%02d:%02d", minutes, seconds);

    char level_str[32];
    sprintf_s(level_str, sizeof(level_str), "LEVEL - %d", level);

    char fps_str[32];
    sprintf_s(fps_str, sizeof(fps_str), "FPS : %d", fps_val);

    float left_x = 20.0f;
    float top_y = 20.0f;
    float line_h = 32.0f;

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_TextSize(32);
    CP_Font_Set(g_font);

    // shadow
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
    CP_Font_DrawText(timer_str, left_x + 2.0f, top_y + 2.0f);
    CP_Font_DrawText(level_str, left_x + 2.0f, top_y + line_h + 2.0f);
    CP_Font_DrawText(fps_str, left_x + 2.0f, top_y + 2.0f * line_h + 2.0f);

    // main
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(timer_str, left_x, top_y);
    CP_Font_DrawText(level_str, left_x, top_y + line_h);
    CP_Font_DrawText(fps_str, left_x, top_y + 2.0f * line_h);
}

//POWER-UP SLOTS
void ui_draw_powerup_slots(const Player* pl)
{
    const float h = (float)CP_System_GetWindowHeight();

    const int   slots_to_show = 3;
    const float slot_size = 100.0f;
    const float gap = 20.0f;

    const float total_h = slots_to_show * slot_size + (slots_to_show - 1) * gap;
    const float start_y = (h - total_h) * 0.5f + slot_size * 0.5f;
    const float x = 100.0f;   // left margin

    CP_Font_Set(g_font);
    CP_Settings_Stroke(CP_Color_CreateHex(0x222222));
    CP_Settings_StrokeWeight(3.0f);
    CP_Settings_RectMode(CP_POSITION_CENTER);

    int hovered_slot = -1;

    // hotkey labels for slots 0,1,2
    const char* hotkeys[3] = { "X", "C", "V" };

    for (int i = 0; i < slots_to_show; ++i) {
        float y = start_y + i * (slot_size + gap);

        const PowerUpSlot* s = &pl->inv.slots[i];
        int   occ = s->occupied;
        int   act = occ ? s->item.active : 0;
        float tleft = occ ? s->item.time_left : 0.0f;

        CP_Color col = CP_Color_Create(10, 50,100, 255 );
        if (occ && !act) col = CP_Color_CreateHex(0xBBBBBB);
        if (occ && act)  col = CP_Color_CreateHex(0x88EE88);

        // --- slot box ---
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
        CP_Graphics_DrawRectAdvanced(x, y + 5, slot_size, slot_size, 0 ,5);
        CP_Settings_Fill(col);
        CP_Graphics_DrawRectAdvanced(x, y, slot_size, slot_size, 0 ,5);
        CP_Settings_NoFill();
        CP_Graphics_DrawRectAdvanced(x, y, slot_size, slot_size, 0 ,5);

        //hotkey label on the LEFT side (with shadow, larger, crisp) ---
        CP_Settings_TextSize(24);     // bigger & readable
        CP_Font_Set(g_font);
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);

        float key_x = x - slot_size * 0.8f;   // position to the left
        float key_y = y;

        // shadow (black, slight offset)
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));   // soft black shadow
        CP_Font_DrawText(hotkeys[i], key_x + 2.0f, key_y + 2.0f);

        // main text (bright white)
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Font_DrawText(hotkeys[i], key_x, key_y);


        // --- name text inside the slot ---
        const char* name_str = (occ ? powerup_type_name(s->item.type) : "EMPTY");
        if (!name_str || !name_str[0]) name_str = "X";
        if (occ) {
            switch (s->item.type) {
            case PU_ONE_HIT_WONDER:
                sprite_draw(g_os, x, y, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 255);
                break;
            case PU_FURTHER_KNOCKBACK:
                sprite_draw(g_fk, x, y, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 255);
                break;
            case PU_INVINCIBLE:
                sprite_draw(g_inv, x, y, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 255);
                break;
            case PU_ARMS_NEVER_TIRED:
                sprite_draw(g_arm, x, y, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 255);
                break;
            }
        }

        CP_Settings_Fill(CP_Color_CreateHex(white));
        CP_Settings_TextSize(14);
        CP_Font_Set(g_font);
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);

        float box_x = x - slot_size / 2.0f;
        float box_y = (occ)
            ? y - slot_size / 2.0f + (slot_size / 2.0f) - 12.0f
            : y - slot_size / 2.0f + (slot_size / 2.0f) - 5.0f;
        int box_w = (int)slot_size;

        //CP_Font_DrawTextBox(name_str, box_x, box_y, box_w);

        if (occ && act) {
            char buf[32];
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 100));
            CP_Graphics_DrawRectAdvanced(x, y, slot_size, slot_size, 0, 5);
            sprintf_s(buf, sizeof(buf), "%.1fs", tleft);
            CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
            CP_Settings_TextSize(40);
            CP_Font_DrawTextBox(buf, box_x, box_y, (float)box_w);
        }

        float left = x - slot_size * 0.5f;
        float right = x + slot_size * 0.5f;
        float top = y - slot_size * 0.5f;
        float bottom = y + slot_size * 0.5f;

        float mx = CP_Input_GetMouseX();
        float my = CP_Input_GetMouseY();
        if (occ && mx >= left && mx <= right && my >= top && my <= bottom) {
            hovered_slot = i;
        }
    }

    if (hovered_slot >= 0) {
        const PowerUpSlot* hs = &pl->inv.slots[hovered_slot];
        const char* title = powerup_type_name(hs->item.type);
        const char* desc = powerup_type_desc(hs->item.type);

        char tip[512];
        sprintf_s(tip, sizeof(tip), "%s\n\n%s",
            (title && title[0]) ? title : "Power-Up",
            (desc && desc[0]) ? desc : "");

        float mx = CP_Input_GetMouseX();
        float my = CP_Input_GetMouseY();

        const int   tip_w = 300;
        const float tip_h = 180.0f;
        const float pad = 16.0f;

        float box_x = mx + 18.0f;
        float box_y = my + 18.0f;

        float scr_w = (float)CP_System_GetWindowWidth();
        float scr_h = (float)CP_System_GetWindowHeight();

        if (box_x + tip_w + pad > scr_w) box_x = scr_w - tip_w - pad;
        if (box_x < pad)                 box_x = pad;
        if (box_y < pad)                 box_y = pad;
        if (box_y + tip_h + pad > scr_h) box_y = scr_h - tip_h - pad;

        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(20, 20, 20, 230));
        CP_Graphics_DrawRect(box_x + tip_w * 0.5f, box_y + tip_h * 0.5f, tip_w + pad, tip_h);

        CP_Settings_Fill(CP_Color_Create(255, 215, 100, 255));
        CP_Settings_TextSize(20);
        CP_Font_Set(g_font);
        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
        CP_Font_DrawTextBox(tip,box_x + pad * 0.5f,box_y + pad * 0.5f,tip_w - pad);
    }
}

//CONSUMABLES SLOT

void ui_draw_consumable_slots(const Player* pl)
{
    const float w = (float)CP_System_GetWindowWidth();
    const float h = (float)CP_System_GetWindowHeight();

    const int   slots = MAX_CONSUMABLE_SLOTS;
    const float cslot_w = 80.0f;
    const float cslot_h = 80.0f;
    const float cgap = 20.0f;

    float total_w = slots * cslot_w + (slots - 1) * cgap;
    float cx0 = (w - total_w) * 0.5f + cslot_w * 0.5f;
    float cy = h - 50.0f;

    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Font_Set(g_font);

    int hovered_index = -1;
    float hovered_x = 0.0f;
    const ConsumableSlot* hovered_slot = NULL;

    for (int i = 0; i < slots; ++i) {
        float x = cx0 + i * (cslot_w + cgap);

        const ConsumableSlot* s = &pl->bag.slots[i];
        int has = (s->type != CON_NONE && s->count > 0);

        CP_Settings_NoStroke();
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
        CP_Graphics_DrawRectAdvanced(x, cy + 5, cslot_w, cslot_h , 0, 5);
        CP_Settings_NoFill();
        CP_Settings_Stroke(CP_Color_CreateHex(0xFFFFFF));
        CP_Settings_StrokeWeight(2.0f);
        CP_Graphics_DrawRectAdvanced(x, cy, cslot_w, cslot_h, 0, 5);



        if (has) {
            CP_Settings_Fill(CP_Color_Create(20,50,100,255));
            CP_Settings_NoStroke();
            CP_Graphics_DrawRectAdvanced(x, cy, cslot_w - 6.0f, cslot_h - 6.0f, 0, 5);

            switch (s->type) {
                case CON_MEDPACK:
                    sprite_draw(g_med, x, cy, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 200);
                    break;
                case CON_DAMAGE_PILL:
                    sprite_draw(g_pills, x, cy, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 200);
                    break;
                case CON_WATER_BOTTLE:
                    sprite_draw(g_fx_circle, x, cy, 64, 64, 0, 0, 1, 1, 1.5, FALSE, 0, 200);
                    break;

            }
            char txt[32];
            sprintf_s(txt, sizeof(txt), "x%d",s->count);

            CP_Settings_TextSize(40);
            CP_Settings_Fill(CP_Color_CreateHex(black));
            CP_Font_DrawText(txt, x + 20, cy + 22);
            CP_Settings_Fill(CP_Color_Create(255, 100, 50, 255));
            CP_Font_DrawText(txt, x + 20, cy + 20);
        } 

        switch (i) {
        case 0:
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 0));
            ui_draw_text(x - 20, cy + 20, 20, "1", 255, FALSE);
            break;
        case 1:
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 0));
            ui_draw_text(x - 20, cy + 20, 20, "2", 255, FALSE);
            break;
        case 2:
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 0));
            ui_draw_text(x - 20, cy + 20, 20, "3", 255, FALSE);
            break;
        case 3:
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 0));
            ui_draw_text(x - 20, cy + 20, 20, "4", 255, FALSE);
            break;
        }
   

        // --- hover detection ---
        if (has) {
            float left = x - cslot_w * 0.5f;
            float right = x + cslot_w * 0.5f;
            float top = cy - cslot_h * 0.5f;
            float bottom = cy + cslot_h * 0.5f;

            float mx = CP_Input_GetMouseX();
            float my = CP_Input_GetMouseY();

            if (mx >= left && mx <= right && my >= top && my <= bottom) {
                hovered_index = i;
                hovered_x = x;
                hovered_slot = s;
            }
        }
    }

    // ---------- tooltip ----------
    if (hovered_index >= 0 && hovered_slot) {
        const char* desc = consumable_desc(hovered_slot->type);
        if (desc && desc[0]) {

            // MATCH POWER-UP TOOLTIP SIZE
            const int   tip_w = 300;
            const float tip_h = 140.0f;
            const float pad = 16.0f;

            // try to place above + to the RIGHT of the hovered slot
            float box_x = hovered_x + cslot_w * 0.5f + 18.0f;
            float box_y = cy - cslot_h * 0.5f - tip_h - 10.0f;

            // if it goes off the right side, flip to LEFT side
            if (box_x + tip_w + pad > w) {
                box_x = hovered_x - cslot_w * 0.5f - tip_w - 18.0f;
            }

            // clamp vertically so it doesn’t go off top
            if (box_y < pad) {
                box_y = pad;
            }

            // draw panel
            CP_Settings_NoStroke();
            CP_Settings_Fill(CP_Color_Create(20, 20, 20, 230));
            CP_Graphics_DrawRect(
                box_x + tip_w * 0.5f,
                box_y + tip_h * 0.5f,
                tip_w + pad,
                tip_h
            );

            // BIGGER, MATCHING TEXT
            CP_Settings_Fill(CP_Color_Create(255, 215, 100, 255));
            CP_Settings_TextSize(20);                 // <-- same as powerups
            CP_Font_Set(g_font);
            CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);

            CP_Font_DrawTextBox(
                desc,
                box_x + pad * 0.5f,
                box_y + pad * 0.5f,
                tip_w - pad
            );
        }
    }
}



void ui_draw_status_bar(const Player* pl)
{
    const float w = (float)CP_System_GetWindowWidth();
    const float h = (float)CP_System_GetWindowHeight();

    const float cslot_h = 60.0f;
    float status_y = h - 60.0f - (cslot_h * 0.5f) - 18.0f;
    float status_x = w * 0.5f;

    //STAMINA BAR
    // guard against divide-by-zero
    float max_stam = (pl->stamina_max > 0.0f) ? pl->stamina_max : 1.0f;
    float stam_frac = pl->stamina / max_stam;
    if (stam_frac < 0.0f) stam_frac = 0.0f;
    if (stam_frac > 1.0f) stam_frac = 1.0f;

    float stam_bar_w = 260.0f;
    float stam_bar_h = 14.0f;
    float stam_bar_y = status_y - 30.0f;          // slightly above the text

    CP_Settings_RectMode(CP_POSITION_CORNER);

    float stam_bar_x = status_x - stam_bar_w * 0.5f;
    float stam_bar_y_top = stam_bar_y - stam_bar_h * 0.5f;

    // background / border
    CP_Settings_Fill(CP_Color_Create(20, 20, 20, 220));
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_StrokeWeight(2.0f);
    CP_Graphics_DrawRect(stam_bar_x, stam_bar_y_top, stam_bar_w, stam_bar_h);

    // empty bar
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(60, 60, 60, 255));
    CP_Graphics_DrawRect(stam_bar_x + 2.0f, stam_bar_y_top + 2.0f,
        stam_bar_w - 4.0f, stam_bar_h - 4.0f);

    // filled stamina (left-to-right)
    float stam_fill_w = (stam_bar_w - 4.0f) * stam_frac;
    CP_Settings_Fill(CP_Color_Create(100, 220, 255, 255)); // cyan-ish
    CP_Graphics_DrawRect(stam_bar_x + 2.0f, stam_bar_y_top + 2.0f,
        stam_fill_w, stam_bar_h - 4.0f);

    ////small label on top
    //CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
    //CP_Settings_TextSize(14);
    //CP_Font_Set(g_font);
    //CP_Settings_Fill(CP_Color_Create(255, 255, 255, 200));
    //CP_Font_DrawText("STAMINA", status_x, stam_bar_y_top - 2.0f);

    

    // HP & DMG
    float max_health = (pl->hurtbox.curHP > 0.0f) ? pl->hurtbox.maxHP : 1.0f;
    float health_frac = pl->hurtbox.curHP / max_health;
    if (health_frac < 0.0f) health_frac = 0.0f;
    if (health_frac > 1.0f) health_frac = 1.0f;

    float health_bar_w = 260.0f;
    float health_bar_h = 14.0f;
    float health_bar_y = status_y - 5.0f;          // slightly above the text
    
    CP_Settings_RectMode(CP_POSITION_CORNER);

    float health_bar_x = status_x - health_bar_w * 0.5f;
    float health_bar_y_top = health_bar_y - health_bar_h * 0.5f;

    // background / border
    CP_Settings_Fill(CP_Color_Create(20, 20, 20, 220));
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_StrokeWeight(2.0f);
    CP_Graphics_DrawRect(health_bar_x, health_bar_y_top, health_bar_w, health_bar_h);

    // empty bar
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(60, 60, 60, 255));
    CP_Graphics_DrawRect(health_bar_x + 2.0f, health_bar_y_top + 2.0f,
        health_bar_w - 4.0f, health_bar_h - 4.0f);

    // filled health (left-to-right)
    float health_fill_w = (health_bar_w - 4.0f) * health_frac;
    CP_Settings_Fill(CP_Color_Create(255, 100, 50, 255)); 
    CP_Graphics_DrawRect(health_bar_x + 2.0f, health_bar_y_top + 2.0f,
        health_fill_w, health_bar_h - 4.0f);

    //small label on top
   /* CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
    CP_Settings_TextSize(14);
    CP_Font_Set(g_font);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 200));
    CP_Font_DrawText("HEALTH", status_x, stam_bar_y_top - 2.0f);*/
   /* char status[64];
    sprintf_s(status, sizeof(status),
        "HP: %d/%d   DMG: %.1f",
        (int)pl->hurtbox.curHP,
        (int)pl->hurtbox.maxHP,
        pl->hitbox[0].damage);

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_TextSize(20);
    CP_Font_Set(g_font);*/

    //// shadow
    //CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    //CP_Font_DrawText(status, status_x + 2.0f, status_y + 2.0f);

    //// main text
    //CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
    //CP_Font_DrawText(status, status_x, status_y);

    //RESTORE GLOBAL SETTINGS
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
}

//Pause Menu

void ui_draw_pause_menu(float lerp,
    int* paused,
    int* show_ctrls,
    int* leave,
    Timer* leave_tmr,
    int dev_mode)
{
    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

    CP_Settings_Tint(CP_Color_Create(0, 0, 0,
        CP_Math_LerpInt(255, 50, lerp)));

    //overlay dim
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 160));
    CP_Graphics_DrawRect(w * 0.5f, h * 0.5f, w, h);

    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_TextSize(34);
    CP_Font_Set(g_font);
    CP_Font_DrawText("Paused", w * 0.5f, h * 0.5f - 150.0f);

    // buttons
    float bw = 260.0f, bh = 64.0f;
    float cx = w * 0.5f;
    float by1 = h * 0.5f - 70.0f;   // Resume
    float by2 = h * 0.5f + 10.0f;   // Controls
    float by3 = h * 0.5f + 90.0f;   // Main Menu

    if (ui_button(cx - bw * 0.5f, by1 - bh * 0.5f, bw, bh, "Resume")) {
        *paused = 0;
        *show_ctrls = 0;
    }

    if (ui_button(cx - bw * 0.5f, by2 - bh * 0.5f, bw, bh, "Controls")) {
        *show_ctrls = !(*show_ctrls);
    }

    if (ui_button(cx - bw * 0.5f, by3 - bh * 0.5f, bw, bh, "Main Menu")) {
        timer_reset(leave_tmr);
        *leave = 1;
        *show_ctrls = 0;
        g_alpha_flag = TRUE;
    }

    if (*leave == 1 && !timer_update(leave_tmr)) {
        *paused = 0;
        *leave = 0;
        CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
    }

    // controls panels
    if (*show_ctrls) {
        float panel_w = 420.0f;
        float panel_h = 620.0f;
        float gap = 60.0f;

        float cx_left = w * 0.5f - (panel_w + gap);
        float cx_right = w * 0.5f + (panel_w + gap);
        float cy = h * 0.5f - 20.0f;

        CP_Settings_RectMode(CP_POSITION_CENTER);
        CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 80));
        CP_Settings_StrokeWeight(2.0f);

        //LEFT PANEL (Actual Gameplay Controls)
        CP_Settings_NoFill();
        CP_Graphics_DrawRect(cx_left, cy, panel_w, panel_h);

        CP_Settings_Fill(CP_Color_Create(10, 10, 10, 220));
        CP_Graphics_DrawRect(cx_left, cy, panel_w, panel_h);

        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
        CP_Settings_TextSize(24);
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 240));
        CP_Font_Set(g_font);

        float text_x_left = cx_left - panel_w * 0.5f + 26.0f;
        float text_y = cy - panel_h * 0.5f + 26.0f;

        const char* text_left =
            "GAMEPLAY BINDS\n"
            "\n"
            " Movement\n"
            "  WASD   - Move player\n"
            "  SHIFT  - Dash\n"
            "\n"
            " Attacks\n"
            "  M1     - Light attack (quick swing)\n"
            "  M2     - Heavy attack (slower, higher dmg)\n"
            "\n"
            " Frenzy\n"
            "  Q      - Trigger Frenzy when combo is ready\n"
            "\n"
            " Powerups\n"
            "  X/C/V  - Use Powerup Slots 1-3\n"   
            "\n"
            " Consumables\n"
            "  1-4    - Use Consumable Slots 1-4\n"
            "\n"
            " Score / Combo\n"
            "  (auto) - Kills build combo & score;\n"
            "           keep chaining hits to maintain Frenzy.\n";

        CP_Font_DrawTextBox(text_left, text_x_left, text_y, panel_w - 52.0f);

        // RIGHT PANEL (Config; Cheats) only when dev_mode is on
        if (dev_mode) {
            CP_Settings_NoFill();
            CP_Graphics_DrawRect(cx_right, cy + 60.0f, panel_w, panel_h + 140.0f);

            CP_Settings_Fill(CP_Color_Create(10, 10, 10, 220));
            CP_Graphics_DrawRect(cx_right, cy + 60.0f, panel_w, panel_h + 140.0f);

            CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
            CP_Settings_TextSize(22);
            CP_Settings_Fill(CP_Color_Create(255, 255, 255, 240));
            CP_Font_Set(g_font);

            float text_x_right = cx_right - panel_w * 0.5f + 26.0f;

            const char* text_right =
                "CONFIG / DEV - POWERUPS\n"
                "  5      - Force activate ONE HIT WONDER\n"
                "  6      - Force activate ARMS NEVER TIRED\n"
                "  7      - Force activate FURTHER KNOCKBACK\n"
                "  8      - Force activate INVINCIBLE\n"
                "  9      - Force activate FRENZY\n"
                "\n"
                "  H      - Add ARMS NEVER TIRED to inventory\n"
                "  J      - Add ONE HIT WONDER to inventory\n"
                "  K      - Add FURTHER KNOCKBACK to inventory\n"
                "  L      - Add INVINCIBLE to inventory\n"
                "\n"
                "  R      - Spawn ONE HIT WONDER orb at cursor\n"
                "  T      - Spawn ARMS NEVER TIRED orb at cursor\n"
                "  Y      - Spawn FURTHER KNOCKBACK orb at cursor\n"
                "  U      - Spawn INVINCIBLE orb at cursor\n"
                "\n"
                "CONFIG / DEV - CONSUMABLES\n"
                "  I      - Spawn MEDPACK on ground at cursor\n"
                "  O      - Spawn DAMAGE PILL on ground at cursor\n"
                "  ;      - Add MEDPACK to bag\n"
                "  '      - Add DAMAGE PILL to bag\n"
                "\n"
                "DEBUG / SYSTEM\n"
                "  ESC    - Pause / Resume\n"
                "  F1     - Toggle debug overlay\n"
                "  F2     - Toggle global enemy AI on/off\n"
                "  =      - Respawn player\n"
                "  M      - Trigger camera shake\n"
                "  \\     - Force spawn enemies\n";

            CP_Font_DrawTextBox(text_right, text_x_right, text_y, panel_w - 52.0f);
        }
        else {
            // Optional: small hint box instead of full dev cheats panel
            CP_Settings_NoFill();
            CP_Graphics_DrawRect(cx_right, cy - 200.0f, panel_w, panel_h * 0.4f);

            CP_Settings_Fill(CP_Color_Create(10, 10, 10, 220));
            CP_Graphics_DrawRect(cx_right, cy - 200.0f, panel_w, panel_h * 0.4f);

            CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
            CP_Settings_TextSize(22);
            CP_Settings_Fill(CP_Color_Create(255, 255, 255, 240));
            CP_Font_Set(g_font);

            float text_x_right = cx_right - panel_w * 0.5f + 26.0f;
            const char* text_right_locked =
                "DEV CONTROLS LOCKED\n"
                "\n"
                "Enable DEV MODE to view:\n"
                "  - Spawn/debug shortcuts\n"
                "  - Powerup cheats\n"
                "  - Testing tools\n";

            CP_Font_DrawTextBox(text_right_locked, text_x_right, text_y, panel_w - 52.0f);
        }
    }
}
void ui_draw_gameover(float lerp,
    const Timer* global_timer,
    const Score* score,
    int* restart,
    int* leave,
    Timer* leave_tmr,int leaderboard_count)
{

    float w = (float)CP_System_GetWindowWidth();
    float h = (float)CP_System_GetWindowHeight();

   
    //tint
    CP_Settings_Tint(CP_Color_Create(0, 0, 0, CP_Math_LerpInt(255, 50, lerp)));

    // overlay dim
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 160));
    CP_Graphics_DrawRect(w * 0.5f, h * 0.5f, w, h);

    // title
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_TextSize(50);
    CP_Font_Set(g_font);
    CP_Font_DrawText("Game Over", w * 0.5f, h * 0.5f - 150.0f);

    // Current Time
    char go_curtime[50] = { 0 };
    sprintf_s(go_curtime, sizeof(go_curtime),
        "Current Time : %d", (int)global_timer->current_time);
    CP_Font_DrawText(go_curtime, w * 0.5f, h * 0.5f - 300.0f);

    // Score
    char scbuf[32];
    sprintf_s(scbuf, sizeof(scbuf), "%d", score->points);
    CP_Font_DrawText(scbuf, w * 0.5f, h * 0.5f - 250.0f);

    // buttons
    float bw = 260.0f, bh = 64.0f;
    float cx = w * 0.5f;
    float by1 = h * 0.5f - 40.0f;   // Respawn
    float by2 = h * 0.5f + 50.0f;   // Main Menu

    if (ui_button(cx - bw * 0.5f, by1 - bh * 0.5f, bw, bh, "Respawn")) {
        timer_reset(leave_tmr);
        *restart = 1;
        g_alpha_flag = TRUE;
    }
    if (ui_button(cx - bw * 0.5f, by2 - bh * 0.5f, bw, bh, "Main Menu")) {
        timer_reset(leave_tmr);
        *leave = 1;
        g_alpha_flag = TRUE;
    }
    if (*restart == 1 && !timer_update(leave_tmr)) {
        if (inputbox_gameover.activated) {
            if (inputbox_gameover.text[0] == '\0') { sprintf_s(inputbox_gameover.text, sizeof(inputbox_gameover.text), "Random"); }
            save_scoreboard(&leaderboard, leaderboard_count, inputbox_gameover.text, global_timer->current_time, g_score.points);
        }
        *restart = 0;
        CP_Engine_SetNextGameStateForced((FunctionPtr)world_init, (FunctionPtr)world_update, (FunctionPtr)world_exit);
    }
    else if (*leave == 1 && !timer_update(leave_tmr)) {
        if (inputbox_gameover.activated) {
            if (inputbox_gameover.text[0] == '\0') { sprintf_s(inputbox_gameover.text, sizeof(inputbox_gameover.text), "Random"); }
            save_scoreboard(&leaderboard, leaderboard_count, inputbox_gameover.text, global_timer->current_time, g_score.points);
        }
        *leave = 0;
        CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
    }

    CP_Settings_TextSize(25.0f);
    CP_Font_Set(g_font);
    CP_Font_DrawText("Enter name", w * 0.5f, h * 0.65f);

    inputbox_update(&inputbox_gameover);
    inputbox_render(&inputbox_gameover);
}

void ui_draw_frenzy_banner(int frenzy_awarded,
    int frenzy_active,
    float* blink_timer)
{
    if (!frenzy_awarded && !frenzy_active) {
        //reset when frenzy is off & not awarded
        *blink_timer = 0.0f;
        return;
    }

    //Blink
    *blink_timer += CP_System_GetDt();

    const float period = 0.6f;
    const float half = period * 0.5f;
    int show = fmodf(*blink_timer, period) < half;
    if (!show) return;

    const float w = (float)CP_System_GetWindowWidth();
    const float x = w * 0.5f;
    const float y = (float)CP_System_GetWindowHeight() - 250.0f;

    CP_Settings_TextSize(40);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
    CP_Font_Set(g_font);

    if (frenzy_active) {
        //shadow
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Font_DrawText("FRENZY MODE ACTIVATED", x + 2.0f, y + 2.0f);
        //main
        CP_Settings_Fill(CP_Color_Create(255, 48, 48, 255));
        CP_Font_DrawText("FRENZY MODE ACTIVATED", x, y);
    }
    else {
        //shadow
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Font_DrawText("FRENZY MODE READY", x + 2.0f, y + 2.0f);
        CP_Font_DrawText("'Q' TO ACTIVATE", x + 2.0f, y + 34.0f);

        //main
        CP_Settings_Fill(CP_Color_Create(255, 48, 48, 255));
        CP_Font_DrawText("FRENZY MODE READY", x, y);
        CP_Font_DrawText("'Q' TO ACTIVATE", x, y + 34.0f);
    }
}

char debug_text[12][250] = { 0 };
CP_Vector debug_text_pos[12] = { 0 };

void ui_draw_debug_overlay(const Player* pl,
    float grid_pos_X, float grid_pos_Y,
    float grid_total_width, float grid_total_height,
    int global_ai){

    float ohw_left = 0.0f, arms_left = 0.0f, frenzy_left = 0.0f, fknock_left = 0.0f;

    for (int i = 0; i < MAX_POWERUP_SLOTS; ++i) {
        if (!pl->inv.slots[i].occupied) continue;
        PowerUp* it = &pl->inv.slots[i].item;
        if (!it->active) continue;
        if (it->type == PU_ONE_HIT_WONDER)   ohw_left = it->time_left;
        if (it->type == PU_ARMS_NEVER_TIRED) arms_left = it->time_left;
        if (it->type == PU_FURTHER_KNOCKBACK) fknock_left = it->time_left;
        if (it->type == PU_FRENZY_MODE)      frenzy_left = it->time_left;
    }

    int s0occ = pl->inv.slots[0].occupied;
    int s1occ = pl->inv.slots[1].occupied;
    int s2occ = pl->inv.slots[2].occupied;
    int s0act = s0occ ? pl->inv.slots[0].item.active : 0;
    int s1act = s1occ ? pl->inv.slots[1].item.active : 0;

    //================text init=========================
     if (on_grid(grid_pos_X, grid_pos_Y,
    grid_total_width, grid_total_height,
        pl->player_body.pos.x, pl->player_body.pos.y)) {

            sprintf_s(debug_text[0], sizeof(debug_text[0]),
                "Grid Pos: %d:%d",
                grid_find_i(0.0f, MAXGRID_I, GRID_HEIGHT, pl->player_body.pos.y),
                grid_find_j(0.0f, MAXGRID_J, GRID_WIDTH, pl->player_body.pos.x));
    }
    else {
        sprintf_s(debug_text[0], sizeof(debug_text[0]), "Player not on grid");
    }
    sprintf_s(debug_text[1], sizeof(debug_text[1]), 
        "Charging: %d Charged: %d Current ChargeTime: %.2f Current HitboxTime: %.2f",
        getCharging(), getCharged(), getChargedTime(), pl->hitbox[0].current_time);

    sprintf_s(debug_text[2], sizeof(debug_text[2]), "Current DT: %.4f", CP_System_GetDt());


    sprintf_s(debug_text[3], sizeof(debug_text[3]), "Player Moving : %d Player State: %d",
        pl->player_body.is_moving, pl->player_body.state);

    sprintf_s(debug_text[4], sizeof(debug_text[4]), "Player HP: %d",
        (int)pl->hurtbox.curHP);

    sprintf_s(debug_text[5], sizeof(debug_text[5]),
        "Player Force: %.1f,%.1f",
        pl->player_body.applied_force.x,
        pl->player_body.applied_force.y);

    sprintf_s(debug_text[6], sizeof(debug_text[6]),
        "Player Acceleration: %.1f,%.1f",
        pl->player_body.acceleration.x,
        pl->player_body.acceleration.y);


    sprintf_s(debug_text[7], sizeof(debug_text[7]),
        "Player Velocity: %.1f,%.1f",
        pl->player_body.velocity.x,
        pl->player_body.velocity.y);


    // Modified by Zejin
    sprintf_s(debug_text[8], sizeof(debug_text[8]),
        "CanAttack: %d  curCD: %.2f  CD: %.2f  DMG: %.2f",
        pl->can_attack,
        pl->curattack_CD,
        pl->attack_CD,
        pl->hitbox[0].damage);

    sprintf_s(debug_text[9], sizeof(debug_text[9]), "Global_AI: %d", global_ai);

    sprintf_s(debug_text[10], sizeof(debug_text[10]),
        "PU: OHW %.1fs | ARMS %.1fs | F_K %.1fs\n"
        "S0 occ=%d act=%d |\n S1 occ=%d act=%d |\n S2 occ=%d",
        ohw_left, arms_left, fknock_left,
        s0occ, s0act, s1occ, s1act, s2occ);


    // Frenzy State
    sprintf_s(debug_text[11], sizeof(debug_text[11]),
        "FRENZY: %s (%.1fs)",
        (pl->frenzy_active ? "ACTIVATED" : "OFF"),
        pl->frenzy_time_left);
    //==================================================

    //=============text pos init=========================
    debug_text_pos[0] = CP_Vector_Set(30.0f,   10.0f);
    debug_text_pos[1] = CP_Vector_Set(80.0f,   30.0f);
    debug_text_pos[2] = CP_Vector_Set(30.0f,   50.0f);
    debug_text_pos[3] = CP_Vector_Set(30.0f,   70.0f);
    debug_text_pos[4] = CP_Vector_Set(30.0f,   90.0f);
    debug_text_pos[5] = CP_Vector_Set(30.0f,  110.0f);
    debug_text_pos[6] = CP_Vector_Set(30.0f,  130.0f);
    debug_text_pos[7] = CP_Vector_Set(30.0f,  150.0f);
    debug_text_pos[8] = CP_Vector_Set(30.0f,  170.0f);
    debug_text_pos[9] = CP_Vector_Set(30.0f,  190.0f);  
    debug_text_pos[10] = CP_Vector_Set(30.0f, 210.0f); //powerup debug
    debug_text_pos[11] = CP_Vector_Set(30.0f, 230.0f); //frenzy
    //===================================================

    //=============text display=========================
    //setting
    CP_Settings_Fill(CP_Color_CreateHex(black));
    CP_Settings_TextSize(20);
    CP_Font_Set(g_font);

    //display debug text
    for (int i = 0; i < 12; ++i) {
        CP_Font_DrawTextBox(debug_text[i], debug_text_pos[i].x, debug_text_pos[i].y, 520);
    }
    //==================================================
    
}

void ui_draw_text(float position_x, float position_y, float size, const char* text, int alpha, CP_BOOL shadow) {
    CP_Font_Set(g_font);
    CP_Settings_TextSize(size);


    if (shadow == TRUE) {
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, alpha));
    CP_Font_DrawText(text, position_x + 5, position_y + 5);
    }

    CP_Settings_Fill(CP_Color_Create(255, 255, 255, alpha));
    CP_Font_DrawText(text, position_x, position_y);
}

void ui_draw_score_popups(void)
{
    for (int i = 0; i < SCORE_POPUP_MAX; ++i) {
        if (g_score_popups[i].t <= 0.0f || g_score_popups[i].amount == 0)
            continue;

        float t = g_score_popups[i].t / SCORE_POPUP_DURATION;
        float rise = 30.0f;
        float x = g_score_popups[i].x;
        float y = g_score_popups[i].y - 40.0f - (1.0f - t) * rise;
        int alpha = (int)(255 * t);

        char buf[32];
        sprintf_s(buf, sizeof(buf), "%d", g_score_popups[i].amount);

        CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_BOTTOM);
        CP_Settings_TextSize(24);
        CP_Font_Set(g_font);
        CP_Settings_Fill(CP_Color_Create(255, 255, 0, alpha));

        CP_Font_DrawText(buf, x, y);
    }
}