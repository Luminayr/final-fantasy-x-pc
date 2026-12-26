#ifndef FFX_09441_SCENE_H
#define FFX_09441_SCENE_H

#include "p8_motion.h"
#include "p8_effects.h"
#include "particle_emit_types.h"
#include "target_track.h"
#include "p8_api.h"

/* The orbit and return callbacks reuse the same eight transform records. */
typedef struct {
    float matrix[4][4];
    float velocity[4], acceleration[4], rotation[4], position[4], scale[4];
    float angle, angularVelocity, angularAcceleration;
    float startRadius, endRadius;
    int frames, delay;
    u8 padAC[4];
} TargetMotion_09441;

typedef struct {
    P8PObj objects[5];
    P8PObj followers[8], impacts[8];
    float origin[4], center[4], moveStart[4];
    ColorTrack colors[3];
    TargetTrack tracks[8];
    P8Fade effects[2];
    u8 attachments[8][0x40];
    TargetMotion_09441 motion[8];
    P8Task *motionTask;
    float initialYaw, targetYaw;
    int turnFrames, moveFrames, characterKey, ready;
} SceneWork_09441;
typedef SceneWork_09441 SceneWork;

extern P8Motion g_caster_motion_seq;
extern SceneWork_09441 *g_scene;
extern P8PppMgr g_particle_mgr;
extern P8Targets g_targets;

void tornado_script_task(P8Task *);
void tornado_particle_task(P8Task *);
void tornado_targets_lift_task(P8Task *);
void tornado_targets_drop_task(P8Task *);
void tornado_target_track_pos(P8PObj *);
void tornado_target_hit_cb(P8PObj *);

/* The particles of the effect, named after the functions that start them. */
enum TornadoParticle {
    TORNADO_PARTICLE_VORTEX = 0,
    TORNADO_PARTICLE_BURST = 1,
    TORNADO_PARTICLE_IMPACT = 2,     /* a target comes down */
    TORNADO_PARTICLE_BURST_HIT = 3,  /* with the damage */
    TORNADO_PARTICLE_AT_TARGET = 4   /* follows a target, or stands at one that cannot jump */
};

#endif
