#ifndef OVL_09432_EGO_SPARK_H
#define OVL_09432_EGO_SPARK_H

#include "ego_objects.h"

/* A task that has unlinked itself, and a spark whose slot is free. */
enum { EGO_SPARK_FINISHED = 20000 };

/* Bone of the character around which the sparks appear. */
enum { EGO_SPARK_BONE = 0x70 };

/* Steps of EgoSparkShower. The first three also flash the screen. */
enum EgoSparkShowerStep {
    EGO_SPARK_SHOWER_FIRST = 0,             /* four sparks at once */
    EGO_SPARK_SHOWER_SECOND = 1,
    EGO_SPARK_SHOWER_THIRD = 2,
    EGO_SPARK_SHOWER_RUNS = 10,             /* one spark after the other, without flashes */
    EGO_SPARK_SHOWER_END = 10000            /* set by the scene */
};

/* Steps of EgoRiseAndDrift, in the order in which they run. */
enum EgoDriftStep {
    EGO_DRIFT_START = 0,
    EGO_DRIFT_SINK = 20,
    EGO_DRIFT_SINKS = 21,
    EGO_DRIFT_RISE = 10,
    EGO_DRIFT_SPEEDS_UP = 11,
    EGO_DRIFT_MOVES = 12,
    EGO_DRIFT_TURN_SLOWS = 13,
    EGO_DRIFT_MOVES_STRAIGHT = 14,          /* until the scene ends it */
    EGO_DRIFT_END = 10000                   /* set by the scene */
};

/* One spark: a particle under its own matrix. */
typedef struct EgoSpark {
    EgoTask task;
    u32 state;                  /* 0x018 */
    u8 pad1C[4];
    EgoStdMat transform;        /* 0x020 */
    EgoVec position;            /* 0x170 */
    EgoVec scale;               /* 0x1A0 */
    EgoNdPart part;             /* 0x1D0 */
} EgoSpark;

/* Sparks, a flash and a sound around one bone of a character. */
typedef struct EgoSparkShower {
    EgoTask task;
    u32 state;                  /* 0x018 */
    int timer;                  /* 0x01C */
    int count;                  /* 0x020 sparks so far */
    EgoChr *chr;                /* 0x024 */
    u8 pad28[8];
    ColorTransition flash;      /* 0x030 */
    EgoSe se;                   /* 0x090 */
    u8 padC8[8];
    EgoSpark sparks[12];        /* 0x0D0 */
} EgoSparkShower;

/* Task that plays one motion of the character after the other; see ego_actor_motion_wait_task. */
typedef struct EgoActorMotion {
    EgoTask task;
    u32 state;                  /* 0x18 */
    int timer;                  /* 0x1C */
    EgoChr *chr;                /* 0x20 */
} EgoActorMotion;

/* Task that moves a transform down, then up and sideways; see ego_rise_and_drift_task. The field names are guessed from their use. */
typedef struct EgoRiseAndDrift {
    EgoTask task;
    u32 state;                  /* 0x18 */
    int timer;                  /* 0x1C */
    int spinSpeed;              /* 0x20 added to the angle every frame */
    float speed;                /* 0x24 down at first, then to the side */
    float riseSpeed;            /* 0x28 while it moves to the side */
    EgoStdMat *transform;       /* 0x2C */
} EgoRiseAndDrift;


extern EgoVec g_root_pos;       /* default position */
extern EgoIVec g_root_rot;      /* default rotation */
extern EgoStdMat g_root_mat;    /* world */
extern EgoTaskTag g_task_tag;
extern EgoNode g_scene_root;      /* parent of the transforms */
extern EgoNode g_effect_root;      /* parent of the drawn objects */
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;

void ego_spark_spawn(EgoSpark *spark, EgoFloat4 *position, float size);
void ego_rise_and_drift_start(EgoRiseAndDrift *drift, EgoStdMat *transform);

/* The particles of the effect, named after the members and states of the scene task. */
enum SparkDeathParticle {
    SPARK_DEATH_PARTICLE_SPARK = 0,
    SPARK_DEATH_PARTICLE_SMOKE = 1,
    SPARK_DEATH_PARTICLE_GLOW = 2,
    SPARK_DEATH_PARTICLE_BLAST = 3   /* with a flash */
};

enum {
    SPARK_DEATH_SE_SPARKS = 0
};

#endif
