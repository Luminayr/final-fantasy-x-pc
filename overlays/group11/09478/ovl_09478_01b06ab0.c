#include "vu0.h"
#include "common.h"
#include "paired_scene.h"
#include "externs.h"
#include "p8_api.h"
#include "zanmato_particles.h"

extern Scene9478 *g_scene;

void zanmato_slash_wave_start(void)
{
    Scene9478 *work = g_scene;
    P8PObj *wave = &work->scene.particles.objects[0];

    particle_mgr_free(&g_particle_mgr, &work->scene.particles.objects[8]);
    particle_mgr_start(&g_particle_mgr, wave, ZANMATO_PARTICLE_SLASH_WAVE, 0.009f, 0, 0, 0);
    wave->rot.f[1] = work->scene.heading;
    MMI_COPY_VEC_A3(&wave->trans, &work->scene.origin);
    wave->offset.f[0] = 2.0f;
    wave->offset.f[2] = -11.5f;
    wave->trans.f[1] -= 0.5f;
}
