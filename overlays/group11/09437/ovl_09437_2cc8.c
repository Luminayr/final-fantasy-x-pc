#include "common.h"
#include "p8_math.h"

#include "scene.h"

extern void blitz_ace_track_ball_opt6_once(P8PObj *);

void blitz_ace_kick_flash_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *particle = &work->particles[5];

    particle_mgr_start(&g_particle_mgr, particle, BLITZ_ACE_PARTICLE_KICK_FLASH, 0.00700000022f, 13, 0, 0);
    particle->rot.f[0] = PI / 4.0f;
    particle->on_tick = blitz_ace_track_ball_opt6_once;
    particle->rot.f[1] = work->yaw;
}
