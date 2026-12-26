#include "particle_step.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "ovl_globals.h"
#include "p8_api.h"
#include "externs.h"

extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_dolphin_parts[];
struct Chr;
struct Vec4;
extern struct Chr *g_monster5_chr;
extern struct Chr *g_monster6_chr;
extern int g_effect_frame;
extern char g_msg_s3_dolphin_init[];
extern char g_msg_s3_dolphin_close[];

extern void Ch_ElemGetPos(struct Chr *chr, int bone, struct Vec4 *in, struct Vec4 *out);

int ss_liki_dolphin_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_dolphin_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SS_LIKI_PARTICLE_DOLPHIN);
    part->pose.angles[0] = 0;
    part->pose.angles[1] = 0;
    part->pose.angles[2] = 0;
    part->pose.angles[3] = 1;
    part->pose.position.x = 0.0f;
    part->pose.position.y = 0.0f;
    part->pose.position.z = 0.0f;
    part->pose.position.w = 1.0f;
    part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = 0.025f;
    part->pose.scale[3] = 1.0f;
    return 1;
}

int ss_liki_dolphin_update(Slot80 *part)
{
    if (g_pppUpdatePaused == 0) {
        if (part - g_dolphin_parts == 0) {
            Ch_ElemGetPos(g_monster5_chr, 7, 0, &part->pose.position);
        } else {
            Ch_ElemGetPos(g_monster6_chr, 7, 0, &part->pose.position);
        }
    }
    pppSetMatrix(part);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(part, PARTICLE_STEP_CALLBACKS) == 0;
}

int ss_liki_dolphin_close(Slot80 *part)
{
    effect_debug_log(g_msg_s3_dolphin_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(part);
    return 1;
}
