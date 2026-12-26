#include "p8_particle_setup.h"
#include "particle_runtime.h"
#include "ultima_fury_blast.h"

#include "ovl_resident.h"
#include "ego_targets_init.h"
extern void ego_effect_start_task(UltimaFuryScene *);

extern u8 *g_packet_buf_start;
extern PppPropOps g_particle_prop_ops;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_caster_id;
extern u8 g_target_ids[];
extern EgoTaskTag g_task_tag;
extern EgoNode g_scene_root;
extern EgoNode g_effect_root;
extern UltimaFuryScene g_scene_task;
extern HeapMgr g_particle_heap_mgr;
extern HeapCfg *g_particle_cfg;
extern u8 g_work_mem[];
extern u8 g_packet_buf[];

int ultima_fury_init(int effect_id)
{
    int unused;
    HeapCfg *config;
    int hits;

    ego_targets_init_battle(effect_id);
    g_packet_buf_start = g_packet_buf;
    ego_task_tag_init(&g_task_tag);
    ego_ctrl_init(&g_scene_root, 0);
    g_scene_root.b1B = 1;
    ego_ctrl_init(&g_effect_root, 0);
    op_oef2_set2(g_effect_oef2);
    config = P8ParticleConfig(g_effect_oef2, 0);
    g_particle_cfg = config;
    _pppInitData(config, &g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_work_mem, 0x100000);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_EGO);
    op_oef2_sound_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_EGO);
    ego_effect_start_task(&g_scene_task);
    hits = MsGetDamageInfo(g_caster_id, g_target_ids[0], &unused, &unused, &unused);
    MsEffectSetCameraBuf(0, (hits - 1) * 85 + 292);
    op_et_notice3_origin_off();
    return 0;
}
