#pragma once

typedef struct Score {
    int points;
} Score;

void score_init(Score* s);
void score_add(Score* s, int amount);

// Events
void score_on_kill(Score* s, int combo_count);
void score_on_powerup_activation(Score* s);
void score_on_frenzy(Score* s);

extern Score g_score;