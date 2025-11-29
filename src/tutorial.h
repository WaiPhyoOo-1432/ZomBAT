//AUTHOR:	 Zejin Kendreich Dayap Chen
//           PHAM MINH TUAN
//EMAIL:	 chen.z@digipen.edu
//           minhtuan.pham@digipen.edu


#ifndef TUTORIAL_H_
#define TUTORIAL_H_

// Counts for tutorial-specific objects
#define TUT_A3_NUM_ORBS   4
#define TUT_A4_NUM_CONS   3
#define TUT_MAX_MSG_LEN   256

// Tutorial progression states
typedef enum TutorialStage {
    // AREA 1 – Basic Controls
    TUT_A1_MOVE = 0,
    TUT_A1_DASH,
    TUT_A1_LIGHT,
    TUT_A1_HEAVY,
    TUT_A1_CHARGED,

    // AREA 2 – Zombies & Knockback
    TUT_A2_KNOCKBACK_LAUNCH,     // hit zombie to send it flying
    TUT_A2_KILL_ONE,             // kill that zombie
    TUT_A2_HIT_ENEMIES_TOGETHER, // launched zombie bumps another
    TUT_A2_FRENZY_KILLS,         // get enough kills to unlock frenzy
    TUT_A2_FRENZY_Q,             // press Q to activate
    TUT_A2_FRENZY_WAVE,          // kill wave during Frenzy

    // AREA 3 – Powerups
    TUT_A3_PICKUP_POWERUP,       // walk over orb
    TUT_A3_USE_SLOT,             // X/C/V
    TUT_A3_STACK_AND_E,          // E to activate all
    TUT_A3_DAMAGE_KILLS,         // kill some enemies with dmg buff
    TUT_A3_INFO_HOVER,           // SPACE to continue

    // AREA 4 – Consumables
    TUT_A4_PICKUP_CONSUMABLE,    // walk over
    TUT_A4_OPEN_CHEST,           // open a chest
    TUT_A4_USE_CONSUMABLE,       // 1/2/3/4
    TUT_A4_INFO_HOVER,           // SPACE to continue

    TUT_DONE
} TutorialStage;

// Public API
void tutorial_init(void);
void tutorial_update(void);
void tutorial_exit(void);

#endif // TUTORIAL_H_
