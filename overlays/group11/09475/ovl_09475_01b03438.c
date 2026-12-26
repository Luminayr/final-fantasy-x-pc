#include "triangle_scene.h"
#include "vector_ops.h"
#include "p8_math.h"
#include "externs.h"
#include "p8_api.h"

void kozuka_throw_particles_start(void) {
    float offset[4];
    TriangleScene *work = g_scene;
    P8PObj *trail = &work->actors[1];
    float angle;

    particle_mgr_start(&g_particle_mgr, trail, KOZUKA_PARTICLE_HAND, 0.01f, 0, 0, 0);
    trail->rot.f[1] = work->yaw;
    offset[0] = -30.0f;
    offset[1] = 0.0f;
    offset[2] = 0.0f;
    offset[3] = 1.0f;
    effect_target_get_bone_pos(-1, 0x73, offset, trail->trans.f);

    particle_mgr_start(&g_particle_mgr, &work->actors[0], KOZUKA_PARTICLE_THROW, 0.05f, 0, 0, 0);
    angle = wrapped_angle(work->yaw - HALF_PI);
    work->actors[0].rot.f[1] = angle;
    copy_vec(work->actors[0].trans.f, work->origin);
    work->actors[0].trans.f[1] -= 20.0f;
    work->actors[0].offset.f[0] = -20.0f;
}

void kozuka_embedded_knives_stop(void) {
    TriangleScene *work = g_scene;

    if (work->triangleTask != 0) {
        effect_task_free(work->triangleTask);
        work->triangleTask = 0;
    }
}
