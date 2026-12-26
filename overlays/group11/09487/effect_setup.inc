#include "common.h"
#include "particle_runtime.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "timed_effect.h"
#include "load_sound_cue.h"

struct Oef2Hdr;
extern u8 arena_base[];
extern struct Oef2Hdr effect_set_data;
extern u8 *arena_start;
extern u8 *g_ppp_packet_buf;
extern u8 *g_model_draw_work_buf;
extern u8 *g_reaper_mdc_buf;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_effect_id;
extern Oef2SoundCue *g_reaper_sound_cue, *g_hit_sound_cue;
extern PppPropOps particle_data_header[];
extern HeapCfg *particle_data;
extern HeapMgr g_particle_heap_mgr;
extern int g_caster_id, g_target_count;
struct Chr;
extern struct Chr *g_caster_chr;
extern u8 *g_target_ids;
extern float g_reaper_anchor_mtx[4][4];
extern TtRing g_tt_scene;
extern TtEnt effect_group_data[];
extern void op_oef2_set2(void *);
extern int op_oef2_tex_clut_cue_multi(struct Oef2Hdr *, u16, u16, int);
extern int op_oef2_sound_cue_multi(struct Oef2Hdr *, u16, u16, int);
extern void *op_oef2_a_get(struct Oef2Hdr *, int, int);
extern int Ch_DataRead(int);
extern void ChN_ReadSystemMGRPstart(int, int);
extern int MsGetEff2Chr(int);
extern struct Chr *MsGetChrHandle(int);
extern u8 *MsGetTargetRandomList(int, int *, int);
extern void init_transform(float (*)[4], struct Chr *);

static __inline__ void get_targets(u8 **out, int id, int *count)
{
    *out = MsGetTargetRandomList(id, count, 0);
}

static __inline__ void init_resources(u8 **work, int id, u8 **middle, u8 *arena, struct Oef2Hdr **set,
                                      int *id_slot, u8 **end, u8 **last)
{
    *work = arena;
    *middle = arena + 0x80000;
    *end = arena + 0x100000;
    *last = arena + 0x180000;
    *set = &effect_set_data;
    *id_slot = id;
}

int EFFECT_SETUP(int id)
{
    int n;
    init_resources(&arena_start, id, &g_ppp_packet_buf, arena_base, &g_effect_oef2, &g_effect_id, &g_model_draw_work_buf, &g_reaper_mdc_buf);
    op_oef2_set2(&effect_set_data);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    op_oef2_sound_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    load_se(&g_reaper_sound_cue, g_effect_oef2, 0);
    load_se(&g_hit_sound_cue, g_effect_oef2, 1);
    particle_data = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_PARTICLES, 0);
    _pppInitData(particle_data, particle_data_header);
    pppInitEnv(&g_particle_heap_mgr, particle_data, arena_start, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, particle_data);
    Ch_DataRead(0x3015);
    ChN_ReadSystemMGRPstart(0x3015, 1);
    g_caster_id = MsGetEff2Chr(g_effect_id);
    g_caster_chr = MsGetChrHandle(g_caster_id);
    get_targets(&g_target_ids, g_effect_id, &g_target_count);
    n = g_target_count;
    if (n > 0) {
        do {
            n--;
        } while (n != 0);
    }
    init_transform(g_reaper_anchor_mtx, g_caster_chr);
    timed_effect_ring_init_quiet(&g_tt_scene, effect_group_data, EFFECT_COUNT);
    return 1;
}
