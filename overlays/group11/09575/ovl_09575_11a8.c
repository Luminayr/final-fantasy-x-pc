/* Effect 09575 (Blaster, Hyper Blaster, the version that can kill at once): init of the scene. It loads the particles
 * and picks one of two equal timelines by the motion of the caster. At frame 22 a particle and a sound start at the
 * caster; at frame 32 the damage is applied to the first target, and a hit particle appears there only if the attack
 * inflicts death. 09574 is the twin for petrification. */
#include "timed_effect.h"
#include "ffx/oef2.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "load_sound_cue.h"
#include "p6_overlay.h"
#include "p8_api.h"
extern u8 g_work_mem[];
extern Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern TtEnt g_motion_177_effect_timeline[];
extern TtEnt g_motion_185_effect_timeline[];
extern TtRing g_motion_177_tt_scene;
extern TtRing g_motion_185_tt_scene;

extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern Oef2Hdr *g_effect_oef2;
extern Oef2SoundCue *g_beam_sound_cue;
extern Oef2SoundCue *g_hit_sound_cue;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern int g_caster_id;
extern struct Chr *g_caster_chr;
extern int g_target_id;
extern struct Chr *g_target_chr;
extern int g_caster_motion_variant;
extern int g_death_inflicted;

static __inline__ void init_resources(int id, Oef2Hdr **resource_slot, u8 **work1_slot, int *id_slot)
{
    *resource_slot = &g_effect_oef2_data;
    *work1_slot = g_work_mem;
    g_ppp_packet_buf = g_work_mem + 0x80000;
    *id_slot = id;
}

int blaster_init(int eff_id)
{
    int target_count;
    int damage_status;
    u8 *target_ids;
    int motion;

    init_resources(eff_id, &g_effect_oef2, &g_particle_heap_buf, &g_effect_id);
    op_oef2_set2((char *)g_effect_oef2);
    op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    op_oef2_sound_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    load_se(&g_beam_sound_cue, g_effect_oef2, 0);
    load_se(&g_hit_sound_cue, g_effect_oef2, 1);
    g_particle_cfg = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_PARTICLES, 0);
    _pppInitData(g_particle_cfg, g_particle_prop_ops);
    pppInitEnv(&g_particle_heap_mgr, g_particle_cfg, g_particle_heap_buf, 0x80000);
    BindParticleResources(&g_particle_heap_mgr, g_particle_cfg);
    g_caster_id = MsGetEff2Chr(g_effect_id);
    g_caster_chr = MsGetChrHandle(g_caster_id);
    target_ids = MsGetTargetList(g_effect_id, &target_count);
    g_target_id = *target_ids;
    g_target_chr = MsGetChrHandle(g_target_id);
    motion = MsGetMotionNum(g_caster_id);
    if (motion == 0xB1) {
        g_caster_motion_variant = 0;
    } else if (motion == 0xB9) {
        g_caster_motion_variant = 1;
    }
    if (g_caster_motion_variant == 0) {
        timed_effect_ring_init_quiet(&g_motion_177_tt_scene, g_motion_177_effect_timeline, 5);
    } else {
        timed_effect_ring_init_quiet(&g_motion_185_tt_scene, g_motion_185_effect_timeline, 5);
    }
    MsGetDamageStatus(g_effect_id, g_target_id, &damage_status, 0, 0, 0, 0, 0);
    g_death_inflicted = damage_status & 1;
    return 1;
}
