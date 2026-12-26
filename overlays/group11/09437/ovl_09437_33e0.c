#include "common.h"

#include "p8_math.h"
#include "scene.h"

void blitz_ace_landing_start(void) {
    BlitzAceWork *work = g_scene_work;
    P8PObj *particle;

    copy_vec(&work->casterPosition, &work->origin);
    particle = &work->particles[9];
    particle_mgr_start(&g_particle_mgr, particle, BLITZ_ACE_PARTICLE_DUST, 0.016f, 96, 0, 0);
    copy_vec(&particle->trans, &work->origin);
    particle->rot.f[1] = work->yaw;
    effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 30, 60);
}

void blitz_ace_backflip_return_start(void) {
    BlitzAceWork *work = g_scene_work;

    copy_vec(&work->pathStart, &work->casterPosition);
    work->pathStart.v.y = work->origin.v.y - 100.0f;
    wrap_angle(&work->casterRotation.v.x, PI);
    work->flipFrames = 20;
}
