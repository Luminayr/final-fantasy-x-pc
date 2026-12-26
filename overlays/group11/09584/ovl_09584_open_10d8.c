/* Effect 09584: a model of the scene fades out within 20 frames; the map is hidden and shown again; the darkening is
 * drawn before the nine models of the scene, so that they stay visible; the start of the two "seymour" parts. */
#include "looping_particle.h"
#include "ffx/chr_shade.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"

extern Slot80 g_seymour_parts[];
extern char g_msg_s1_chrfadeout_init[];
extern char g_msg_s1_dark_init[];
extern char g_msg_s1_bghide_close[];
extern char g_msg_s1_dark_close[];
extern char g_msg_s1_seymour_init[];

void seymour_pyrefly_chr_fadeout_init(struct Chr **p)
{
    effect_debug_log(g_msg_s1_chrfadeout_init, g_effect_frame);
    Ch_SetTransparent(*p, 0.0f, 0x14);
}

int seymour_pyrefly_bghide_init(void)
{
    effect_debug_log(g_msg_s1_dark_init, g_effect_frame);
    yiRenderDisable(1);
    return 1;
}

int seymour_pyrefly_bghide_update(void)
{
    return 1;
}

int seymour_pyrefly_bghide_close(void)
{
    effect_debug_log(g_msg_s1_bghide_close, g_effect_frame);
    yiRenderEnable(1);
    return 1;
}

void seymour_pyrefly_before_ot_cb(void *arg0, void *arg1)
{
    g_pppPacketPtr = g_ppp_packet_buf;
    timed_effect_ring_update(&g_dark_tt_scene);
}

int seymour_pyrefly_dark_init(Slot80 *p)
{
    int i;

    effect_debug_log(g_msg_s1_dark_init, g_effect_frame);
    StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_DARK);
    SetPartPosition(p, 0.200000003f, -30.3999977f, 139.0f);
    SetPartAngles(p, 0, 0, 0);
    SetPartScale(p, 0.175595999f);
    for (i = 0; i < 9; i++) {
        Ch_DrawSetSituation(g_scene_chrs[i], 1);
    }
    return 1;
}

int seymour_pyrefly_dark_update(Slot80 *p)
{
    sceGsSyncPath(0, 0);
    op_zbuf_fill(0);
    pppSetMatrix(p);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    if (_pppRunPart(p, PARTICLE_STEP_CALLBACKS) != 0) {
        Ch_DrawMainSituation(1);
        return 0;
    }
    Ch_DrawMainSituation(1);
    return 1;
}

int seymour_pyrefly_dark_close(Slot80 *p)
{
    int i;

    effect_debug_log(g_msg_s1_dark_close, g_effect_frame);
    for (i = 0; i < 9; i++) {
        Ch_DrawSetSituation(g_scene_chrs[i], 0);
    }
    return FreePart(p);
}

int seymour_pyrefly_seymour_init(Slot80 *p)
{
    effect_debug_log(g_msg_s1_seymour_init, g_effect_frame);
    if (p - g_seymour_parts == 0) {
        StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_SEYMOUR_0);
        SetPartPosition(p, -0.799998999f, -1.99999702f, 135.0f);
        SetPartAngles(p, 0, 0, 0);
        SetPartScale(p, 0.0985959992f);
    } else {
        StartParticlePart(p, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_SEYMOUR_1);
        SetPartPosition(p, -0.799998999f, -35.3996506f, 135.0f);
        SetPartAngles(p, 0, 0, 0);
        SetPartScale(p, 0.0795959979f);
    }
    return 1;
}
