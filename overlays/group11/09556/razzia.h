#ifndef OVL_09556_RAZZIA_H
#define OVL_09556_RAZZIA_H

#include "effect_character.h"
#include "ego_init.h"
#include "p6_character_group.h"
#include "ffx/shape_animation.h"

/* Razzia, the overdrive of the aeon Sandy: the objects of its scene. */

/* Steps of the scene. */
enum RazziaSceneStep {
    RAZZIA_SCENE_SETUP = 0,
    RAZZIA_SCENE_START_AURAS = 10,
    RAZZIA_SCENE_WAIT_SLASH = 11,
    RAZZIA_SCENE_SLASH = 30,                /* trails, ring, arcs, hit and the last motion */
    RAZZIA_SCENE_WAIT_HIT = 31,
    RAZZIA_SCENE_WAIT_BRIGHTEN = 60,
    RAZZIA_SCENE_BRIGHTEN = 61,
    RAZZIA_SCENE_END = 10000
};

/* Steps of RazziaMotion, named after the motion that they play or wait for. The scene sets the first one of each
 * group. */
enum RazziaMotionStep {
    RAZZIA_MOTION_PLAY_B8 = 0,
    RAZZIA_MOTION_PLAY_B9 = 1,
    RAZZIA_MOTION_HOLDS_B9 = 2,
    RAZZIA_MOTION_PLAY_BA = 10000,
    RAZZIA_MOTION_PLAY_SOUND = 10001,
    RAZZIA_MOTION_WAIT_BA = 10002,
    RAZZIA_MOTION_FINISHED = 20000
};

/* Steps of the small effects: lance aura, slash ring, slash arc and target hit. */
enum RazziaEffectStep {
    RAZZIA_EFFECT_START = 0,
    RAZZIA_EFFECT_WAITS = 1,
    RAZZIA_EFFECT_RUNS = 2,
    RAZZIA_EFFECT_FADES = 3,                /* only the aura fades; the arc passes on at once */
    RAZZIA_EFFECT_END = 10000,
    RAZZIA_EFFECT_FINISHED = 20000
};

/* Steps of RazziaLanceTrail. */
enum RazziaTrailStep {
    RAZZIA_TRAIL_WAITS = 0,
    RAZZIA_TRAIL_RUNS = 1,                  /* fades after 19 frames */
    RAZZIA_TRAIL_END = 0x1000,
    RAZZIA_TRAIL_FINISHED = 0x2000
};

/* Matrix that spans two moving points, see EgoMovMat_init. */
typedef struct RazziaSpan {
    EgoStdMat base;             /* 0x000 */
    float blend;                /* 0x150 */
    int horizontal;             /* 0x154 */
    EgoVec *end;                /* 0x158 */
    u8 pad15C[4];
} RazziaSpan;

typedef struct RazziaSpanInit {
    RazziaSpan *span;
    EgoNode *parent;
    EgoVec *start;
    EgoVec *width;
    EgoVec *end;
    int horizontal;
} RazziaSpanInit;

extern void EgoMovMat_init(RazziaSpanInit *);

/* Plays the motions of Sandy. */
typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    int timer;
    EgoChr *character;          /* 0x20 */
    u8 pad24[0x0C];
    EgoVec position;            /* 0x30 */
    EgoSe sound;                /* 0x60 */
} RazziaMotion;

/* Glow around one end of the lance. */
typedef struct {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int timer;
    int delay;                  /* 0x020 */
    u8 pad24[0x0C];
    EgoStdMat transform;        /* 0x030 */
    EgoVec position;            /* 0x180 */
    EgoVec scale;               /* 0x1B0 */
    EgoIVec rotation;           /* 0x1E0 */
    EgoNdPart particle;         /* 0x210 */
} RazziaLanceAura;

