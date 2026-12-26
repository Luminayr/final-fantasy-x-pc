/* 09474, Yojimbo is summoned: starts the petals and the mist at once and three petals with lights after 80 frames, all about
 * 3000 units above the scene. The first three parts of the last particle give off light. */
#include "vector_ops.h"
#include "yojimbo_scene.h"

extern void yojimbo_summon_emit_point_light(struct ScriptWork *, void *);

void yojimbo_summon_petals_lights_start(void)
{
    YojimboWork *work = g_scene;
    P8PObj *particle;
    int i;

    particle = &work->particles[1];
    particle_mgr_start(&g_particle_mgr, particle, YOJIMBO_PARTICLE_PETALS, 0.01f, 0, 0, 0);
    copy_vec(particle->trans.f, work->origin.f);
    particle->rot.v.y = work->yaw;
    particle->trans.v.y -= 3000.0f;
    particle = &work->particles[0];
    particle_mgr_start(&g_particle_mgr, particle, YOJIMBO_PARTICLE_MIST, 0.02f, 0, 0, 0);
    copy_vec(particle->trans.f, work->origin.f);
    particle->rot.v.y = work->yaw;
    particle->trans.v.y -= 3000.0f;
    particle = &work->particles[7];
    particle_mgr_start(&g_particle_mgr, particle, YOJIMBO_PARTICLE_LIGHTS, 0.005f, 80, 0, 0);
    copy_vec(particle->trans.f, work->origin.f);
    particle->trans.v.y += 10.0f;
    particle->rot.v.y = work->yaw;
    particle->trans.v.y -= 3000.0f;
    for (i = 4; i >= 0; i--) {
        work->lightCallbacks[i] = 0;
    }
    work->lightCallbacks[2] = yojimbo_summon_emit_point_light;
    work->lightCallbacks[1] = yojimbo_summon_emit_point_light;
    work->lightCallbacks[0] = yojimbo_summon_emit_point_light;
    particle->partCallbacks = work->lightCallbacks;
}
