/* Effect 09441 (Tornado): the whirlwind bursts. It is replaced by two particles at the center, the second of which
 * does the damage, and the screen flashes white for 30 frames. */
#include "scene.h"
#include "vector_ops.h"
#include "p8_api.h"

void tornado_burst_impact_start(void) {
    SceneWork_09441 *work = g_scene;
    P8PObj *particle;
    ColorTrack *flash;

    particle_mgr_free(&g_particle_mgr, &work->objects[0]);

    particle = &work->objects[1];
    particle_mgr_start(&g_particle_mgr, particle, TORNADO_PARTICLE_BURST, 0.04f, 0, 0, 0);
    copy_vec(work->objects[1].trans.f, work->center);
    particle->rot.v.y = work->targetYaw;
    *(particle->trans.f + 1) -= 0.5f;

    particle = &work->objects[3];
    particle_mgr_start(&g_particle_mgr, particle, TORNADO_PARTICLE_BURST_HIT, 0.04f, 0, 0, effect_apply_damage_all);
    copy_vec(work->objects[3].trans.f, work->center);
    particle->rot.v.y = work->targetYaw;
    *(particle->trans.f + 1) -= 0.5f;

    flash = &work->colors[0];
    flash->start[2] = 0xFF;
    flash->start[1] = 0xFF;
    flash->start[0] = 0xFF;
    flash->start[3] = 0x80;
    flash->end[0] = 0xFF;
    flash->end[1] = 0xFF;
    flash->end[2] = 0xFF;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 0x1E);
}
