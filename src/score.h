//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#ifndef SCORE_HEADER
#define SCORE_HEADER
#include "Global.h"


#define SCORE_POPUP_MAX       32
#define SCORE_POPUP_DURATION  0.6f
#define BASE_KILL_POINTS            100
#define POWERUP_ACTIVATION_POINTS    20
#define FRENZY_BONUS_POINTS         400

typedef struct Score {
    int points;
} Score;

// NEW
typedef struct ScorePopup {
    float x, y;      // screen-space position
    int amount;      // +points to display
    float t;         // duration left
} ScorePopup;

typedef struct Leaderboard {
    char name[MAX_LEADERBOARD][256];
    float time[MAX_LEADERBOARD];
    int points[MAX_LEADERBOARD];
}Leaderboard;

void score_init(Score* s);
void score_add(Score* s, int amount);

// Events
void score_on_kill(Score* s, int combo_count);
void score_on_powerup_activation(Score* s);
void score_on_frenzy(Score* s);

//score popup
void score_popup_spawn(float x, float y, int amount);
void score_popup_update(float dt);

extern Score g_score;
extern ScorePopup g_score_popups[SCORE_POPUP_MAX];

#endif // !SCORE_HEADER
