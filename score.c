#include "score.h"

#define BASE_KILL_POINTS            100
#define POWERUP_ACTIVATION_POINTS    20
#define FRENZY_BONUS_POINTS         400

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