/* Sprites along the way of one end of the lance. */
typedef struct {
    EgoTask task;
    u32 state;                  /* 0x018 */
    u32 ticks;
    int timer;                  /* 0x020 */
    int samples;
    float opacity;
    ShapeAnimation *animation;  /* 0x02C */
    EgoStdMat *source;          /* 0x030 */
    u8 pad34[0x0C];
    EgoFloat4 history[16];      /* 0x040 */
    EgoVec position;            /* 0x140 */
    EgoVec scale;               /* 0x170 */
    EgoIVec rotation;           /* 0x1A0 */
    EgoStdMat transform;        /* 0x1D0 */
} RazziaLanceTrail;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int timer;
    EgoStdMat transform;        /* 0x020 */
    EgoVec position;            /* 0x170 */
    EgoVec scale;               /* 0x1A0 */
    EgoIVec rotation;           /* 0x1D0 */
    EgoNdPart particle;         /* 0x200 */
} RazziaSlashRing;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int targetFlying;           /* 0x01C */
    int timer;                  /* 0x020 */
    int delay;                  /* 0x024 */
    float height;               /* 0x028 from Sandy up to the target */
    u8 pad2C[4];
    RazziaSpan span;            /* 0x030 */
    RazziaSpan groundSpan;      /* 0x190 */
    EgoVec start;               /* 0x2F0 */
    EgoVec width;               /* 0x320 */
    EgoVec groundStart;         /* 0x350 */
    EgoNdPart arc;              /* 0x380 */
    EgoNdPart groundArc;        /* 0x480 */
} RazziaSlashArc;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int targetFlying;           /* 0x01C */
    int timer;                  /* 0x020 */
    u8 pad24[0x0C];
    EgoStdMat transform;        /* 0x030 */
    EgoStdMat groundTransform;  /* 0x180 */
    EgoVec position;            /* 0x2D0 */
    EgoVec scale;               /* 0x300 */
    EgoVec groundPosition;      /* 0x330 */
    EgoVec groundScale;         /* 0x360 */
    EgoIVec rotation;           /* 0x390 */
    EgoNdPart hit;              /* 0x3C0 */
    EgoNdPart groundHit;        /* 0x4C0 */
    EgoSe sound;                /* 0x5C0 */
} RazziaTargetHit;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x0018 */
    u8 pad1C[4];
    EgoFloat4 toTarget;         /* 0x0020 from Sandy to a point in front of the target; nothing reads it */
    u8 pad30[0x10];
    EgoFloat4 startPosition;    /* 0x0040 */
    int frame;                  /* 0x0050 */
    int timer;                  /* 0x0054 */
    u8 pad58[8];
    EgoTgts targets;            /* 0x0060 */
    EgoChr sandy;               /* 0x05A0 */
    EgoVec sandyPosition;       /* 0x0640 */
    EgoVec sandyScale;          /* 0x0670 */
    EgoVec targetPosition;      /* 0x06A0 */
    EgoVec targetScale;         /* 0x06D0 */
    EgoIVec rotation;           /* 0x0700 */
    EgoStdMat sandyTransform;   /* 0x0730 */
    EgoStdMat targetTransform;  /* 0x0880 */
    EgoBoneMat lanceEnds[2];    /* 0x09D0 */
    EgoSe sound;                /* 0x0C90 */
    RazziaMotion motion;        /* 0x0CD0 */
    RazziaLanceAura auras[2];   /* 0x0D70 */
    RazziaLanceTrail trails[2]; /* 0x1390 */
    RazziaSlashRing ring;       /* 0x19D0 */
    RazziaSlashArc arcs[2];     /* 0x1CD0 */
    RazziaTargetHit hit;        /* 0x27D0 */
} RazziaScene;

extern void razzia_sandy_anim_start(RazziaMotion *, EgoChr *);
extern void razzia_lance_aura_start(RazziaLanceAura *, EgoStdMat *parent, int end);
extern void razzia_lance_trail_start(RazziaLanceTrail *, EgoStdMat *source, int end);
extern void razzia_slash_ring_start(RazziaSlashRing *, EgoStdMat *parent);
extern void razzia_slash_arc_start(RazziaSlashArc *, EgoStdMat *from, EgoVec *end, int side, int targetFlying);
extern void razzia_target_hit_start(RazziaTargetHit *, EgoChr *target, EgoChr *sandy, int targetFlying);


/* The particles of the effect, named after the functions that start them. */
enum RazziaParticle {
    RAZZIA_PARTICLE_LANCE_AURA = 0,  /* at both ends of the lance */
    RAZZIA_PARTICLE_HIT = 1,         /* the target stands on the ground */
    RAZZIA_PARTICLE_HIT_FLYING = 2,
    RAZZIA_PARTICLE_ARC = 3,         /* the target stands on the ground */
    RAZZIA_PARTICLE_ARC_FLYING = 4,
    RAZZIA_PARTICLE_RING = 5,
    RAZZIA_PARTICLE_GROUND_ARC = 6,  /* below ARC_FLYING */
    RAZZIA_PARTICLE_GROUND_HIT = 7   /* below HIT_FLYING */
};

enum {
    RAZZIA_SE_START = 0,
    RAZZIA_SE_HIT = 1,
    RAZZIA_SE_MOTION = 2   /* at the caster, 64 frames after the last motion has begun */
};

/* Sprites in OEF2_TABLE_DATA. */
enum {
    RAZZIA_SPRITE_LANCE_TRAIL = 0
};

#endif /* OVL_09556_RAZZIA_H */
