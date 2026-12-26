/* Effect 09622 (Power Wave): the task that directs the scene of three fixed enemies, found by their model numbers in
 * the battle slots 20 to 22. All other characters are faded out. The two side enemies play their motions with
 * particles, then each gets a pair of beams between itself and a bone of the leader, and the leader glows. When its
 * motion is over, the others are shown again. The scene has no damage call. */
#include "paired_effect.h"
#include "p6_beam.h"
#include "p6_fade_model.h"
#include "ovl_resident.h"
#include "externs.h"
#include "power_wave_steps.h"

typedef struct {
    s32 v[3];
} PowerWaveModels;

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x0018 */
    u8 pad1C[4];
    s32 timer;                  /* 0x0020 */
    u8 pad24[0x0C];
    EgoPairActor lead, actors[2];
    EgoVec origins[2], position, scale;
    EgoIVec rotation;
    EgoStdMat transform;
    PairFlash flash;
    EgoPair9622 sequences[2];
    PairedEffect effects[2];
    EgoFadeModel fade;
    u8 pad9BA0[0x10];
    u16 ids[32];                /* 0x9BB0 */
    u16 idCount;                /* 0x9BF0 */
    u16 pad9BF2;
    EgoSe sound;                /* 0x9BF4 */
} PowerWaveScene;

extern PowerWaveModels g_actor_chr_ids;      /* battle ids of the three characters */
extern PowerWaveModels g_actor_model_ids;      /* model of each character of the scene */
extern u8 g_chr_glow_mdc_buf[];

extern void power_wave_caster_motion_start(EgoPair9622 *, EgoPairActor *, s32, EgoVec *);
extern int MsSetChrTransparent(s32, float, s32);
extern void power_wave_chr_glow_start(EgoFadeModel *, EgoPairActor *, EgoStdMat *, void *, s32);

void power_wave_scene_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */
    PowerWaveScene *scene = call->context;
    int i;

loop:
    switch (scene->state) {
    case POWER_WAVE_SCENE_SETUP: {
        PowerWaveModels ids = g_actor_chr_ids;
        PowerWaveModels models = g_actor_model_ids;
        EgoPairActor *actors[3] = { &scene->lead, &scene->actors[0], &scene->actors[1] };
        s32 count;
        int member, j;
        u8 *id;

        for (member = 0; member < 3; member++) {
            for (j = 0; j < 3; j++) {
                if (MsGetChrModelID(ids.v[j]) == models.v[member]) {
                    ego_chr_init(actors[member], &g_scene_root, ids.v[j], 0);
                    break;
                }
            }
        }

        ego_vec_init(&scene->position, &g_scene_root);
        ego_chr_get_pos(&scene->lead, &scene->position.v);
        scene->position.v.w = 1.0f;
        ego_ivec_init(&scene->rotation, &g_scene_root);
        ego_chr_get_yaw16(&scene->lead, &scene->rotation.v);
        ego_vec_init(&scene->scale, &g_scene_root);
        ego_chr_get_scale(&scene->lead, &scene->scale.v);
        ego_std_mat_init(&scene->transform, &g_scene_root, &g_root_mat, &scene->position, &scene->rotation,
                         &scene->scale);

        ego_vec_init(&scene->origins[0], &g_scene_root);
        ego_chr_get_pos(&scene->actors[0], &scene->origins[0].v);
        scene->origins[0].v.x -= -12.0f;
        scene->origins[0].v.y -= 5.0f;
        scene->origins[0].v.z -= 0.0f;
        scene->origins[0].v.w = 1.0f;
        ego_vec_init(&scene->origins[1], &g_scene_root);
        ego_chr_get_pos(&scene->actors[1], &scene->origins[1].v);
        scene->origins[1].v.x -= 12.0f;
        scene->origins[1].v.y -= 5.0f;
        scene->origins[1].v.z -= 0.0f;
        scene->origins[1].v.w = 1.0f;

        power_wave_caster_motion_start(&scene->sequences[0], &scene->actors[0], 0, &scene->origins[0]);
        power_wave_caster_motion_start(&scene->sequences[1], &scene->actors[1], 1, &scene->origins[1]);

        ego_se_init(&scene->sound, &g_scene_root, &scene->transform, &g_root_pos, g_effect_oef2, 0);
        ego_se_start(&scene->sound, 0);

        scene->idCount = 0;
        id = MsGetBattleList(BATTLE_LIST_ALL, &count);
        for (i = 0; i < count; i++, id++) {
            if (*id == 20 || *id == 21 || *id == 22) {
                continue;
            }
            MsSetChrTransparent(*id, 0.0f, 10);
            scene->ids[scene->idCount] = *id;
            scene->idCount++;
        }

        scene->timer = 15;
        scene->state++;
        break;
    }
    case POWER_WAVE_SCENE_FLASH:
        if (scene->timer <= 0) {
            ego_flash_init(&scene->flash, &g_effect_root);
            scene->flash.color.x = scene->flash.color.y = scene->flash.color.z = 255.0f;
            scene->flash.color.w = 64.0f;
            scene->flash.targetColor.w = scene->flash.targetColor.x = scene->flash.targetColor.y =
                scene->flash.targetColor.z = 0.0f;
            ego_flash_start_fade_and_detach(&scene->flash, 0.05f, 1);
            scene->state = POWER_WAVE_SCENE_WAIT_BEAMS;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case POWER_WAVE_SCENE_WAIT_BEAMS:
        scene->state = POWER_WAVE_SCENE_START_BEAMS;
        scene->timer = 38;
        break;
    case POWER_WAVE_SCENE_START_BEAMS:
        if (scene->timer <= 0) {
            if (MsGetMotionNum(scene->lead.id) == 16) {
                MsEffectSetMotion(scene->lead.id, 176);
            } else {
                MsEffectSetMotion(scene->lead.id, 184);
            }
            power_wave_dual_beam_start(&scene->effects[0], &scene->lead, &scene->actors[0], 0, &scene->origins[0]);
            power_wave_dual_beam_start(&scene->effects[1], &scene->lead, &scene->actors[1], 1, &scene->origins[1]);
            scene->timer = 40;
            scene->state++;
        }
        break;
    case POWER_WAVE_SCENE_START_GLOW:
        if (scene->timer <= 0) {
            power_wave_chr_glow_start(&scene->fade, &scene->lead, &scene->transform, g_chr_glow_mdc_buf, 0x60000);
            scene->state++;
        }
        break;
    case POWER_WAVE_SCENE_WAIT_END:
        if (MsEffectCheckMotion(scene->lead.id) != 0) {
            int i;

            MsEffectEndMotion(scene->lead.id, 0);
            for (i = 0; i < scene->idCount; i++) {
                MsSetChrVisible(scene->ids[i], 1);
                MsSetChrTransparent(scene->ids[i], 1.0f, 15);
            }
            scene->state = POWER_WAVE_SCENE_END;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case POWER_WAVE_SCENE_END: {
        u32 done = POWER_WAVE_FINISHED;

        done &= scene->sequences[0].common.state & POWER_WAVE_FINISHED;
        done &= scene->sequences[1].common.state & POWER_WAVE_FINISHED;
        done &= scene->effects[0].state & POWER_WAVE_FINISHED;
        done &= scene->effects[1].state & POWER_WAVE_FINISHED;
        if (done != 0) {
            ego_chr_detach(&scene->actors[0]);
            ego_chr_restore(&scene->actors[0]);
            ego_chr_detach(&scene->actors[1]);
            ego_chr_restore(&scene->actors[1]);
            ego_task_unlink(call->task);
        }
        break;
    }
    }

    scene->timer--;
}
