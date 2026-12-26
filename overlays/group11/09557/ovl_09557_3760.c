/* Effect 09557 (Camisade): the scene task, run every tick by the Ego task queue. The background darkens and particle
 * bursts start at the caster, who then leaps up and comes down in front of the first target. The landing shakes the
 * screen and starts another burst; three ticks later the hit particle appears on the target and the damage is
 * applied. The caster then returns to the start position. */
#include "camisade.h"
#include "camisade_steps.h"
#include "ovl_resident.h"

void camisade_scene_task(EgoTaskCall *call)
{
    EgoFloat4 vector;
    SceneController *w = call->context;

loop:
    switch (w->state) {
    case CAMISADE_SCENE_START:
        ego_chr_init(&w->caster, &g_scene_root, g_caster_id, 0);
        ego_tgts_init(&w->targets, &g_scene_root, g_caster_id, 0, 0);
        ego_vec_init(&w->position, &g_scene_root);
        ego_chr_get_pos(&w->caster, &w->position.v);
        w->position.v.w = 1.0f;
        sceVu0CopyVector(&w->start, &w->position.v);
        ego_vec_init(&w->scale, &g_scene_root);
        ego_chr_get_scale(&w->caster, &w->scale.v);
        ego_ivec_init(&w->rotation, &g_scene_root);
        ego_chr_get_yaw16(&w->caster, &w->rotation.v);
        ego_std_mat_init(&w->mat, &g_scene_root, &g_root_mat, &w->position, &w->rotation, &w->scale);
        ego_chr_set_org_mtx(&w->caster, &w->mat);

        ego_vec_init(&w->targetPos, &g_scene_root);
        ego_chr_get_optpos17_grounded(&w->targets.chrs[0], &w->targetPos.v, 1);
        w->targetPos.v.w = 1.0f;
        ego_vec_init(&w->targetScale, &g_scene_root);
        ego_chr_get_scale(&w->targets.chrs[0], &w->targetScale.v);
        ego_std_mat_init(&w->targetMat, &g_scene_root, &g_root_mat, &w->targetPos, &w->rotation, &w->targetScale);

        ego_vec_gd_hit_init(&w->velocity, &w->position);
        w->velocity.bounce = 0.0f;
        w->velocity.friction = 0.0f;
        w->velocity.base.v.x = 0.0f;
        w->velocity.base.v.y = 0.0f;
        w->velocity.base.v.z = 0.0f;
        w->velocity.base.v.w = 0.0f;
        w->velocity.ground = w->targetPos.v.y;
        ego_add_vec_init(&w->acceleration, &w->velocity.base);
        w->acceleration.v.x = 0.0f;
        w->acceleration.v.y = 0.0f;
        w->acceleration.v.z = 0.0f;
        w->acceleration.v.w = 0.0f;

        sceVu0SubVector(&w->way, &w->targetPos.v, &w->position.v);
        sceVu0Normalize(&vector, &w->way);
        sceVu0ScaleVector(&vector, &vector, MsGetChrWidth(w->caster.id) * 3.0f);
        sceVu0SubVector(&w->way, &w->way, &vector);

        ego_bg_val_init(&g_bg_light, &g_effect_root);
        ego_bg_val_set_level(&g_bg_light, 0.5f);
        ego_bg_val_start_fade(&g_bg_light, 0, 0.03f);
        ego_se_init(&w->casterSe, &g_scene_root, &w->mat, &g_root_pos, g_effect_oef2, CAMISADE_SOUND_START);
        ego_se_start(&w->casterSe, 0);
        camisade_cindy_anim_start(&w->motion, &w->caster, &w->position, &w->start);
        w->state = CAMISADE_SCENE_CHARGE;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case CAMISADE_SCENE_CHARGE:
        camisade_charge_burst_start(&w->chargeBurst, &w->start, &w->rotation);
        w->timer = 60;
        w->state++;
        /* fallthrough */
    case CAMISADE_SCENE_CHARGE_WAITS:
        if (w->timer > 0) {
            break;
        }
        w->state = CAMISADE_SCENE_JUMP;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case CAMISADE_SCENE_JUMP:
        w->velocity.base.v.y = -10.0f;
        w->state = CAMISADE_SCENE_START_LEAP_BURST;
        break;
    case CAMISADE_SCENE_START_LEAP_BURST:
        camisade_leap_burst_start(&w->leapBurst, &w->start, &w->rotation);
        w->motion.state = CAMISADE_CASTER_MOTION_186;
        w->timer = 15;
        w->state++;
        /* fallthrough */
    case CAMISADE_SCENE_JUMP_WAITS:
        if (w->timer > 0) {
            break;
        }
        w->state = CAMISADE_SCENE_FALL;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case CAMISADE_SCENE_FALL:
        w->motion.state = CAMISADE_CASTER_MOTION_188;
        w->acceleration.v.y = 0.5f;
        sceVu0CopyVector(&w->jumpStart, &w->position.v);
        ego_chr_pos2_init(&w->bonePos, &g_scene_root, &w->caster);
        w->bonePos.mode = 3;
        ego_se_init(&w->fallSe, &g_scene_root, &g_root_mat, &w->bonePos.base, g_effect_oef2, CAMISADE_SOUND_FALL);
        ego_se_start(&w->fallSe, 0);
        w->progress = 0.0f;
        w->speed = 0.0f;
        w->state++;
        /* fallthrough */
    case CAMISADE_SCENE_FALL_MOVES:
        w->speed += 0.0012f;
        w->progress += w->speed;
        if (w->progress >= 1.0f) {
            w->progress = 1.0f;
            w->state++;
        }
        w->position.v.x = w->jumpStart.x + w->way.x * w->progress;
        w->position.v.z = w->jumpStart.z + w->way.z * w->progress;
        break;
    case CAMISADE_SCENE_WAIT_LANDING:
        if (w->position.v.y < w->targetPos.v.y) {
            break;
        }
        w->position.v.y = w->targetPos.v.y;
        w->velocity.base.v.y = 0.0f;
        w->acceleration.v.y = 0.0f;
        screen_shake_start(&g_screen_shake, 0.0f, 0.0f, 5.0f, 12.0f, 1.0f, 0.0f, 20.0f, 0);
        camisade_landing_burst_start(&w->landingBurst, &w->position, &w->rotation);
        ego_chr_get_optpos17(&w->targets.chrs[0], &vector);
        camisade_impact_hit_start(&w->impactHit, &w->targets.chrs[0], &w->caster);
        ego_se_init(&w->landingSe, &g_scene_root, &g_root_mat, &w->position, g_effect_oef2, CAMISADE_SOUND_LANDING);
        ego_se_start(&w->landingSe, 0);
        w->state = CAMISADE_SCENE_GO_BACK;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case CAMISADE_SCENE_GO_BACK:
        w->motion.state = CAMISADE_CASTER_MOTION_181;
        w->timer = 30;
        w->state = CAMISADE_SCENE_GO_BACK_WAITS;
        /* fallthrough */
    case CAMISADE_SCENE_GO_BACK_WAITS:
        if (w->timer > 0) {
            break;
        }
        ego_bg_val_set_level(&g_bg_light, 1.0f);
        ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.02f, 1.0f);
        w->state = CAMISADE_SCENE_END;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case CAMISADE_SCENE_END:
        if (w->motion.state & CAMISADE_CASTER_DONE) {
            ego_task_unlink(call->task);
        }
        break;
    }
    w->timer--;
    w->frame++;
}
