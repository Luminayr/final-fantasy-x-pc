#ifndef FFX_09436_SCENE_H
#define FFX_09436_SCENE_H

#include "animated_trail.h"
#include "color_track.h"
#include "energy_rain_target.h"
#include "p8_effects.h"
#include "p8_types.h"
#include "particle_pose.h"
#include "particle_shake.h"
#include "externs.h"

/* One beam: a trail along a cubic curve, with a hit particle at its end. */
typedef struct {
    float points[4][4];         /* 0x000: control points, the last one is the end */
    P8PObj hit;                 /* 0x040 */
    AnimatedTrail trail;        /* 0x170: gets shorter after the hit */
    int remaining;              /* 0x3A0: frames left on the curve */
    int duration;               /* 0x3A4 */
    u8 pad3A8[8];
} EnergyRainBeam;               /* 0x3B0 */

/* Work area of the Energy Rain scene. The field names are guessed from their use. */
typedef struct {
    P8PObj particles[11];       /* 0x0000 */
    P8Mtx casterMatrix;         /* 0x0D10: the last row is the position */
    u8 padD50[0x200];
    P8Vec casterRotation;       /* 0x0F50 */
    P8Vec casterPosition;       /* 0x0F60 */
    P8Vec origin;               /* 0x0F70: where the caster stands before the scene */
    P8Vec approachEnd;          /* 0x0F80 */
    P8Vec vaultEnd;             /* 0x0F90: on the target */
    P8Vec backflipEnd;          /* 0x0FA0 */
    P8Vec returnRotation;     /* 0x0FB0 */
    P8Vec targetCenter;        /* 0x0FC0: of the targets, on the ground */
    P8Vec vaultStep;            /* 0x0FD0: way per frame */
    u8 padFE0[0x10];
    ColorTrack chargeFlash;     /* 0x0FF0 */
    ColorTrack explosionFlash;  /* 0x1090 */
    ParticleShake shake;        /* 0x1130 */
    P8Fade fades[3];            /* 0x1160: charge, beams, explosion */
    EnergyRainBeam beams[16];   /* 0x1220 */
    EnergyRainTarget targets[8]; /* 0x4D20 */
    P8SoundSequence chargeSound; /* 0x5420 */
    u8 pad5454[0xC];
    P8SoundSequence explosionSound; /* 0x5460 */
    u8 pad5494[0xC];
    float yaw;                  /* 0x54A0: from the caster to the closest target */
    int target;                 /* 0x54A4: the closest one */
    int approachFrames;         /* 0x54A8: frames left of each movement and their number at the start */
    int approachDuration;       /* 0x54AC */
    int vaultFrames;            /* 0x54B0 */
    int backflipFrames;         /* 0x54B4 */
    int backflipDuration;       /* 0x54B8 */
    int afterimage;             /* 0x54BC: -1 = none */
    int damageLimit;            /* 0x54C0 */
    int lowBackflipScene;       /* 0x54C4: index in g_low_backflip_scenes, -1 = none */
    int finished;               /* 0x54C8 */
} EnergyRainWork;


extern EnergyRainWork *g_scene_work;
extern P8PppMgr g_particle_mgr;
extern P8Targets g_targets;

/* The particles of the effect, named after the functions that start them. The numbers differ from
 * those under water (09493). */
enum EnergyRainParticle {
    ENERGY_RAIN_PARTICLE_BEAM_HIT = 1,
    ENERGY_RAIN_PARTICLE_EXPLOSION = 3,        /* MsGetDamageLimit is not 0 */
    ENERGY_RAIN_PARTICLE_CHARGE_ORB = 4,       /* at the tip of the sword */
    ENERGY_RAIN_PARTICLE_VAULT_HIT = 6,        /* the caster kicks off from the target */
    ENERGY_RAIN_PARTICLE_DASH = 7,
    ENERGY_RAIN_PARTICLE_EXPLOSION_MISS = 10
};

#endif
