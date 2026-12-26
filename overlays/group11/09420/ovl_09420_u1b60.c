#include "timed_effect.h"
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"

extern TtRing g_s3_tt_scene;
extern char g_msg_s3_absorb_init[];
extern char g_msg_change_PPMID_FP_PDT_UZ_BAJ01[];

struct Chr;

int geosgano_absorb_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_absorb_init, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppStartPart(part, 0x1000, PARTICLE_PART(g_particle_cfg->parts, GEOSGANO_PARTICLE_ABSORB), 1);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0x4000, 0x6000, 0);
    SetPartScale(part, 0.0684959963f);
    return 1;
}

int geosgano_absorb_update(Slot80 *part)
{
    int frame;

    Ch_ElemGetPos(g_monster_chr, 0xB, 0, &part->pose.position);
    pppSetMatrix(part);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    frame = g_s3_tt_scene.frame;
    if (frame >= 0xA8 && frame < 0xB2) {
        return 1;
    }
    if (frame == 0xB2) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppStartPart(part, 0x1000, PARTICLE_PART(g_particle_cfg->parts, GEOSGANO_PARTICLE_ABSORB_CHANGE), 1);
        SetPartScale(part, 0.1232927963f);
        effect_debug_log(g_msg_change_PPMID_FP_PDT_UZ_BAJ01);
    }
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}
