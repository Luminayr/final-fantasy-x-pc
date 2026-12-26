#include "scene.h"
#include "vu0.h"

void reels_status_aura_start(void) {
    ReelsScene *work = g_scene;
    P8PObj *sub = &work->objects[16];

    particle_mgr_start(&g_particle_mgr, sub, REELS_STATUS_AURA, 0.1f, 0, 0, 0);
    MMI_COPY_VEC_A3(&sub->trans, &work->origin);
    sub->rot.v.y = work->yaw;
}
