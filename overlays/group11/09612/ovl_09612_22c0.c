#include "particle_part_scene.h"
#include "vector_ops.h"
#include "p8_api.h"
#include "ifrit_particles.h"

extern PartScene9612 *g_scene_work;
extern struct P8PppMgr g_particle_mgr_cfg1;
extern struct P8PppMgr g_particle_mgr_cfg2;

void dark_ifrit_summon_rock_start(void) {
    PartScene9612 *scene = g_scene_work;
    P8PObj *particle = &scene->parts.objects[3];
    float yaw = scene->yaw;

    particle_mgr_start(&g_particle_mgr_cfg1, particle, IFRIT_PARTICLE_ROCK_UPPER, 0.04f, 0, 0, 0);
    copy_vec(particle->trans.f, scene->eruption);
    particle->rot.v.y = yaw;
    particle->trans.f[1] += 65.0f;

    particle = &scene->parts.objects[5];
    particle_mgr_start(&g_particle_mgr_cfg2, particle, IFRIT_PARTICLE_ROCK_LOWER, 0.04f, 0, 0, 0);
    copy_vec(particle->trans.f, scene->eruption);
    particle->rot.v.y = yaw;
    particle->trans.f[1] += 65.0f;
    scene->phase = 0.0f;
}
