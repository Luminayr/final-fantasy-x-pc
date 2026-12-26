#include "particle_draw_setup.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern ParticleScene9607 *g_scene_work;

#include "shared/hellfire_camera_init.inc.c"

void hellfire_draw_state_init(void)
{
    InitParticleDraw(&g_scene_work->draw);
}

#include "shared/dark_hellfire_draw_mesh_mtx.inc.c"
