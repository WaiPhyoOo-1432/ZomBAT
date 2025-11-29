//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu


#include "score.h"
#include "cprocessing.h"

ScorePopup g_score_popups[SCORE_POPUP_MAX]; // global instance

void score_init(Score* s) {
    if (!s) return;
    s->points = 0;
}

void score_add(Score* s, int amount) {
    if (!s) return;
    s->points += amount;
    if (s->points < 0) s->points = 0; // safety
}

void score_on_kill(Score* s, int combo_count) {
    if (!s) return;
    int mult = (combo_count > 0) ? combo_count : 1;
    score_add(s, BASE_KILL_POINTS * mult);
}

void score_on_powerup_activation(Score* s) {
    if (!s) return;
    score_add(s, POWERUP_ACTIVATION_POINTS);
}

void score_on_frenzy(Score* s) {
    if (!s) return;
    score_add(s, FRENZY_BONUS_POINTS);
}

void score_popup_spawn(float x, float y, int amount)
{
    for (int i = 0; i < SCORE_POPUP_MAX; ++i) {
        if (g_score_popups[i].t <= 0.0f) {
            g_score_popups[i].x = x;
            g_score_popups[i].y = y;
            g_score_popups[i].amount = amount;
            g_score_popups[i].t = SCORE_POPUP_DURATION;
            return;
        }
    }
}

void score_popup_update(float dt)
{
    for (int i = 0; i < SCORE_POPUP_MAX; ++i) {
        if (g_score_popups[i].t > 0.0f) {
            g_score_popups[i].t -= dt;
            if (g_score_popups[i].t < 0.0f)
                g_score_popups[i].t = 0.0f;
        }
    }
}