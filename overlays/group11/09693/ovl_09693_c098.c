/* Effect 09693 (Power Wave): the scene task, run every tick by the Ego task queue. Two characters, models 0x10AD and
 * 0x10AE, act together: one is the caster, the other is found in the battle by its model. Both play their cast
 * motions and charge particles, then a beam joins each of them to the first target. The target glows violet at the
 * end. */
#include "paired_effect.h"
#include "p6_beam.h"
#include "ovl_resident.h"
#include "externs.h"
#include "power_wave_steps.h"

/* Models of the two characters that charge the beam. */
enum { POWER_WAVE_LEFT_MODEL = 0x10AD, POWER_WAVE_RIGHT_MODEL = 0x10AE };

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x0018 */
    int frame, timer;
    u8 pad24[12];
    EgoPairActor lead, actors[2];
    EgoVec origins[2];
    EgoVec leadPosition, leadScale;
    EgoVec positions[2], scales[2];
    EgoIVec leadRotation, rotations[2];
    EgoStdMat root, transforms[2];
    PairFlash flash;
    EgoPair9693 sequences[2];
    SideEffect effects[2];
    EgoFadeModel fade;
    u8 pad9E20[0x54];
    EgoSe sound;
} PowerWaveScene;

extern struct Oef2Hdr *g_effect_oef2;
extern int g_caster_id;                  /* battle id of the character that acts */
extern u8 g_target_ids[];                   /* battle id of the lead */
extern EgoVec g_root_pos;               /* origin */
extern u8 g_chr_glow_mdc_buf[];
extern int power_wave_parented_caster_start(EgoPair9693 *, EgoPairActor *, s32, EgoVec *, EgoStdMat *);

void power_wave_parented_scene_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */
    PowerWaveScene *scene = call->context;
    int i;                              /* also the flags of the last state */

