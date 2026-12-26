#ifndef FFX_09629_DRAWS_SWORD_TASKS_H
#define FFX_09629_DRAWS_SWORD_TASKS_H

#include "../../ego_init.h"
#include "../../sprite_animation.h"

/* The small tasks that draws_sword_scene_task starts */

/* The trail that the tip of the blade leaves */
#define TRAIL_SPRITES 96

/* Steps of the trail. */
enum TrailStep {
    TRAIL_SET_DELAY = 0,
    TRAIL_WAITS = 1,
    TRAIL_RUNS = 10,
    TRAIL_END = 10000,          /* set by the scene */
    TRAIL_FINISHED = 20000
};

typedef struct TrailWork {
    EgoFloat4 previous;         /* 0x000 place of the tip in the last frame */
    EgoFloat4 position[TRAIL_SPRITES];  /* 0x010 */
    EgoFloat4 velocity[TRAIL_SPRITES];  /* 0x610 w = size of the sprite */
    u16 angle[TRAIL_SPRITES];           /* 0xC10 0x10000 = full turn */
    SpriteFrameCursor frames[TRAIL_SPRITES]; /* 0xCD0 */
    ShapeAnimation *animation;  /* 0xE50 */
    EgoTask task;               /* 0xE54 */
    u32 state;                  /* 0xE6C */
    s32 timer;                  /* 0xE70 */
    s32 count;                  /* 0xE74 sprites in use */
    EgoChr *caster;             /* 0xE78 */
} TrailWork;

/* Steps of FpEnableWork and AuraFpWork. */
enum FpStep {
    FP_SET_DELAY = 0,
    FP_WAITS = 1,
    FP_ENABLE = 10,
    FP_FINISHED = 20000
};

/* Turns on the first field particle of a pair at the start and the second one 119 frames later */
typedef struct FpEnableWork {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1C[0x18];
    s32 timer;                  /* 0x34 */
    u8 pad38[4];
    s32 index;                  /* 0x3C in g_fp_id_pairs */
    u8 pad40[4];
} FpEnableWork;

/* The field particles of the aura and their sound */
typedef struct AuraFpWork {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1C[0x18];
    s32 timer;                  /* 0x34 */
    u8 pad38[4];
    EgoSe se;                   /* 0x3C */
} AuraFpWork;

typedef struct FpIdPair {
    u16 first, pad02;
    u16 second, pad06;          /* 0x04 */
} FpIdPair;

extern FpIdPair g_fp_id_pairs[8];

extern void draws_sword_blade_trail_task(EgoTaskCall *);
extern void draws_sword_blade_trail_start(TrailWork *trail, EgoChr *caster);
extern void draws_sword_fp_enable_task(EgoTaskCall *);
extern void draws_sword_fp_enable_start(FpEnableWork *work, int index);
extern void draws_sword_aura_fp_task(EgoTaskCall *);
extern void draws_sword_aura_fp_start(AuraFpWork *work);

#endif
