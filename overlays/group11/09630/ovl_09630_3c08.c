#include "three_pass_mesh_state.h"
#include "vu0.h"
#include "p8_api.h"
#include "externs.h"

extern P8PppMgr g_particle_mgr;
extern MeshEffect09630 *g_scene_work;

void dark_shiva_summon_descent_start(void) {
    MeshEffect09630 *work = g_scene_work;
    P8PObj *particle = &work->objects[2];

    particle_mgr_start(&g_particle_mgr, particle, SHIVA_PARTICLE_DESCENT, 0.2f, 0, 0, 0);
    MMI_COPY_VEC_A3(particle->trans.f, work->restorePosition.f);
    *(particle->rot.f + 1) = work->heading;
    *(particle->trans.f + 1) -= 120.0f;
    MMI_COPY_VEC_A3(work->poses[0].position.f, work->restorePosition.f);
    work->poses[0].position.v.y -= 100.0f;
    effect_target_set_org_mtx(1, work->transforms[1].r);
    MMI_COPY_VEC_A3(work->poses[1].rotation.f, work->poses[0].rotation.f);
    MMI_COPY_VEC_A3(work->poses[1].position.f, work->poses[0].position.f);
    effect_target_make_scale_rot_mtx(1, work->transforms[1].r, work->poses[1].rotation.f);
    MMI_COPY_VEC_A3(work->transforms[1].r[3].f, work->poses[1].position.f);
}
