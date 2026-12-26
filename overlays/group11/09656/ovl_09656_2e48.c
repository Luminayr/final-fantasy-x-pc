/* Effect 09656 (Hellfire, underwater): the end of the piece of ground that was torn out, with its particles; and the
 * start of the flame above the ground at the targets. */
#include "model_particle_scene.h"
#include "vector_ops.h"
#include "p8_api.h"

extern P8PppMgr g_particle_mgr;
extern ParticleScene9607 *g_scene_work;

void dark_hellfire_slab_emitter_stop(void)
{
    ParticleScene9607 *scene = g_scene_work;

    if (scene->updateTask != 0) {
        effect_task_free(scene->updateTask);
        scene->updateTask = 0;
    }
    particle_mgr_free(&g_particle_mgr, &scene->groundHighModel);
    particle_mgr_free(&g_particle_mgr, &scene->model);
}

void dark_hellfire_short_ground_flame_start(void)
{
    ParticleScene9607 *scene = g_scene_work;
    ParticleModel *model = &scene->groundHighModel;

    particle_mgr_start(&g_particle_mgr, model, 5, 0.15f, 0, 0, 0);
    copy_vec(model->position, scene->ground);
    model->heading = scene->heading;
    model->position[1] -= 60.0f;
    copy_vec(scene->origin, model->position);
}
