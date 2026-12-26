/* Starts the sixteen beams of Energy Rain, one function of 09436 and 09493 (under water). The includer defines
 * UPDATE_SPLINES (the task that moves the beams) and, for 09493, SPLINE_HEIGHT_JITTER: with it the beams also end at
 * random heights, up to 20 above or below the center of the targets. */
#include "vu0.h"
#include "vu0_overlay.h"
#include "vector_ops.h"
#include "p8_effects.h"

typedef float Vec[4];
typedef float Matrix[16];

extern void sceVu0UnitMatrix(float *), sceVu0RotMatrixY(float *, float *, float);
extern void sceVu0RotMatrixZ(float *, float *, float), sceVu0RotMatrixX(float *, float *, float);
extern void sceVu0ApplyMatrix(float *, float *, float *), sceVu0MulMatrix(float *, float *, float *);
#include "p8_api.h"
extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern float op_random(float), op_random_p(float);
extern int rand(void);
extern void UPDATE_SPLINES(P8Task *);

/* Scale xyz in place, preserving the homogeneous component. */
static inline void scale_xyz(float *v, float factor) {
    OVL_SCALE_XYZ_INPLACE(v, factor);
}

void energy_rain_start_beams(void) {
    Matrix identity, rotation, facing;
    Vec start, end, angles, offset, bend, rotated;
    ShapeAnimation *animation;
    EnergyRainBeam *beam;
    EnergyRainWork *work;
    float *offsetPtr, *center;
#ifdef SPLINE_HEIGHT_JITTER
    float *bendPtr;
    P8Fade *fade;
    float *anglesPtr;
#else
    float *anglesPtr;
    P8Fade *fade;
#endif
    int i;

    work = g_scene_work;
    beam = work->beams;
    sceVu0UnitMatrix(identity);
    offset[3] = 1.0f;
    bend[3] = 1.0f;
    offset[2] = -8.0f;
    offset[0] = 0.0f;
/* The jittered version first assigns y inside the loop, after the initial transform. */
#ifndef SPLINE_HEIGHT_JITTER
    offset[1] = 0.0f;
#endif
    bend[0] = 0.0f;
    bend[2] = 0.0f;
    sceVu0RotMatrixY(rotation, identity, work->returnRotation.f[1]);
    /* DEBT(FAKE): this and the pointers below only hold the address of a local; without them 9 instructions are off in
     * 09436 and 5 in 09493 */
    offsetPtr = offset;
    sceVu0ApplyMatrix(start, rotation, offsetPtr);
    VU0_ADD_XYZ(start, start, &work->casterPosition);
    center = work->targetCenter.f;
    fade = &work->fades[1];
    start[1] -= 10.0f;
    animation = *particle_mgr_get_shape_anim(&g_particle_mgr, 4);
    sceVu0UnitMatrix(facing);
    facing[10] = 0.5f;
    sceVu0RotMatrixY(facing, facing, work->returnRotation.f[1]);

    anglesPtr = angles;
#ifdef SPLINE_HEIGHT_JITTER
    bendPtr = bend;
#endif
    for (i = 0; i < 16; i++, beam++) {
#ifdef SPLINE_HEIGHT_JITTER
        offset[1] = op_random(20.0f);
#endif
        offset[2] = op_random(50.0f);
        sceVu0RotMatrixY(rotation, identity, op_random(3.1415927f));
        sceVu0MulMatrix(rotation, facing, rotation);
        sceVu0ApplyMatrix(end, rotation, offsetPtr);
        VU0_ADD_XYZ(end, end, center);
        end[3] = 1.0f;
        copy_vec(beam->points[0], start);
        copy_vec(beam->points[3], end);
        OVL_SUB_XYZ(beam->points[1], end, start);
        scale_xyz(beam->points[1], 0.1f);
        VU0_ADD_XYZ(beam->points[1], beam->points[1], start);
        vec3_dir_to_pitch_yaw(anglesPtr, start, end);
        sceVu0RotMatrixZ(rotation, identity, op_random(3.1415927f));
        sceVu0RotMatrixX(rotation, rotation, angles[0]);
        sceVu0RotMatrixY(rotation, rotation, angles[1]);
        bend[1] = op_random_p(100.0f);
#ifndef SPLINE_HEIGHT_JITTER
        sceVu0ApplyMatrix(rotated, rotation, bend);
#else
        sceVu0ApplyMatrix(rotated, rotation, bendPtr);
#endif
        VU0_ADD_XYZ(beam->points[1], beam->points[1], rotated);
        beam->points[1][3] = 1.0f;
        copy_vec(beam->points[2], beam->points[1]);

        beam->remaining = beam->duration = rand() % 6 + 20;
        animated_trail_init(&beam->trail, animation, start);
        beam->trail.endColor.rgba[0] = 64;
        beam->trail.steps = 50;
        beam->trail.spacing = 0.75f;
        beam->trail.endScale = 2.0f;
        beam->trail.startColor.rgba[0] = 32;
        beam->trail.startColor.rgba[1] = 32;
        beam->trail.startColor.rgba[2] = 128;
        beam->trail.startColor.rgba[3] = 128;
        beam->trail.endColor.rgba[1] = 0;
        beam->trail.endColor.rgba[2] = 32;
        beam->trail.endColor.rgba[3] = 0;
    }
    effect_task_enqueue(effect_task_alloc(UPDATE_SPLINES));
    effect_screen_fade_gray_start(fade, 0.5f, 0.5f, 20, 45);
    fade->end[0] = 0.6f;
}
