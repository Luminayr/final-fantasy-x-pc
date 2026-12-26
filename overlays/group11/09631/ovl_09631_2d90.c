#include "vu0.h"
#include "externs.h"
#include "scene.h"
#include "p8_api.h"
#include "p8_math.h"

void model_trail_init(ModelTrail *trail, TrailRes *resource);
void bahamut_summon_fading_model_task(P8Task *);

void bahamut_summon_start_lit_descent(void)
{
    DarkBahamutWork *scene = g_scene_work;
    void *tex;
    ModelTrail *trail;
    FadeActor *first;
    FadeActor *second;
    float yaw;
    P8Task *task;
    int i;

    tex = *particle_mgr_get_shape_anim(&g_particle_mgr, BAHAMUT_SPRITE_TRAIL);
    trail = scene->set.trails;
    for (i = 0; i < 4; i++) {
        model_trail_init(trail, tex);
        trail->steps = 0x96;
        trail->spacing = 2.0f;
        trail->startColor.rgba[3] = 0x18;
        trail++;
    }
    scene->set.enabled = 1;
    particle_mgr_free(&g_particle_mgr, &scene->actors[1]);
    first = &scene->actors[6];
    particle_mgr_start(&g_particle_mgr, first, BAHAMUT_PARTICLE_LIT_DESCENT_0, 0.3f, 0, 0, 0);
    MMI_COPY_VEC_A3(first->position, scene->origin);
    first->position[1] += -850.0f;
    first->rotation[1] = scene->set.yaw;
    first->scale[1] *= 1.5f;
    second = &scene->actors[7];
    particle_mgr_start(&g_particle_mgr, second, BAHAMUT_PARTICLE_LIT_DESCENT_1, 0.075f, 0, 0, 0);
    MMI_COPY_VEC_A3(second->position, scene->origin);
    second->position[1] += -1070.0f;
    second->rotation[1] = scene->set.yaw;
    scene->position[1] = scene->origin[1] - 1100.0f;
    yaw = wrapped_angle(scene->set.yaw + 2.8274333f);
    scene->angles[1] = yaw;
    effect_target_make_scale_rot_mtx(-1, scene->model, scene->angles);
    INIT_TRAIL_LIGHTING(scene);
    scene->set.state = 1;
    scene->set.fadeFrames = 100;
    task = effect_task_alloc(bahamut_summon_fading_model_task);
    scene->set.drawTask = task;
    effect_task_enqueue(task);
}