again:
    switch (scene->state) {
    case POWER_WAVE_SCENE_SETUP: {
        int count;
        int otherModel;
        u8 *id;

        if (MsGetChrModelID(g_caster_id) == POWER_WAVE_LEFT_MODEL) {
            ego_chr_init(&scene->actors[0], &g_scene_root, g_caster_id, 0);
            otherModel = POWER_WAVE_RIGHT_MODEL;
        } else {
            ego_chr_init(&scene->actors[1], &g_scene_root, g_caster_id, 0);
            otherModel = POWER_WAVE_LEFT_MODEL;
        }
        ego_chr_init(&scene->lead, &g_scene_root, g_target_ids[0], 0);

        id = MsGetBattleList(BATTLE_LIST_MONSTERS, &count);
        for (i = 0; i < count; i++, id++) {
            if (MsGetChrModelID(*id) == otherModel) {
                break;
            }
        }
        if (otherModel == POWER_WAVE_RIGHT_MODEL) {
            ego_chr_init(&scene->actors[1], &g_scene_root, *id, 0);
        } else {
            ego_chr_init(&scene->actors[0], &g_scene_root, *id, 0);
        }

        ego_vec_init(&scene->leadPosition, &g_scene_root);
        ego_chr_get_pos(&scene->lead, &scene->leadPosition.v);
        scene->leadPosition.v.w = 1.0f;
        ego_ivec_init(&scene->leadRotation, &g_scene_root);
        ego_chr_get_yaw16(&scene->lead, &scene->leadRotation.v);
        ego_vec_init(&scene->leadScale, &g_scene_root);
        ego_chr_get_scale(&scene->lead, &scene->leadScale.v);
        ego_std_mat_init(&scene->root, &g_scene_root, &g_root_mat, &scene->leadPosition, &scene->leadRotation,
                         &scene->leadScale);

        ego_vec_init(&scene->positions[0], &g_scene_root);
        ego_chr_get_pos(&scene->actors[0], &scene->positions[0].v);
        scene->positions[0].v.w = 1.0f;
        ego_ivec_init(&scene->rotations[0], &g_scene_root);
        ego_chr_get_yaw16(&scene->actors[0], &scene->rotations[0].v);
        ego_vec_init(&scene->scales[0], &g_scene_root);
        ego_chr_get_scale(&scene->actors[0], &scene->scales[0].v);
        ego_std_mat_init(&scene->transforms[0], &g_scene_root, &g_root_mat, &scene->positions[0], &scene->rotations[0],
                         &scene->scales[0]);

        ego_vec_init(&scene->positions[1], &g_scene_root);
        ego_chr_get_pos(&scene->actors[1], &scene->positions[1].v);
        scene->positions[1].v.w = 1.0f;
        ego_ivec_init(&scene->rotations[1], &g_scene_root);
        ego_chr_get_yaw16(&scene->actors[1], &scene->rotations[1].v);
        ego_vec_init(&scene->scales[1], &g_scene_root);
        ego_chr_get_scale(&scene->actors[1], &scene->scales[1].v);
        ego_std_mat_init(&scene->transforms[1], &g_scene_root, &g_root_mat, &scene->positions[1], &scene->rotations[1],
                         &scene->scales[1]);

        ego_vec_init(&scene->origins[0], &g_scene_root);
        scene->origins[0].v.x = 12.0f;
        scene->origins[0].v.y = -5.0f;
        scene->origins[0].v.z = 0.0f;
        scene->origins[0].v.w = 1.0f;
        ego_vec_init(&scene->origins[1], &g_scene_root);
        scene->origins[1].v.x = -12.0f;
        scene->origins[1].v.y = -5.0f;
        scene->origins[1].v.z = 0.0f;
        scene->origins[1].v.w = 1.0f;

        power_wave_parented_caster_start(&scene->sequences[0], &scene->actors[0], 0, &scene->origins[0],
                                         &scene->transforms[0]);
        power_wave_parented_caster_start(&scene->sequences[1], &scene->actors[1], 1, &scene->origins[1],
                                         &scene->transforms[1]);

        ego_se_init(&scene->sound, &g_scene_root, &scene->root, &g_root_pos, g_effect_oef2, 0);
        ego_se_start(&scene->sound, 0);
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
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case POWER_WAVE_SCENE_WAIT_BEAMS:
        scene->state = POWER_WAVE_SCENE_START_BEAMS;
        scene->timer = 38;
        break;

    case POWER_WAVE_SCENE_START_BEAMS:
        if (scene->timer <= 0) {
            power_wave_side_beam_start(&scene->effects[0], &scene->lead, &scene->actors[0], 0, &scene->origins[0],
                                       &scene->transforms[0]);
            power_wave_side_beam_start(&scene->effects[1], &scene->lead, &scene->actors[0], 1, &scene->origins[1],
                                       &scene->transforms[1]);
            scene->timer = 40;
            scene->state++;
        }
        break;

    case POWER_WAVE_SCENE_START_GLOW:
        if (scene->timer <= 0) {
            power_wave_chr_glow_start(&scene->fade, &scene->lead, &scene->root, g_chr_glow_mdc_buf, 0x60000);
            scene->timer = 60;
            scene->state++;
        }
        break;

    case POWER_WAVE_SCENE_WAIT_END:
        if (scene->timer <= 0) {
            scene->state = POWER_WAVE_SCENE_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case POWER_WAVE_SCENE_END:
        i = POWER_WAVE_FINISHED;
        i &= scene->sequences[0].common.state & POWER_WAVE_FINISHED;
        i &= scene->effects[0].state & POWER_WAVE_FINISHED;
        i &= scene->sequences[1].common.state & POWER_WAVE_FINISHED;
        i &= scene->effects[1].state & POWER_WAVE_FINISHED;
        if (i != 0) {
            ego_chr_detach(&scene->actors[0]);
            ego_chr_restore(&scene->actors[0]);
            ego_chr_detach(&scene->actors[1]);
            ego_chr_restore(&scene->actors[1]);
            ego_task_unlink(call->task);
        }
        break;
    }

    scene->timer--;
}
