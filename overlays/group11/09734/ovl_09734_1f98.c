/* Effect 09734 (Candle of Life): init of the scene. It loads the character model 0x3015, which Doom (09232) also uses
 * (called the Reaper here, after the variable g_reaper_chr), picks the first target and finds out whether the Doom
 * status will hit it. A list of seven timed entries follows: darker screen, two particle parts, the Reaper near the
 * target and its fade out, and a particle on the target if the status hits. If it misses, the result is applied at
 * frame 138. */
#include "p8_particle_setup.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "timed_effect.h"
extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern float g_reaper_pos[4];
extern float g_target_root_pos[4];
extern float g_target_neg_z_axis[4];
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];

extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern u8 *g_model_draw_work_buf;
extern void *g_reaper_mdc_buf;
extern int g_effect_id;
extern struct Oef2Hdr *g_effect_oef2;
extern Oef2SoundCue *g_sound_cue_0;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern int g_doom_inflicted;
extern int g_caster_id;
extern struct Chr *g_caster_chr;
extern int g_target_id;
extern struct Chr *g_target_chr;
extern float g_target_thickness;
extern float g_target_height;

extern float Ch_GetThicknessBtl(void *);
extern void doom_compute_anchor_pos(void *, void *);

static __inline__ void load_se(Oef2SoundCue **dst, struct Oef2Hdr *res, int idx)
{
    *dst = op_oef2_a_get(res, OEF2_TABLE_SOUNDS, idx);
}

int candle_effect_setup(int effect_id)
{
    float mat[4][4];
    int target_count;
    int added_status2;
    u8 *targets;

    g_particle_heap_buf = g_work_mem;
    g_ppp_packet_buf = g_particle_heap_buf + 0x80000;
    g_model_draw_work_buf = g_ppp_packet_buf + 0x80000;
    g_reaper_mdc_buf = g_model_draw_work_buf + 0x80000;
    g_effect_id = effect_id;
    g_effect_oef2 = &g_effect_oef2_data;
    op_oef2_set2(g_effect_oef2);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    op_oef2_sound_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    load_se(&g_sound_cue_0, g_effect_oef2, 0);
    g_particle_cfg = P8ParticleConfig(g_effect_oef2, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    Ch_DataRead(0x3015);
    ChN_ReadSystemMGRPstart(0x3015, 1);
    g_caster_id = MsGetEff2Chr(g_effect_id);
    g_caster_chr = MsGetChrHandle(g_caster_id);
    targets = MsGetTargetList(g_effect_id, &target_count);
    g_target_id = *targets;
    g_target_chr = MsGetChrHandle(g_target_id);
    Ch_GetRootGlobalMatrix(g_target_chr, mat);
    sceVu0CopyVector(g_target_neg_z_axis, mat[2]);
    sceVu0Normalize(g_target_neg_z_axis, g_target_neg_z_axis);
    sceVu0ScaleVectorXYZ(g_target_neg_z_axis, g_target_neg_z_axis, -1.0f);
    sceVu0CopyVector(g_target_root_pos, mat[3]);
    g_target_thickness = Ch_GetThicknessBtl(g_target_chr);
    g_target_height = Ch_GetFixHeight(g_target_chr);
    doom_compute_anchor_pos(g_reaper_pos, g_target_chr);
    MsGetDamageStatus(g_effect_id, g_target_id, 0, 0, &added_status2, 0, 0, 0);
    {
        int inflicted = (added_status2 >> BTL_ST2_DOOM) & 1;
        g_doom_inflicted = inflicted;
    }
    timed_effect_ring_init_quiet(&g_tt_scene, g_effect_timeline, 7);
    return 1;
}
