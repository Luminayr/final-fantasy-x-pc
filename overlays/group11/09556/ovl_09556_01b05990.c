/* Effect 09556 (Razzia): the scene task, run every tick by the Ego task queue. The background darkens while the
 * caster plays the attack motions; two bones of the caster glow. Then the bones leave trails of sprites, a ring
 * appears around the caster and two slash arcs run to the first target, where a hit particle and a sound start and
 * the damage is applied. A flying target also gets an arc and a hit on the ground below. */
#include "razzia.h"
#include "ego_objects.h"
#include "p8_particle_setup.h"
#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"

extern EgoVec g_root_pos;
extern EgoVec g_ego_unit_scale;
extern EgoIVec g_root_rot;
extern int g_caster_id;                  /* battle id of Sandy */
extern ModelLight g_bg_light;           /* brightness of the background */

struct AtelRumbleBank;
extern void EgoTgts_init(void *m);
extern s32 ego_chr_is_flying(s32 a0);

static __inline__ void ego_tgts_init(EgoTgts *group, EgoNode *parent, int sourceId, int context, u8 flags)
{
    EgoTgtsInit args;
    args.group = group;
    args.parent = parent;
    args.sourceId = sourceId;
    args.context = context;
    args.flags = flags;
    EgoTgts_init(&args);
}

void razzia_scene_task(EgoTaskCall *call)
{
    RazziaScene *scene = call->context;
    EgoFloat4 direction;
    int flag;

retry:
    switch (scene->state) {
    case RAZZIA_SCENE_SETUP:
        TkSetVibrateStream(7, 0, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));

        ego_chr_init(&scene->sandy, &g_scene_root, g_caster_id, 0);
        ego_tgts_init(&scene->targets, &g_scene_root, g_caster_id, 0, 0);

        ego_vec_init(&scene->sandyPosition, &g_scene_root);
        ego_chr_get_pos(&scene->sandy, &scene->sandyPosition.v);
        scene->sandyPosition.v.w = 1.0f;
        sceVu0CopyVector(&scene->startPosition, &scene->sandyPosition.v);
        ego_vec_init(&scene->sandyScale, &g_scene_root);
        ego_chr_get_scale(&scene->sandy, &scene->sandyScale.v);
        ego_ivec_init(&scene->rotation, &g_scene_root);
        ego_chr_get_yaw16(&scene->sandy, &scene->rotation.v);
        ego_std_mat_init(&scene->sandyTransform, &g_scene_root, &g_root_mat, &scene->sandyPosition, &scene->rotation, &scene->sandyScale);

        ego_bone_mat_init(&scene->lanceEnds[0], &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
        scene->lanceEnds[0].chr = scene->sandy.chr;
        scene->lanceEnds[0].bone = 0x58;
        ego_bone_mat_init(&scene->lanceEnds[1], &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
        scene->lanceEnds[1].chr = scene->sandy.chr;
        scene->lanceEnds[1].bone = 0x8C;

        ego_vec_init(&scene->targetPosition, &g_scene_root);
        ego_chr_get_optpos17_grounded(&scene->targets.slots[0].character, &scene->targetPosition.v,
                           ego_chr_is_flying(scene->targets.slots[0].character.id) == 0);
        scene->targetPosition.v.w = 1.0f;
        ego_vec_init(&scene->targetScale, &g_scene_root);
        ego_chr_get_scale(&scene->targets.slots[0].character, &scene->targetScale.v);
        ego_std_mat_init(&scene->targetTransform, &g_scene_root, &g_root_mat, &scene->targetPosition, &scene->rotation, &scene->targetScale);

        sceVu0SubVector(&scene->toTarget, &scene->targetPosition.v, &scene->sandyPosition.v);
        sceVu0Normalize(&direction, &scene->toTarget);
        sceVu0ScaleVector(&direction, &direction, MsGetChrWidth(scene->sandy.id) * 3.0f);
        sceVu0SubVector(&scene->toTarget, &scene->toTarget, &direction);

        ego_bg_val_init(&g_bg_light, &g_effect_root);
        g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 0.5f;
        g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = 0.5f;
        ego_bg_val_start_fade(&g_bg_light, 0, 0.03f);

        ego_se_init(&scene->sound, &g_scene_root, &g_root_mat, &scene->sandyPosition, g_effect_oef2, RAZZIA_SE_START);
        ego_se_start(&scene->sound, 0);
        razzia_sandy_anim_start(&scene->motion, &scene->sandy);
        scene->state = RAZZIA_SCENE_START_AURAS;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case RAZZIA_SCENE_START_AURAS:
        razzia_lance_aura_start(&scene->auras[0], &scene->lanceEnds[0].base, 0);
        razzia_lance_aura_start(&scene->auras[1], &scene->lanceEnds[1].base, 1);
        scene->timer = 45;
        scene->motion.state = RAZZIA_MOTION_PLAY_B8;
        scene->state++;
        /* fallthrough */
    case RAZZIA_SCENE_WAIT_SLASH:
        if (scene->timer <= 0) {
            scene->state = RAZZIA_SCENE_SLASH;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case RAZZIA_SCENE_SLASH:
        /* does the target fly? */
        flag = ego_chr_is_flying(scene->targets.slots[0].character.id);
        razzia_lance_trail_start(&scene->trails[0], &scene->lanceEnds[0].base, 0);
        razzia_lance_trail_start(&scene->trails[1], &scene->lanceEnds[1].base, 1);
        razzia_slash_ring_start(&scene->ring, &scene->sandyTransform);
        razzia_slash_arc_start(&scene->arcs[0], &scene->sandyTransform, &scene->targetPosition, 0, flag);
        razzia_slash_arc_start(&scene->arcs[1], &scene->sandyTransform, &scene->targetPosition, 1, flag);
        razzia_target_hit_start(&scene->hit, &scene->targets.slots[0].character, &scene->sandy, flag);
        scene->motion.state = RAZZIA_MOTION_PLAY_BA;
        scene->timer = 60;
        scene->state++;
        /* fallthrough */
    case RAZZIA_SCENE_WAIT_HIT:
        if (scene->timer <= 0) {
            scene->state = RAZZIA_SCENE_WAIT_BRIGHTEN;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case RAZZIA_SCENE_WAIT_BRIGHTEN:
        scene->timer = 0;
        scene->state = RAZZIA_SCENE_BRIGHTEN;
        /* fallthrough */
    case RAZZIA_SCENE_BRIGHTEN:
        if (scene->timer <= 0) {
            g_bg_light.factors[0] = g_bg_light.factors[1] = g_bg_light.factors[2] = g_bg_light.factors[3] = 1.0f;
            g_bg_light.color[0] = g_bg_light.color[1] = g_bg_light.color[2] = 1.0f;
            ego_bg_val_start_fade_with_threshold(&g_bg_light, 0, 0.02f, 1.0f);
            scene->state = RAZZIA_SCENE_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case RAZZIA_SCENE_END:
        flag = scene->motion.state & RAZZIA_MOTION_FINISHED;
        if (flag) {
            ego_task_unlink(call->task);
        }
        break;
    }

    scene->timer--;
    scene->frame++;
}
