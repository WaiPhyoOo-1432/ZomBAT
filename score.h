#pragma once

#ifndef SCORE_HEADER
#define SCORE_HEADER
#include "Global.h"
typedef struct Score {
    int points;
} Score;

typedef struct Leaderboard {
    char name[MAX_LEADERBOARD][255];
    float time[MAX_LEADERBOARD];
    int points[MAX_LEADERBOARD];
}Leaderboard;

void score_init(Score* s);
void score_add(Score* s, int amount);

// Events
void score_on_kill(Score* s, int combo_count);
void score_on_powerup_activation(Score* s);
void score_on_frenzy(Score* s);

extern Score g_score;

#endif // !SCORE_HEADER
