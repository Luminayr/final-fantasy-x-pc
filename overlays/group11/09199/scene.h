#ifndef FFX_THORS_HAMMER_SCENE_H
#define FFX_THORS_HAMMER_SCENE_H

#include "target_group.h"
#include "scene_translation.h"
#include "particle_tracker.h"
#include "effect_resource_nodes.h"

/* In 09199 the hit, caster, arc and camera tasks occupy consecutive slots
 * before the scene task. The scene signals each of them through state. */
/* The same start routine initializes both actors. For the caster the
 * argument is an EgoChr. The hit task receives a TargetGroup instead. */
typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    void *subject;              /* 0x1C */
    u8 pad20[0x0C];
    int stateFrames;            /* 0x2C */
    int frames;
} IxionActor;

typedef struct {
    IxionActor actor;
    int pending;                /* one bit per target still falling */
    EgoSe sounds[8];            /* 0x38 */
} IxionHits;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    LinkedEffectNode *first;    /* 0x1C */
    LinkedEffectNode *second;
    ParticleNode *mainArc;      /* 0x24 */
    ParticleNode *extraArcs;
    ParticleTracker *tracker;   /* 0x2C */
    u8 pad30[0x0C];
    int frames;                 /* 0x3C */
    int timer;
} IxionArcs;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    float f1C, f20, f24;
    u8 pad28[0x0C];
    u32 updateCount;            /* 0x34 */
    s32 timer;
    s32 cameraAngle;
} IxionCamera;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1C[0x0C];
    s32 frames;                 /* 0x28 */
    s32 timer;
} IxionScene;

typedef struct {
    IxionHits hits;             /* 0x01B09BC8 */
    IxionActor caster;         /* 0x01B09DC0 */
    u8 pad9DF4[4];
    IxionArcs arcs;             /* 0x01B09DF8 */
    u8 pad9E3C[4];
    IxionCamera camera;         /* 0x01B09E40 */
    IxionScene scene;           /* 0x01B09E80 */
} IxionTasks;

typedef struct {
    EgoVec position;            /* 0x00 */
    TargetGroup *group;         /* 0x30 */
} EgoGrpPos;

typedef struct {
    EgoChr *chr;
    int motion;
} IxionMotion;

typedef struct {
    EgoGrpPos *obj;
    EgoNode *parent;
    TargetGroup *group;
} EgoGrpPosInit;

typedef struct {
    TargetGroup *group;
    EgoFloat4 *dst;
    void *origin;
} IxionGroupCenter;

typedef struct {
    TargetGroup *group;
    float velocity;
    float gravity;
} IxionFall;

extern IxionHits g_hits_task;
extern IxionActor g_caster_task;
extern IxionArcs g_arcs_task;
extern IxionCamera g_camera_task;
extern IxionScene g_scene_task;
extern EgoGrpPos g_target_center;
extern TargetGroup g_target_group;
extern TargetDrawable g_root_mat;

void thors_hammer_arcs_start(IxionArcs *, ParticleNode *, ParticleNode *, LinkedEffectNode *, LinkedEffectNode *, ParticleTracker *);


#endif
