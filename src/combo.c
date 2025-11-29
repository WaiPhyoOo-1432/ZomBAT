//AUTHOR:	 Zejin Kendreich Dayap Chen
//EMAIL:	 chen.z@digipen.edu

#include "combo.h"
#include "powerups.h"
#include "global.h"
#include "score.h"
#include "audio.h"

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

    if (g_JP_combo) {
        //TUAN COMBO AUDIOS
        if (c->count == 2) {
            //DOUBLE
            //narrator_play_spam(3);
        }
        else if (c->count == 3) {
            //TRIPLE
        }
        else if (c->count == 4) {
            //QUATRA
        }
        else if (c->count == 5) {
            //PENTA
        }
    }
}

void combo_update(ComboTracker* c, float dt) {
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
