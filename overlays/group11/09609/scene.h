#ifndef OVL_09609_SCENE_H
#define OVL_09609_SCENE_H

#include "trail_flight.h"
#include "effect_script.h"
#include "p8_api.h"

/* Like TrailScene through yaw, followed by a script queue in this variant. */
typedef struct {
    P8PObj objects[40];
    P8Vec origin;             /* 0x2F80 */
    ColorTrack flash;         /* 0x2F90 */
    u8 pad3030[0x80];
    TrailGroup group;         /* 0x30B0 */
    TrailVolley volley;       /* 0x5C30 */
    BounceGroup bounce;       /* 0x8550 */
    TrailBurst burst;         /* 0xD770 */
    float yaw;                /* 0xEC00 */
    FlightSlot slots[4];
    FlightSlot *current;
    s32 count, next, state, done;
} ReelsScene;

extern ReelsScene *g_scene;
extern P8PppMgr g_particle_mgr;

/* The particles that the reels start by number (names by role). The others come from
 * tables by element, status or weapon. The effects 09490, 09609 and 09688 number their particles
 * differently: the same name can have another number there. */
enum ReelsParticle {
    REELS_AUROCHS_HIT = 4,
    REELS_AUROCHS_AURA = 5,
    REELS_ICE_CHARGE = 10,          /* in addition, for ice (element 2) */
    REELS_ATTACK_AURA = 13,
    REELS_STATUS_AURA = 16,
    REELS_AUROCHS_GROUND = 16,      /* the same particle */
    REELS_AUROCHS_HIT_DAMAGE = 25,  /* of the one ball that deals the damage */
    REELS_AUROCHS_BALL = 33,        /* at the ball in the hand */
    REELS_AUROCHS_BALL_TRAIL = 39
};

/* Sprites in the particle file, named after their pictures; the numbers differ between the three effects, too. */
enum ReelsSprite {
    REELS_SPRITE_ICE_MIST = 0,       /* a white cloud, drawn faint */
    REELS_SPRITE_FIRE_TRAIL = 10     /* a flame */
};

#endif
