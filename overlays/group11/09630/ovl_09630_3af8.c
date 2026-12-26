#include "three_pass_mesh_state.h"
#include "vu0.h"
#include "p8_api.h"
#include "externs.h"

extern P8PppMgr g_particle_mgr;
extern MeshEffect09630 *g_scene_work;

void shiva_summon_ice_pillar_start(void) {
    MeshEffect09630 *work = g_scene_work;
    P8PObj *pillar = &work->objects[3];
    BlurTrack *blur;
    ParticleShake *shake;

    particle_mgr_start(&g_particle_mgr, pillar, SHIVA_PARTICLE_ICE_PILLAR, 0.12f, 0, 0, 0);
    MMI_COPY_VEC_A3(pillar->trans.f, work->emissionPosition.f);
    *(pillar->rot.f + 1) = work->heading;
    *(pillar->trans.f + 1) -= 1.0f;

    blur = &work->blur;
    blur->onFinish = 0;
    blur->start = 0x50;
    blur->end = 0;
    blur->delay = 0x14;
    effect_screen_blur_start(blur, 0x3C);

    shake = &work->shake;
    effect_screen_shake_start(shake, 0x28);
    shake->curve[0][0] = 1.0f;
    shake->curve[0][1] = 1.0f;
    shake->curve[0][2] = 0.0f;
    shake->curve[1][0] = 4.0f;
    shake->curve[1][1] = 4.0f;
    shake->curve[1][2] = 0.0f;
    shake->delay = 0x14;
    shake->flags |= 3;
}
