#ifndef FFX_09631_SCENE_H
#define FFX_09631_SCENE_H

#include "model_trail.h"
#include "p8_effects.h"

/* Work area of the Dark Bahamut summoning: FadeScene of 09212 and 09643 with some regions packed
 * earlier. The field names are guessed from their use. */
typedef struct {
    FadeActor actors[8];               /* 0x0000 */
    float model[4][4];              /* 0x0980: of Bahamut, the last row is the position */
    float lightColors[4][4];        /* 0x09C0 */
    float lightPositions[4][4];     /* 0x0A00 */
    float angles[4];                /* 0x0A40 */
    float position[4];              /* 0x0A50 */
    float origin[4];                /* 0x0A60 */
    u8 pad0A70[0x10];
    float velocity[4];              /* 0x0A80: [1] is the speed of the spin or of the climb */
    float target[4];                /* 0x0A90: [1] is the change of velocity[1] */
    ColorTrack flashes[2];          /* 0x0AA0 */
    BlurTrack blurs[2];             /* 0x0BE0 */
    ParticleShake shake;            /* 0x0C18 */
    u8 pad0C48[0x38];
    P8Fade fade;                    /* 0x0C80 */
    u8 pad0CC0[0x180];
    ModelColorFade backColor;       /* 0x0E40 */
    ModelTrailSet set;              /* 0x0E80, 0x3160 bytes in all */
} DarkBahamutWork;

extern DarkBahamutWork *g_scene_work;

/* The particles of the effect, named after the functions that start them. */
enum BahamutParticle {
    BAHAMUT_PARTICLE_LANDING = 0,        /* on the ground, after LANDING_DUST */
    BAHAMUT_PARTICLE_DESCENT = 1,
    BAHAMUT_PARTICLE_LANDING_DUST = 2,
    BAHAMUT_PARTICLE_ASCENT_BURST = 3,
    BAHAMUT_PARTICLE_EMBLEM_BURST = 4,
    BAHAMUT_PARTICLE_LIT_DESCENT_0 = 6,  /* both start together; what makes them differ is not known */
    BAHAMUT_PARTICLE_LIT_DESCENT_1 = 7
};

/* Sprites in the particle file. */
enum {
    BAHAMUT_SPRITE_TRAIL = 8
};

#endif
