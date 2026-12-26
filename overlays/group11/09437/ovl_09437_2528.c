#include "common.h"

#include "vector_ops.h"
#include "scene.h"

extern void blitz_ace_track_caster_opt8_once(P8PObj *);

void blitz_ace_backflip_fx_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *particle = &work->particles[9];

    particle_mgr_start(&g_particle_mgr, particle, BLITZ_ACE_PARTICLE_DUST, 0.01f, 0, 0, 0);
    copy_vec(&work->particles[9].trans, &work->approach);
    particle->rot.f[1] = work->yaw;
    particle->offset.f[2] = -23.0f;
    particle = &work->particles[8];
    particle_mgr_start(&g_particle_mgr, particle, BLITZ_ACE_PARTICLE_BACKFLIP, 0.01f, 0x22, 0, 0);
    particle->rot.f[1] = work->yaw;
    particle->on_tick = blitz_ace_track_caster_opt8_once;
}
