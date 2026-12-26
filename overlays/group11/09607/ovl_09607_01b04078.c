#include "model_particle_scene.h"
#include "p8_api.h"

extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9607 *g_scene_work;

void dark_hellfire_slab_emitter_stop(void)
{
    ParticleScene9607 *scene = g_scene_work;

    if (scene->updateTask != 0) {
        effect_task_free(scene->updateTask);
        scene->updateTask = 0;
    }
    particle_mgr_free(g_particle_mgr, &scene->groundHighModel);
    particle_mgr_free(g_particle_mgr, &scene->model);
}
