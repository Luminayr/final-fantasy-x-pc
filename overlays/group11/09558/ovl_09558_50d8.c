/* Effect 09558 (Passado): the scene task, run every tick by the Ego task queue. The background darkens and a glowing
 * copy of the caster model is drawn instead of the caster. Then 16 shots follow one another: for each, a mesh flashes at
 * the caster, a hit particle appears at a random place near the first target, and the damage call is made. The task
 * ends when motion, glow, particles and shots are all finished. */
#include "ffx/oef2.h"
#include "scene.h"
#include "passado_steps.h"
#include "ovl_resident.h"

/* Not 0 when motion, aura, shots and glow have all set PASSADO_DONE. */
static inline s32 all_parts_done(EffectScene *w)
{
    s32 finished = PASSADO_DONE;

    finished &= w->animation.state & PASSADO_DONE;
    finished &= w->attached.state & PASSADO_DONE;
    finished &= w->emitter.state & PASSADO_DONE;
    finished &= w->model.state & PASSADO_DONE;
    return finished;
}

void passado_scene_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */
    EffectScene *w = call->context;

loop:
    switch (w->state) {
    case PASSADO_SCENE_START:
        TkSetVibrateStream(7, 0, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
        ego_chr_init(&w->character, &g_scene_root, g_caster_id, 0);
        ego_tgts_init(&w->targets, &g_scene_root, g_caster_id, 0, 0);
        ego_vec_init(&w->origin, &g_scene_root);
        ego_chr_get_pos(&w->character, &w->origin.v);
        w->origin.v.w = 1.0f;
        ego_vec_init(&w->scale, &g_scene_root);
        ego_chr_get_scale(&w->character, &w->scale.v);
        ego_ivec_init(&w->rotation, &g_scene_root);
        ego_chr_get_yaw16(&w->character, &w->rotation.v);
        ego_std_mat_init(&w->source, &g_scene_root, &g_root_mat, &w->origin, &w->rotation, &w->scale);

        ego_vec_init(&w->targetOrigin, &g_scene_root);
        ego_chr_get_optpos17(&w->targets.chrs[0], &w->targetOrigin.v);
        w->targetOrigin.v.w = 1.0f;
        ego_vec_init(&w->targetScale, &g_scene_root);
        ego_chr_get_scale(&w->targets.chrs[0], &w->targetScale.v);
        ego_std_mat_init(&w->target, &g_scene_root, &g_root_mat, &w->targetOrigin, &w->rotation, &w->targetScale);

        ego_bg_val_init(&g_bg_light, &g_effect_root);
        ego_bg_val_set_level(&g_bg_light, 0.5f);
        ego_bg_val_start_fade(&g_bg_light, 0, 0.03f);
        ego_se_init(&g_caster_se, &g_scene_root, &w->source, &g_root_pos, g_effect_oef2, PASSADO_SOUND_START);
        ego_se_start(&g_caster_se, 0);
        passado_mindy_anim_start(&w->animation, &w->character);
        passado_chr_glow_start(&w->model, &w->character, &w->source, &g_caster_glow_model, 0x20000);
        w->state = PASSADO_SCENE_START_AURA;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case PASSADO_SCENE_START_AURA:
        if (w->frame < 40) {
            break;
        }
        passado_muzzle_aura_start(&w->attached, &w->source);
        w->state++;
        break;
    case 11:
        if (w->frame < 40) {
            break;
        }
        w->state = PASSADO_SCENE_START_SHOTS;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case PASSADO_SCENE_START_SHOTS:
        passado_emitter_start(&w->emitter, &w->source, &w->target, &w->targets.chrs[0], &w->rotation);
        w->timer = 39;
        w->state++;
        /* fallthrough */
    case PASSADO_SCENE_SHOT_MOTION:
        if (w->timer > 0) {
            break;
        }
        w->animation.state = PASSADO_CASTER_MOTION_186;
        w->timer = 90;
        w->state++;
        break;
    case PASSADO_SCENE_END_SHOTS:
        if (w->timer > 0) {
            break;
        }
        w->emitter.state = PASSADO_EMITTER_END;
        w->attached.state = PASSADO_AURA_FADE_OUT;
        w->state = PASSADO_SCENE_WAIT_BRIGHTEN;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case PASSADO_SCENE_WAIT_BRIGHTEN:
        w->timer = 20;
        w->state = PASSADO_SCENE_BRIGHTEN;
        /* fallthrough */
    case PASSADO_SCENE_BRIGHTEN:
        if (w->timer > 0) {
            break;
        }
        ego_bg_val_set_level(&g_bg_light, 1.0f);
        ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.02f, 1.0f);
        w->state = PASSADO_SCENE_END;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case PASSADO_SCENE_END:
        if (all_parts_done(w) != 0) {
            ego_tgts_detach(&w->targets);
            ego_tgts_free(&w->targets);
            ego_chr_detach(&w->character);
            ego_chr_restore(&w->character);
            ego_task_unlink(call->task);
        }
        break;
    }
    w->frame++;
    w->timer--;
}
