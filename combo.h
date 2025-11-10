#pragma once
#include "player.h"

typedef struct ComboTracker {
    int   count;          //0 = off
    float time_left;       //time remaining to extend the combo chain
    float window;          //time window per link

    float decay_timer;     //decay; decrement every 1s

    int   frenzy_awarded;  // 0/1 triggers when combo is 6x
} ComboTracker;

void combo_init(ComboTracker* c, float window);
void combo_reset(ComboTracker* c);
void combo_on_kill(ComboTracker* c);
void combo_update(ComboTracker* c, float dt, struct Player* p);