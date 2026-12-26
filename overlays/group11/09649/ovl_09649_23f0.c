#include "model_particle_scene.h"
#include "vu0.h"
#include "p8_api.h"

extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9649 *g_scene_work;

void hellfire_short_origin_flame_start(void)
{
    ParticleScene9649 *scene = g_scene_work;
    ParticleModel *model = &scene->originModel;

    particle_mgr_start(g_particle_mgr, model, 6, 0.180000007f, 0, 0, 0);
    MMI_COPY_VEC_A3(model->position, scene->origin);
    model->heading = scene->heading;
}
