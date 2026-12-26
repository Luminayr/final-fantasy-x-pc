#ifndef FFX_SCENE_09642_H
#define FFX_SCENE_09642_H

#include "blur_track.h"
#include "mesh_pose.h"
#include "p8_effects.h"
#include "particle_emit_types.h"

typedef struct {
    P8PObj objects[7];
    P8Mtx transforms[3];
    MeshPose poses[3];
    P8Vec origin, emissionPosition;
    P8Vec standPosition;      /* 24 units behind the origin: Shiva is put there at the burst */
    ColorTrack flash;         /* 0x9A0 */
    u8 padA40[0xA0];
    BlurTrack blur;
    u8 padAFC[0x84];
    P8Fade fades[2];
    Burst burst;              /* 0xC00 */
    u8 padD28[0x20];
    float heading;
    u8 padD4C[0x18];
    int emissionFrames;
    int wD68;                   /* not used */
    int finished;
} Scene9642;

/* The particles of the effect, named after the functions that start them. */
enum ShivaParticle {
    SHIVA_PARTICLE_CLOAK_BURST = 0   /* three, 45 degrees apart */
};

/* Sprites in the particle file. */
enum {
    SHIVA_SPRITE_CLOAK_SPARKLE = 3
};

enum {
    SHIVA_MODEL_CLOAK = 0x3013
};

#endif
