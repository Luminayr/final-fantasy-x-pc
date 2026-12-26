#include "scene.h"
#include "vu0.h"
#include "externs.h"

extern s32 g_elem_hit_particle_ids[];
extern s32 g_elem_hit_se_ids[];
extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_tex_se_oef2_data;

void reels_elem_hit_start_with_se(TrailFlight *item, float *rot, s32 index) {
    P8PObj *sub = &item->impact;

    particle_mgr_start(&g_particle_mgr, sub, g_elem_hit_particle_ids[index], 0.2f, 0, 0, &particle_apply_damage);
    MMI_COPY_VEC_A3(&sub->trans, item->end);
    *sub->rot.f = rot[0];
    *(sub->rot.f + 1) = rot[1];
    sub->param.chr = effect_target_get_chr_id(item->target);
    if (item->index == 0) {
        effect_se_3d_play(&g_tex_se_oef2_data, g_elem_hit_se_ids[index], &sub->trans, 0x100);
    }
    effect_vibrate_stream_play(&g_effect_oef2_data, 1, 1);
}
