#include "combo.h"
#include "powerups.h"
#include "global.h"
#include "score.h"

void combo_init(ComboTracker* c, float window) {
    c->count = 0;
    c->time_left = 0.0f;
    c->window = window;
    c->decay_timer = 0.0f;
    c->frenzy_awarded = 0;
}

void combo_reset(ComboTracker* c) {
    c->count = 0;
    c->time_left = 0.0f;
    c->decay_timer = 0.0f;
    c->frenzy_awarded = 0;
}

//tuan this is combo tracker on kill. do c->count to determine your conditions
void combo_on_kill(ComboTracker* c) {
    if (c->time_left <= 0.0f) c->count = 1;
    else                      c->count += 1;

    c->time_left = (c->count == 6) ? 6.0f : c->window; //refresh link window
    c->decay_timer = 0.0f;      //stop decay while chaining combo
}

void combo_update(ComboTracker* c, float dt, struct Player* p) {
    //link window countdown
    if (c->time_left > 0.0f) {
        c->time_left -= dt;
        if (c->time_left <= 0.0f) {
            c->time_left = 0.0f;
            c->decay_timer = 1.0f; //start 1-per-second decay
        }
    }
    //decay phase
    else if (c->count > 0) {
        c->decay_timer -= dt;
        while (c->decay_timer <= 0.0f && c->count > 0) {
            c->count -= 1;
            c->decay_timer += 1.0f;
        }
        if (c->count == 0) c->decay_timer = 0.0f;
    }

    //Frenzy at 6x
    if (c->count >= 6) {
        if (!c->frenzy_awarded) {
            c->frenzy_awarded = 1;
        } 
    }
    else {
        c->frenzy_awarded = 0; //go back to 0 when below 6x
    }
}
