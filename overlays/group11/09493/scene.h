#ifndef FFX_09493_SCENE_H
#define FFX_09493_SCENE_H

#include "animated_trail.h"
#include "color_track.h"
#include "energy_rain_target.h"
#include "p8_hit_effect.h"
#include "p8_types.h"
#include "particle_shake.h"
#include "p8_api.h"

/* One of the sixteen beams: it flies along a curve, bursts at the end and leaves a fading trail. */
typedef struct {
    float points[4][4];     /* 0x000: control points of the curve */
    P8Vec position;         /* 0x040: while the trail fades */
    P8Vec velocity;         /* 0x050 */
    P8PObj burst;           /* 0x060 */
    AnimatedTrail trail;    /* 0x190 */
    int remaining;          /* 0x3C0: frames left on the curve */
    int duration;           /* 0x3C4 */
    int fade;               /* 0x3C8: frames left of the fade */
} EnergyRainBeam;

/* Work area of the Energy Rain scene under water. The field names are guessed from their use. */
typedef struct {
    P8PObj particles[11];   /* 0x0000 */
    P8Mtx casterMatrix;     /* 0x0D10: the last row is the position */
    u8 pad0D50[0x200];
    float casterRotation[4];      /* 0x0F50 */
    P8Vec casterPosition;   /* 0x0F60 */
    P8Vec origin;           /* 0x0F70: where the caster stands before the scene */
    u8 pad0F80[0x20];
    P8Vec swimPosition;     /* 0x0FA0: end of the swim backwards */
    P8Vec returnRotation;     /* 0x0FB0: towards the targets */
    P8Vec targetCenter;     /* 0x0FC0 */
    u8 pad0FD0[0x20];
    ColorTrack flashes[2];  /* 0x0FF0 */
    ParticleShake shake;    /* 0x1130 */
    u8 pad1160[0x30];
    P8Fade fades[3];        /* 0x1190 */
    EnergyRainBeam beams[16];     /* 0x1250 */
    EnergyRainTarget targets[8];  /* 0x4F50 */
    P8HitSound sounds[3];   /* 0x5650: launch, charge, explosion */
    float yaw;              /* 0x5710: of the caster */
    u8 pad5714[0xC];
    int swimFrames;         /* 0x5720 */
    int swimDuration;       /* 0x5724 */
    int afterimage;         /* 0x5728: -1 = none */
    int success;            /* 0x572C: the overdrive input was in time */
    int finished;           /* 0x5730 */
} EnergyRainWork;

extern EnergyRainWork *g_scene_work;
extern P8PppMgr g_particle_mgr;

/* The particles of the effect, named after the functions that start them. The numbers differ from
 * those on land (09436). */
enum EnergyRainParticle {
    ENERGY_RAIN_PARTICLE_EXPLOSION = 0,       /* MsGetDamageLimit is not 0 */
    ENERGY_RAIN_PARTICLE_BEAM_HIT = 2,
    ENERGY_RAIN_PARTICLE_CHARGE_ORB = 4,      /* at the tip of the sword */
    ENERGY_RAIN_PARTICLE_LAUNCH = 8,
    ENERGY_RAIN_PARTICLE_EXPLOSION_MISS = 9
};

#endif
