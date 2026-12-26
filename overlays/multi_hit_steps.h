#ifndef FFX_MULTI_HIT_STEPS_H
#define FFX_MULTI_HIT_STEPS_H

/* Overdrives that strike several times: steps of the director, which shares the hits out among the targets, and of
 * one hit. */

enum MultiHitDirectorStep {
    MULTI_HIT_SETUP = 0,
    MULTI_HIT_SHARE_OUT = 10,
    MULTI_HIT_STRIKES = 11,     /* starts one hit after the other */
    MULTI_HIT_BRIGHTEN = 12,    /* only where the scene has darkened the map */
    MULTI_HIT_END = 10000
};

/* The state of a hit is also the state of its slot. */
enum MultiHitStrikeStep {
    STRIKE_BEFORE_DAMAGE = 0,
    STRIKE_AFTER_DAMAGE = 1,    /* until its particles have ended */
    STRIKE_FREE = 255
};

#endif
