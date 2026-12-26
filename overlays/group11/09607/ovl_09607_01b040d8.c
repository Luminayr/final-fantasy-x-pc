#include "model_particle_scene.h"

extern ParticleScene9607 *g_scene_work;

void dark_hellfire_ground_burst_hide(void)
{
    g_scene_work->groundHighModel.flags |= 1;
}

void dark_hellfire_ground_burst_show(void)
{
    g_scene_work->groundHighModel.flags &= ~1;
}
