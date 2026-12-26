#include "trail_scene.h"
#include "vu0.h"

void reels_status_aura_start(void) {
    TrailScene *scene = g_scene;
    P8PObj *particle = &scene->objects[17];

    particle_mgr_start(&g_particle_mgr, particle, REELS_STATUS_AURA, 0.1f, 0, 0, 0);
    MMI_COPY_VEC_A3(&particle->trans, &scene->origin);
    particle->rot.v.y = scene->yaw;
}
