#include "p8_particle_setup.h"
#include "particle_runtime.h"
/* Shared by 09455, 09662 and 09718: init: targets, particles, textures and sounds, then the scene task. */

#include "ego_init.h"

#include "ovl_resident.h"
#include "ego_targets_init.h"
extern EgoNode g_scene_root, g_effect_root;

extern u8 *g_packet_buf_start;
extern PppPropOps g_particle_prop_ops;
extern struct Oef2Hdr *g_effect_oef2;
extern EgoTaskTag g_task_tag;
typedef struct EgoEffInit EgoEffInit;  /* see ovl_09664_p6_31d8.c */
extern EgoEffInit g_scene_task;
extern HeapMgr g_particle_heap_mgr;
extern HeapCfg *g_particle_cfg;
extern u8 g_work_mem[];
extern u8 g_packet_buf[];

extern void ego_effect_start_task(EgoEffInit *);

int ego_effect_init_cfg3_1m(int id)
{
    ego_targets_init_battle(id);
    g_packet_buf_start = g_packet_buf;
    ego_task_tag_init(&g_task_tag);
    ego_ctrl_init(&g_scene_root, 0);
    g_scene_root.b1B = 1;
    ego_ctrl_init(&g_effect_root, 0);
    op_oef2_set2(g_effect_oef2);
    g_particle_cfg = P8ParticleConfig(g_effect_oef2, 3);
    _pppInitData(g_particle_cfg, &g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_work_mem, 0x100000);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_EGO);
    op_oef2_sound_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_EGO);
    ego_effect_start_task(&g_scene_task);
    return 0;
}
