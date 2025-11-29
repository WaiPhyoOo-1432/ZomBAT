//AUTHOR:	 Zejin Kendreich Dayap Chen
//           PHAM MINH TUAN
//           Wai Phyo Oo
//EMAIL:	 chen.z@digipen.edu
//           minhtuan.pham@digipen.edu
//           w.phyooo@digipen.edu

#ifndef UI_HEADER
#define UI_HEADER

// Basic HP bar struct
typedef struct HP_BAR {
    float x, y, width, height;
} HP_BAR;

typedef struct Inputbox {
    int is_active,activated;
    CP_Font font;
    char text[256];
    int text_count;
    float text_size;
    float x, y, w, h;
    int curcolor,inicolor;
    int has_stroke;
}Inputbox;

//typedef struct Textbox {
//    float x, y;
//    CP_Font font;
//    char text[256];
//    int text_color;
//    float text_size;
//}Textbox;
//
//void textbox_init(Textbox* textbox, CP_Font font, CP_Vector pos, float text_size, int color);
//void textbox_render(Textbox* textbox);

void inputbox_rect_init(Inputbox* inputbox, CP_Font font, float x, float y,
    float width, float height, float text_size, int text_count, int has_stroke, int color);
void inputbox_update(Inputbox* inputbox);
void inputbox_render(Inputbox* inputbox);
void inputbox_destroy(Inputbox* inputbox);
void inputbox_update_text(Inputbox* inputbox);

void init_HP_BAR(HP_BAR* hp_bar, float x, float y, float w, float h);
void update_HP_BAR(HP_BAR* hp_bar, float new_pos_x, float new_pos_y);
void render_HP_BAR(HP_BAR* hp_bar, float curHP, float maxHP);
void destroy_HP_BAR(HP_BAR* hp_bar);

// Forward declarations for types used by UI functions
typedef struct Player Player;
typedef struct Score  Score;
typedef struct Timer  Timer;

Inputbox inputbox_gameover;

// Simple clickable button helper (now NON-static, implemented in ui.c)
int ui_button(float x, float y, float w, float h, const char* label);

// TOP HUD (score + timer + level + FPS)
void ui_draw_top_hud(const Score* score,
    const Timer* level_timer,
    int level);

// POWER-UP SLOTS (left side)
void ui_draw_powerup_slots(const Player* pl);

// CONSUMABLE BAR + HP/DMG STATUS (bottom)
void ui_draw_consumable_slots(const Player* pl);
void ui_draw_status_bar(const Player* pl);

// PAUSE MENU + CONTROLS OVERLAY
void ui_draw_pause_menu(float lerp,
    int* paused,
    int* show_ctrls,
    int* leave,
    Timer* leave_tmr,
    int dev_mode);

// GAME OVER
void ui_draw_gameover(float lerp,
    const Timer* global_timer,
    const Score* score,
    int* restart,
    int* leave,
    Timer* leave_tmr, int leaderboard_count);

// DEBUG OVERLAY
void ui_draw_debug_overlay(const Player* pl,
    float grid_pos_X, float grid_pos_Y,
    float grid_total_width, float grid_total_height,
    int global_ai);

// FRENZY BANNER
void ui_draw_frenzy_banner(int frenzy_awarded,
    int frenzy_active,
    float* blink_timer);

void ui_draw_score_popups(void);

void ui_draw_text(float position_x, float position_y, float size, const char* text, int alpha, CP_BOOL shadow);

#endif // !UI_HEADER
