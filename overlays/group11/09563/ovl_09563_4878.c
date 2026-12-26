#include "common.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"

extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_preload_tex_oef2_data;

extern void effect_cue_tex_clut_all(struct Oef2Hdr *);
extern void effect_camera_init_prio8(int);

int event_scene_ovl_init(int effect_id) {
    EventParticleGroup *groups = g_particle_groups;
    g_effect_id = effect_id;
    event_particle_group_reset(&groups[0]);
    event_particle_group_reset(&groups[1]);
    event_particle_group_bind_chr(&groups[0], 0x20EE);
    effect_cue_tex_clut_all(&g_preload_tex_oef2_data);
    g_effect_oef2 = &g_effect_oef2_data;
    op_oef2_set2(&g_effect_oef2_data);
    effect_camera_init_prio8(0);
    effect_camera_set_active(0);
    MsEffectCameraEnd(0);
    g_camera_keyframe = 0;
    g_effect_frame = g_particle_env_ready = 0;
    g_flag0_frame = g_flag1_frame = g_flag2_frame = g_flag3_frame = g_flag4_frame = g_flag5_frame = g_flag6_frame = g_flag7_frame = -1;
    return 0;
}
