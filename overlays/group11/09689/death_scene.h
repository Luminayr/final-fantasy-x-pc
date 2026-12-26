#ifndef OVL_09689_DEATH_SCENE_H
#define OVL_09689_DEATH_SCENE_H

#include "color_transition.h"
#include "effect_character.h"
#include "ego_init.h"
#include "sprite_animation.h"

/* The parts of the boss death scene. Every part contains the task that updates it. */

/* A task that has unlinked itself, and a burst whose slot is free. */
enum { DEATH_FINISHED = 20000 };

/* Steps of the scene, in the order in which they run. */
enum DeathSceneStep {
    DEATH_SCENE_SETUP = 0,
    DEATH_SCENE_WAIT = 20,
    DEATH_SCENE_START_BLAST = 10,           /* ends the bursts and the motion of the boss */
    DEATH_SCENE_FADE_OUT = 11,
    DEATH_SCENE_STOP_BLAST = 12,
    DEATH_SCENE_END = 10000
};

/* Steps of DeathCluster and DeathSubpart; both shake all the time. */
enum DeathFallStep {
    DEATH_FALL_SET_DELAY = 0,
    DEATH_FALL_WAITS = 1,
    DEATH_FALL_START = 20,
    DEATH_FALL_START_FADE = 21,
    DEATH_FALL_FADES = 22,
    DEATH_FALL_END = 10000
};

/* Steps of DeathBurstSpawner. */
enum DeathSpawnerStep {
    DEATH_SPAWNER_START = 0,
    DEATH_SPAWNER_RUNS = 10,
    DEATH_SPAWNER_END = 10000               /* set by the scene */
};

/* Steps of DeathMotion. */
enum DeathMotionStep {
    DEATH_MOTION_PLAY_4B = 0,               /* when motion 4A has ended */
    DEATH_MOTION_HOLDS_4B = 1,
    DEATH_MOTION_END = 10000                /* set by the scene */
};

/* Steps of DeathSprites. */
enum DeathSpritesStep {
    DEATH_SPRITES_SET_DELAY = 0,
    DEATH_SPRITES_WAITS = 1,
    DEATH_SPRITES_SPAWN = 10,               /* one sprite each frame, then draws */
    DEATH_SPRITES_DRAW = 11,                /* only draws; no task selects it */
    DEATH_SPRITES_END = 10000               /* when they have faded out */
};

/* Steps of DeathBurst. */
enum DeathBurstStep {
    DEATH_BURST_RUNS = 0                    /* until its particle has ended */
};

/* Sprites that fly from one body part. */
#define DEATH_SPRITES 96

typedef struct DeathSprites {
    EgoFloat4 previous;                     /* 0x000 not used here */
    EgoFloat4 position[DEATH_SPRITES];      /* 0x010 */
    EgoFloat4 velocity[DEATH_SPRITES];      /* 0x610 w = size of the sprite */
    s16 angle[DEATH_SPRITES];               /* 0xC10 stored, not used here */
    SpriteFrameCursor frames[DEATH_SPRITES]; /* 0xCD0 */
    ShapeAnimation *animation;              /* 0xE50 */
    EgoTask task;                           /* 0xE54 */
    u32 state;                              /* 0xE6C */
    s32 timer;                              /* 0xE70 */
    s32 count;                              /* 0xE74 spawned so far; the oldest sprites are replaced */
    s32 alpha;                              /* 0xE78 */
    s32 fading;                             /* 0xE7C */
    EgoChr *source;                         /* 0xE80 */
} DeathSprites;

/* One body part that shakes and falls. */
typedef struct {
    EgoTask task;
    u32 state;
    int timer;
    float fallSpeed, fallAcceleration;
    float originX, originZ;     /* the position shakes around this point */
    EgoVec position;            /* 0x30 */
    EgoVec scale;               /* 0x60 */
    u8 pad90[0x30];
    EgoStdMat transform;        /* 0xC0 */
    DeathSprites sprites;       /* 0x210 */
    EgoChr *source;               /* 0x10A0 */
    u8 pad10A4[0x0C];
} DeathSubpart;

/* The four parts together: the point between them, which shakes, falls and turns, and moves them with it. */
typedef struct {
    EgoTask task;
    u32 state;
    int timer;
    float fallSpeed, fallAcceleration;
    float originX, originZ;
    EgoVec position;            /* 0x30 */
    EgoIVec rotation;           /* 0x60 */
    EgoStdMat transform;        /* 0x90 */
    DeathSprites sprites;       /* 0x1E0 */
    EgoChr *source;               /* 0x1070 */
    u8 pad1074[0x0C];
    DeathSubpart parts[4];      /* 0x1080 */
} DeathCluster;

/* One explosion at a point near the boss. */
typedef struct {
    EgoTask task;
    u32 state;
    int timer;
    EgoStdMat transform;        /* 0x20 */
    EgoVec position;            /* 0x170 */
    EgoVec scale;               /* 0x1A0 */
    EgoNdPart particle;         /* 0x1D0 */
} DeathBurst;

typedef struct {
    float position[4];
    EgoTask task;
    u32 state;
    int timer, count;
    EgoChr *source;
    u8 pad38[8];
    DeathBurst bursts[2];       /* 0x40 */
} DeathBurstSpawner;

/* Plays the last two motions of the boss, 4A and 4B. */
typedef struct {
    EgoTask task;
    u32 state;
    int timer;
    EgoChr *character;
    u8 pad24[0x0C];
} DeathMotion;

typedef struct {
    EgoTask task;
    u32 state;
    int timer;
    DeathBurstSpawner spawner;  /* 0x20 */
    DeathMotion motion;         /* 0x600 */
    DeathCluster cluster;       /* 0x630 */
    EgoChr characters[5];       /* 0x5970 the body and its four parts */
    u8 pad5C90[0xF0];
    EgoVec blastPosition;       /* 0x5D80 */
    EgoVec blastScale;          /* 0x5DB0 */
    u8 pad5DE0[0x3F0];
    EgoStdMat blastTransform;   /* 0x61D0 */
    u8 pad6320[0x100];
    EgoNdPart blast;            /* 0x6420 */
    u8 pad6520[0x150];
    ColorTransition flash;      /* 0x6670 */
    EgoSe sound;                /* 0x66D0 */
} DeathScene;


#endif
