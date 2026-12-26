#include "p6_pair.h"
#include "ego_init.h"
#include "ovl_resident.h"
#include "externs.h"
#include "power_wave_steps.h"

extern EgoPairModes g_side_particle_ids[];

void power_wave_caster_motion_task(EgoTaskCall *call) {
    EgoPair9622 *pair = call->context;

loop:
    switch (pair->common.state) {
    case POWER_WAVE_CASTER_PLAY_178:
        MsEffectSetMotion(pair->common.actor->id, 178);
        pair->common.state++;
        break;
    case POWER_WAVE_CASTER_PLAY_179:
        if (MsEffectCheckMotion(pair->common.actor->id) != 0) {
            MsEffectSetMotion(pair->common.actor->id, 179);

            ego_vec_init(&pair->common.origin, &g_scene_root);
            ego_chr_get_pos(pair->common.actor, &pair->common.origin.v);
            pair->common.origin.v.x -= (pair->common.side * 2.0f + -1.0f) * 12.0f;
            pair->common.origin.v.y += 25.0f;
            pair->common.origin.v.z -= 4.0f;
            pair->common.origin.v.w = 1.0f;
            ego_vec_init(&pair->common.scale, &g_scene_root);
            pair->common.scale.v.x = 1.0f;
            pair->common.scale.v.y = 1.0f;
            pair->common.scale.v.z = 1.0f;
            pair->common.scale.v.w = 0.13f;
            ego_std_mat_init(&pair->first, &g_scene_root, &g_root_mat, &pair->common.origin, &g_root_rot,
                             &pair->common.scale);
            ego_part_init(&pair->firstEffect, &g_effect_root, &pair->first, g_particle_cfg, &g_particle_heap_mgr,
                          g_side_particle_ids[pair->common.side].first);

            /* the second particle follows after 40 frames, motion 180 after 110 more */
            pair->common.timer = 40;
            pair->common.state++;
        }
        break;
    case POWER_WAVE_CASTER_HOLDS_179:
        if (pair->common.timer <= 0) {
            pair->common.state = POWER_WAVE_CASTER_SECOND_PARTICLE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case POWER_WAVE_CASTER_SECOND_PARTICLE:
        ego_vec_init(&pair->common.secondScale, &g_scene_root);
        pair->common.secondScale.v.x = 1.0f;
        pair->common.secondScale.v.y = 1.0f;
        pair->common.secondScale.v.z = 1.0f;
        pair->common.secondScale.v.w = 0.6f;
        ego_std_mat_init(&pair->second, &g_scene_root, &g_root_mat, pair->common.secondOrigin, &g_root_rot,
                         &pair->common.secondScale);
        ego_part_init(&pair->secondEffect, &g_effect_root, &pair->second, g_particle_cfg, &g_particle_heap_mgr,
                      g_side_particle_ids[pair->common.side].second);

        pair->common.timer = 110;
        pair->common.state++;
        break;
    case POWER_WAVE_CASTER_WAIT_PARTICLE:
        if (pair->common.timer <= 0) {
            pair->common.state = POWER_WAVE_CASTER_PLAY_180;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case POWER_WAVE_CASTER_PLAY_180:
        MsEffectSetMotion(pair->common.actor->id, 180);
        pair->common.side = 0;
        pair->common.state++;
        break;
    case POWER_WAVE_CASTER_WAIT_180:
        if (MsEffectCheckMotion(pair->common.actor->id) != 0) {
            MsEffectEndMotion(pair->common.actor->id, 0);
            ego_task_unlink(call->task);
            pair->common.state = POWER_WAVE_FINISHED;
        }
        break;
    }
    pair->common.timer--;
}
