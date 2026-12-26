#include "model_particle_scene.h"
#include "externs.h"
#include "p8_api.h"

extern ParticleScene9649 *g_scene_work;

void hellfire_target_impact_cb(ParticleModel *model)
{
    s32 index = model->arg.value;
    ParticleTarget *target = &g_scene_work->targets[index];

    effect_apply_damage(effect_target_get_chr_id(index), 2);
    effect_target_set_org_mtx(index, 0);
    effect_target_set_damage_motion(index, 6);
    effect_target_play_foot_se(index, 1);
    effect_se_3d_play(&g_sound_oef2_data, 3, target->position, 0x100);
    target->finished = 1;
}
