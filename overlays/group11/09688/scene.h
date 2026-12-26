#ifndef OVL_09688_SCENE_H
#define OVL_09688_SCENE_H

#include "color_track.h"
#include "p8_types.h"
#include "effect_script.h"
#include "trail_flight.h"
#include "p8_api.h"

typedef struct {
    P8PObj objects[39];
    float origin[4];
    ColorTrack flash;
    u8 pad2F00[0x80];
    TrailGroup group;     /* 0x2F80 */
    TrailVolley volley;  /* 0x5B00 */
    BounceGroup bounce;  /* 0x8420 */
    TrailBurst burst;  /* 0xD640 */
    float yaw;     /* 0xEAD0 */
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
    REELS_AUROCHS_THROW_FLASH = 2,
    REELS_AUROCHS_BALL_TRAIL = 3,
    REELS_AUROCHS_HIT = 4,
    REELS_AUROCHS_AURA = 5,
    REELS_ATTACK_AURA = 15,
    REELS_STATUS_AURA = 16,
    REELS_AUROCHS_GROUND = 16,      /* the same particle */
    REELS_AUROCHS_BALL = 32         /* at the ball in the hand */
};

/* Sprites in the particle file, named after their pictures; the numbers differ between the three effects, too. */
enum ReelsSprite {
    REELS_SPRITE_ICE_MIST = 1,       /* a white cloud, drawn faint */
    REELS_SPRITE_BUBBLE = 10,        /* rises in the water */
    REELS_SPRITE_FIRE_TRAIL = 11,    /* a flame */
    REELS_SPRITE_ICE_SHARD = 13      /* a splinter that turns and glitters */
};

#endif
