/* Summoning Bahamut: starts the trails of the model. The includer defines SCENE_TYPE, the type of the scene. */
#include "model_trail.h"
#include "vu0.h"
#include "vu0_overlay.h"

extern SCENE_TYPE *g_scene_work;
extern u8 g_particle_mgr[];
extern void *particle_mgr_start(void *, void *, int, float, int, int, void *);
extern void sceVu0UnitMatrix(void *);
extern void sceVu0RotMatrixY(void *, void *, float);
extern void sceVu0ApplyMatrix(void *, void *, void *);
extern void effect_target_make_scale_rot_mtx(int, void *, float *);
extern void effect_target_set_shade_color(int, float, float, float, int);
extern void **particle_mgr_get_shape_anim(void *, int);
extern void model_trail_init(ModelTrail *, TrailRes *);
extern void bahamut_summon_wing_trails_task(P8Task *);
extern void *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(void *);

void bahamut_summon_start_wing_trails(void)
{
    float matrix[4][4], offset[4];
    SCENE_TYPE *state = g_scene_work;
    FadeActor *effect = &state->actors[5];
    ModelTrail *trail;
    void *resource, *task;
    int i;

    particle_mgr_start(g_particle_mgr, effect, 5, 4.2f, 0, 0, 0);
    MMI_COPY_VEC_A3(effect->position, state->origin);
    effect->rotation[1] = state->set.yaw;
    sceVu0UnitMatrix(matrix);
    sceVu0RotMatrixY(matrix, matrix, state->set.yaw);
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 3700.0f;
    offset[3] = 1.0f;
    sceVu0ApplyMatrix(offset, matrix, offset);
    effect->position[0] += offset[0];
    effect->position[2] += offset[2];
    state->target[1] = offset[0] / 110.0f;
    state->target[3] = offset[2] / 110.0f;
    {
        float *pitch = &state->angles[0];
        float *roll;
        float angle = state->angles[0] + -1.5707964f;
        if (angle > 3.1415927f)
            angle -= 6.2831855f;
        else if (angle < -3.1415927f)
            angle += 6.2831855f;
        *pitch = angle;
        angle = state->angles[2] + 3.1415927f;
        roll = &state->angles[2];
        if (angle > 3.1415927f)
            angle -= 6.2831855f;
        else if (angle < -3.1415927f)
            angle += 6.2831855f;
        *roll = angle;
        effect_target_make_scale_rot_mtx(-1, state->model, pitch);
    }
    state->velocity[1] = 0.0f;
    offset[0] = 50.0f;
    offset[1] = 0.0f;
    offset[2] = -1200.0f;
    offset[3] = 1.0f;
    sceVu0ApplyMatrix(state->velocity, matrix, offset);
    VU0_ADD_XYZ_SRC_FIRST(state->position, state->origin, state->velocity);
    state->target[0] = state->position[0];
    state->target[2] = state->position[2];
    offset[0] = 10.0f;
    offset[1] = 0.0f;
    offset[2] = 0.0f;
    offset[3] = 1.0f;
    sceVu0ApplyMatrix(offset, matrix, offset);
    state->target[0] += offset[0];
    state->target[2] += offset[2];
    state->velocity[0] /= 100.0f;
    state->velocity[2] /= 100.0f;
    effect_target_set_shade_color(-1, 0.5f, 0.5f, 0.5f, 1);
    resource = *particle_mgr_get_shape_anim(g_particle_mgr, 8);
    trail = state->set.trails;
    for (i = 0; i < 4; i++) {
        model_trail_init(trail, resource);
        trail->steps = 150;
        trail->spacing = 4.0f;
        trail->startColor.rgba[3] = 24;
        trail++;
    }
    state->set.enabled = 1;
    if (state->set.updateTask == 0) {
        task = effect_task_alloc(bahamut_summon_wing_trails_task);
        effect_task_enqueue(task);
        state->set.updateTask = task;
    }
}
