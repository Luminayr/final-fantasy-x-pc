#include "p8_particle_setup.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "timed_effect.h"

extern PppPropOps g_particle_prop_ops[];
extern TtEnt g_effect_timeline[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern void *g_vram_backup_1;
extern void *g_vram_backup_2;
extern void *g_unused_work_block_1;
extern void *g_unused_work_block_2;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_effect_id;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern TtRing g_tt_scene;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

static __inline__ void init_resources(int id, void **block0, int *id_slot)
{
    g_effect_oef2 = &g_effect_oef2_data;
    *block0 = g_work_mem;
    g_ppp_packet_buf = g_work_mem + 0x80000;
    g_vram_backup_1 = g_work_mem + 0x100000;
    g_vram_backup_2 = g_work_mem + 0x140000;
    g_unused_work_block_1 = g_work_mem + 0x180000;
    g_unused_work_block_2 = g_work_mem + 0x1C0000;
    *id_slot = id;
}

int title_init(int id) {
    init_resources(id, &g_particle_heap_buf, &g_effect_id);
    op_oef2_set2(&g_effect_oef2_data);
    g_particle_cfg = P8ParticleConfig(g_effect_oef2, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    timed_effect_ring_init_quiet(&g_tt_scene, g_effect_timeline, 1);
    return 1;
}
