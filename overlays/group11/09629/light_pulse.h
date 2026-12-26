#ifndef FFX_09629_LIGHT_PULSE_H
#define FFX_09629_LIGHT_PULSE_H

#include "../../ego_init.h"

/* Steps of the light, in the order in which they run. */
enum LightPulseStep {
    LIGHT_PULSE_START = 0,
    LIGHT_PULSE_RISES = 1,
    LIGHT_PULSE_FALLS = 2,      /* then the next pulse */
    LIGHT_PULSE_CHANGE = 50,
    LIGHT_PULSE_CHANGES = 51,   /* to the new colors, light 2 also to its new direction */
    LIGHT_PULSE_HOLD = 10,
    LIGHT_PULSE_HOLDS = 11,
    LIGHT_PULSE_RESTORES = 10000,
    LIGHT_PULSE_FINISHED = 20000
};

/* Changes the lights of the battle and puts them back. A delta is the way from the color at the start to the new one. */
typedef struct {
    float ambientColor[4];
    float unused10[4];
    float ambientDelta[4];      /* 0x20 */
    float light2Color[4];
    float light2Delta[4];       /* 0x40 */
    float light2StartDir[4];
    float light2EndDir[4];      /* 0x60 */
    float light0Color[4];
    float light0Delta[4];       /* 0x80 */
    float light1Color[4];
    float light1Delta[4];       /* 0xA0 */
    float ambientBlend;         /* 0xB0 0: as at the start, 1: the new color; pulses before the lights change */
    float lightBlend;           /* 0xB4 the same for the lights 0 to 2 */
    EgoTask task;               /* 0xB8 */
    u32 state;                  /* 0xD0 */
    s32 timer;                  /* 0xD4 */
    s32 pulses;                 /* 0xD8 left */
} LightPulse;

extern void draws_sword_light_pulse_start(LightPulse *pulse, EgoChr *caster, EgoStdMat *mat);

#endif
