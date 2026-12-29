#ifndef FFX_09194_ENERGY_RAY_H
#define FFX_09194_ENERGY_RAY_H

#include "energy_ray_beam.h"
#include "shared/ego/transform_node_init.h"
#include "shared/ego/math/look_ang.h"

/* EgoChrMat uses character scale in thousandths. Its visit message
 * carries the same two bytes as the other short node visits. */
typedef struct {
    EgoStdMat *node;
    u8 done;
    u8 mark;
} EgoChrMatVisit;

/* EgoCamera.flags */
enum {
    EGO_CAMERA_TARGET = 1,        /* the task sets the eye; look at `target` or `fixedTarget`, not at `transform` */
    EGO_CAMERA_FIXED_TARGET = 2   /* at `fixedTarget` */
};

/* g_camera at 01B00D10 ends where g_caster_ground_pos begins (01B00F80). */
typedef struct {
    EgoVec eye;
    EgoStdMat transform;          /* 0x030 */
    EgoVec position;              /* 0x180 */
    EgoVec scale;                 /* 0x1B0 */
    EgoIVec rotation;             /* 0x1E0 */
    EgoVec offset;                /* 0x210 of the eye in the space of `transform` */
    EgoVec *target;               /* 0x240 */
    u8 pad244[0x0C];
    EgoFloat4 fixedTarget;        /* 0x250 */
    int id;                       /* 0x260 of the battle camera */
    u8 flags;
} EgoCamera;

typedef struct {
    EgoCamera *obj;
    EgoNode *parent;
} EgoCameraInit;


/* The constructor treats the ring buffer base as a byte-addressed uptr
 * (used with stride arithmetic by TrailRing) and takes typed transform pointers.
 * The update and draw callbacks view this same layout through TrailAttachment. */
typedef struct {
    EgoNode node;
    uptr buf;
    s16 max;
    u16 stride, head, count, tail;
    u8 pad2A[6];
    float samples[10][4];
    float direction[4];
    EgoStdMat *root;
    EgoStdMat *tip;
    float elapsedSquared;
    float elapsed;
    u16 sampleCount, recording;
    EgoChr *character;
    u32 mode;
    s32 hit;
    MdcHdr *collision;
} EgoLzrMv;

/* This scene and the shared beam constructor use the two-matrix variant. */
typedef EnergyRayLongBeam EnergyRayBeam;

typedef struct EnergyRayScene {
    EgoTask task;
    float time;
    u8 state;
    u8 pad1D[3];
    EgoLookAng casterLook;      /* turns the caster towards the targets */
    EgoLookAng chargeLook;      /* turns `chargeRotation` */
    EgoVec chargeScale;         /* the particles at the beam origin */
    EgoIVec chargeRotation;
    EgoStdMat chargeTransform;
    EgoNdPart chargeParticle;
    EgoVec takeoffScale;        /* the particles on the ground below the caster */
    EgoStdMat takeoffTransform;
    EgoNdPart takeoffParticle;
    EgoFloat4 velocity;
    EnergyRayBeam beam;
} EnergyRayScene;


void energy_ray_scene_start(EnergyRayScene *);
void energy_ray_scene_task(EgoTaskCall *);
void energy_ray_camera_task(EgoTaskCall *);

#endif
