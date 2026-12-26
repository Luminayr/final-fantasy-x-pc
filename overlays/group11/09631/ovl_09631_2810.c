#include "common.h"
#include "vu0.h"
#include "externs.h"
#include "scene.h"
#include "p8_api.h"

void bahamut_summon_start_emblem_burst(void)
{
    DarkBahamutWork *scene = g_scene_work;
    FadeActor *burst = &scene->actors[4];

    particle_mgr_start(&g_particle_mgr, burst, BAHAMUT_PARTICLE_EMBLEM_BURST, 0.8f, 0, 0, 0);
    MMI_COPY_VEC_A3(burst->position, scene->origin);
    burst->rotation[1] = scene->set.yaw;
}
