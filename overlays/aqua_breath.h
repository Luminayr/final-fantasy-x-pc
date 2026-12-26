#ifndef FFX_AQUA_BREATH_H
#define FFX_AQUA_BREATH_H

/* Common part of the water breath in 09428, 09465 and 09579: rings of water fly from the mouth of the caster and sweep
 * over the arc in which the targets stand. */
#include "rcef_overlay.h"
#include "vu0.h"

extern float g_sweep_angles[3];     /* the middle, then the two ends of the arc */
extern float g_breath_distance;     /* to 20 behind the target farthest away */
extern float g_breath_height_delta;
extern float g_breath_alpha;
extern int g_breath_frame;
extern int g_breath_travel_frames;
extern int g_cast_done;
extern int g_target_count;
extern float g_target_ground_pos[16][4];
extern int g_target_hit_flags[16];

extern float rcefLerp(int mode, float start, float end, float t);
extern float rcAngleDiff(float a, float b);
extern float rcefTargetGetAngle(int index);
extern float rcefTargetGetDist(int index);
extern float rcefTargetGetHeight(int index);
extern float rcefTargetGetOriginAngle(void);
extern void rcefGetChrElemPos(int chr_id, int elem, float *offset, float *pos);
extern void rcefGetChrPosOptY0(int chr_id, int point, float *pos);

extern void aqua_breath_ready_seq(W3Task *task);
void aqua_breath_target_hit_wait_seq(W3Task *task);
void aqua_breath_sustain_m179_60f_seq(W3Task *task);
void aqua_breath_sustain_m193_90f_seq(W3Task *task);
void aqua_breath_task_end_seq(W3Task *task);
void aqua_breath_finish_seq(W3Task *task);
extern void aqua_breath_ring_particle_spawn(RcefObj *obj, float angle, int index, int count);
extern void rcef_spark_trail_parent_task(RcefObj *obj);
extern void rcef_spark_trail_parent_task_thunk(W3Task *task);
extern void rcef_kick_par_fade_in_task(RcefObj *obj);

/* The particles of the effect, named after the functions that start them. */
enum AquaBreathParticle {
    AQUA_BREATH_PARTICLE_SPLASH = 0,      /* at a target */
    AQUA_BREATH_PARTICLE_MOUTH_MIST = 2,
    AQUA_BREATH_PARTICLE_WAVE = 3         /* 09579 only */
};

enum {
    AQUA_BREATH_SE_BREATH = 0,
    AQUA_BREATH_SE_SPLASH = 1
};

#endif
