/* Effect 09657 (Thor's Hammer, underwater version of 09208): scene task that steers the tasks for the caster motions, the
 * camera and the lightning arcs. A charge builds up at bone 114 of the caster, then arcs run from there to the middle
 * of the targets, and a strike, a blur and a white flash follow. After the flash all targets take the damage at once.
 * In one battle scene the first target is moved by 80 units along z, until the strike is over. */
#include "ffx/oef2.h"
#include "controller.h"
#include "thors_hammer_steps.h"
#include "ego_objects.h"
#include "ovl_resident.h"
#include "externs.h"
#include "thors_hammer_particles.h"

typedef struct {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1C[0x0C];
    s32 totalFrames;            /* 0x28 */
    s32 stateFrames;            /* 0x2C */
    EgoFloat4 chrPos;           /* 0x30 position to restore */
    EgoFloat4 groupCenter;      /* 0x40 the same of the target group */
} ThorsHammerScene;

/* Lightning along the arcs. */
typedef struct {
    EgoTask task;
    u32 state;
} ShortArcs;

struct Pool;

extern struct Oef2Hdr *g_effect_oef2;
extern s32 g_caster_part_bones[2];               /* bones of the hands */
extern ParticlePathTiming g_main_arc_path_params;
extern ParticlePathTiming g_extra_arc_path_params;
extern s32 g_caster_id;                  /* battle id of the caster */
extern u8 g_target_ids;
extern EgoVec g_root_pos;               /* origin */
extern EgoStdMat g_root_mat;            /* world */
extern EgoNode g_effect_root;
extern struct Pool g_main_arc_pool;
extern struct Pool g_extra_arc_pool;
extern ParticleNode g_main_arc;
extern ParticleNode g_extra_arcs;
extern LinkedEffectNode g_arc_targets[2];
extern ParticleTracker g_arc_trackers[2];
extern EgoBoneMat g_caster_bone_mat;
extern BlurNode g_screen_blur;
extern ColorTransition g_screen_flash;
extern EgoChr g_summoner_ego_chr;
extern SceneTranslation g_arc_origin_pos;
extern SceneTranslation g_arc_waypoint_pos;
extern EgoVec g_scene_vecs[10];           /* positions and scales */
extern EgoIVec g_scene_rots[2];
extern EgoStdMat g_scene_mats[8];
extern EgoNdPart g_scene_parts[6];
extern EgoSe g_scene_ses[3];
extern ShortArcs g_arcs_task;
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;

extern int MsSetChrPos(int, EgoFloat4 *);
extern void MsEffectEndMotion(s32, s32);
extern int MsGetSummonerNum(int);

extern void thors_hammer_short_arcs_start(ShortArcs *, ParticleNode *, ParticleNode *, LinkedEffectNode *,
                                          LinkedEffectNode *, ParticleTracker *);

void thors_hammer_uw_scene_task(EgoTaskCall *call)
{
    EgoFloat4 matrix[4]; /* DEBT(PADDING): nothing uses these 80 bytes; dark_ixion_summon_scene_task (09614) has the same two here */
    EgoFloat4 position;
    EgoStdMat *impactMat = &g_scene_mats[5];
    EgoVec *chargeScale = &g_scene_vecs[0];
    BlurNode *blur = &g_screen_blur;
    TargetGroup *targets = &g_target_group;
    struct Pool *pool = &g_main_arc_pool;
    EgoVec *leftPos = &g_scene_vecs[5];
    EgoNdPart *impactPart = &g_scene_parts[5];
    EgoVec *handScale = &g_scene_vecs[7];
    ThorsHammerScene *scene = call->context;
    EgoVec *burstScale = &g_scene_vecs[3];
    EgoVec *rightPos = &g_scene_vecs[6];
    EgoIVec *casterRot = &g_scene_rots[0];
    EgoStdMat *chargeMat = &g_scene_mats[0];
    ColorTransition *flash = &g_screen_flash;
    EgoStdMat *leftMat = &g_scene_mats[3];
    EgoStdMat *rightMat = &g_scene_mats[4];
    EgoChr *summoner = &g_summoner_ego_chr;
    EgoNdPart *chargePart = &g_scene_parts[0];
    ParticleNode *arc = &g_main_arc;
    EgoVec *impactScale = &g_scene_vecs[8];
    EgoNdPart *burstPart = &g_scene_parts[2];
    ParticleNode *thinArcs = &g_extra_arcs;
    struct Pool *thinPool = &g_extra_arc_pool;
    EgoVec *groupPos = &g_target_group_pos;
    EgoNdPart *rightPart = &g_scene_parts[4];
    ParticleTracker *head = &g_arc_trackers[0];
    EgoChr *caster = &g_caster_ego_chr;
    ModelLight *light = &g_bg_light;
    EgoStdMat *glowMat = &g_scene_mats[1];
    EgoVec *glowScale = &g_scene_vecs[1];
    EgoBoneMat *bone = &g_caster_bone_mat;
    EgoNdPart *leftPart = &g_scene_parts[3];
    SceneTranslation *hammerPos = &g_arc_origin_pos;
    EgoStdMat *burstMat = &g_scene_mats[2];
    LinkedEffectNode *lastTarget = &g_arc_targets[1];
    EgoVec *burstPos = &g_scene_vecs[2];
    SceneTranslation *bonePoint = &g_arc_waypoint_pos;
    ParticleTracker *cameraHead = &g_arc_trackers[1];
    LinkedEffectNode *firstTarget = &g_arc_targets[0];
    ParticlePathTiming *timing = &g_main_arc_path_params;
    ParticlePathTiming *thinTiming = &g_extra_arc_path_params;

retry:
    switch (scene->state) {
    case THOR_SCENE_START:
        if (MsGetSummonerNum(g_caster_id) == 0xFF) {
            ego_chr_init(summoner, &g_scene_root, 1, 0);
        } else {
            ego_chr_init(summoner, &g_scene_root, MsGetSummonerNum(g_caster_id), 0);
        }
        {
            EgoFloat4 pos;
            EgoFloat4 offset;

            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = 0.0f;
            offset.w = 0.0f;
            MsGetChrPos(g_target_ids, &scene->chrPos.x);
            sceVu0CopyVector(&scene->groupCenter, &targets->center.v);
            if (MsGetBattleScene() == 0x01590000) {
                offset.z += 80.0f;
                sceVu0AddVector(&pos, &scene->chrPos, &offset);
                MsSetChrPos(g_target_ids, &pos);
                sceVu0AddVector(&targets->center.v, &targets->center.v, &offset);
            }
        }
        scene->state = THOR_SCENE_SETUP_ARCS;
        /* fallthrough */
    case THOR_SCENE_SETUP_ARCS:
        ego_bone_mat_init(bone, &g_precam_scene_root, &g_root_pos, casterRot, &g_ego_unit_scale);
        bone->chr = caster->chr;
        bone->bone = THOR_HAMMER_BONE;
        ego_rt_pos2_init(hammerPos, &g_precam_scene_root, &bone->base);
        hammerPos->translation[0] = -0.25f;
        hammerPos->translation[1] = 4.0f;
        hammerPos->translation[2] = -0.1f;
        ego_th_tgt_init(firstTarget, &g_scene_root, groupPos, 0);
        ego_th_tgt_init(lastTarget, &g_scene_root, &bonePoint->node, firstTarget);
        KeThResHd_Init(pool, 1, 96);
        KeThResHd_Init(thinPool, 4, 64);
        ego_th_cst_init(arc, &g_effect_root, lastTarget, &hammerPos->node, pool, timing, bone);
        ego_th_cst_init(thinArcs, &g_effect_root, lastTarget, &hammerPos->node, thinPool, thinTiming, bone);
        ego_th_line_init(head, &g_effect_root, arc);
        ego_th_line_init(cameraHead, &g_effect_root, arc);
        thors_hammer_short_arcs_start(&g_arcs_task, arc, thinArcs, firstTarget, lastTarget, head);
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_SETUP_CHARGE:
        ego_vec_init(chargeScale, &g_scene_root);
        chargeScale->v.x = 1.0f;
        chargeScale->v.y = 1.0f;
        chargeScale->v.z = 1.0f;
        chargeScale->v.w = 0.080000006f;
        ego_std_mat_init(chargeMat, &g_scene_root, &g_root_mat, &hammerPos->node, casterRot, chargeScale);
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_SETUP_RIGHT_HAND:
        ego_vec_init(handScale, &g_scene_root);
        handScale->v.x = 1.0f;
        handScale->v.y = 1.0f;
        handScale->v.z = 1.0f;
        handScale->v.w = 0.05f;
        ego_vec_init(rightPos, &g_scene_root);
        ego_chr_get_bone_pos(caster, g_caster_part_bones[1], &rightPos->v);
        rightPos->v.w = 1.0f;
        ego_std_mat_init(rightMat, &g_scene_root, &g_root_mat, rightPos, casterRot, handScale);
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_SETUP_LEFT_HAND:
        ego_vec_init(leftPos, &g_scene_root);
        ego_chr_get_bone_pos(caster, g_caster_part_bones[0], &leftPos->v);
        leftPos->v.w = 1.0f;
        ego_std_mat_init(leftMat, &g_scene_root, &g_root_mat, leftPos, casterRot, handScale);
        scene->state = THOR_SCENE_GLOW;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case THOR_SCENE_GLOW:
        scene->stateFrames = 0;
        scene->state = 21;
        /* fallthrough */
    case 21:
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_SETUP_GLOW:
        ego_vec_init(glowScale, &g_scene_root);
        glowScale->v.x = 1.0f;
        glowScale->v.y = 1.0f;
        glowScale->v.z = 1.0f;
        glowScale->v.w = 0.03f;
        ego_std_mat_init(glowMat, &g_scene_root, &g_root_mat, &hammerPos->node, casterRot, glowScale);
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case 23:
        scene->state++;
        /* fallthrough */
    case 24:
        scene->state = THOR_SCENE_BURST;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case THOR_SCENE_BURST:
        scene->stateFrames = 0;
        scene->state = 31;
        /* fallthrough */
    case 31:
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_START_BURST:
        ego_flash_init(flash, &g_effect_root);
        flash->current.r = flash->current.g = flash->current.b = 255.0f;
        flash->current.a = 128.0f;
        flash->target.r = flash->target.g = flash->target.b = 255.0f;
        flash->target.a = 0.0f;
        ego_vec_init(burstPos, &g_scene_root);
        sceVu0CopyVector(&burstPos->v, &hammerPos->node.v);
        ego_vec_init(burstScale, &g_scene_root);
        burstScale->v.x = 1.0f;
        burstScale->v.y = 1.0f;
        burstScale->v.z = 1.0f;
        burstScale->v.w = 0.048f;
        ego_std_mat_init(burstMat, &g_scene_root, &g_root_mat, &hammerPos->node, casterRot, burstScale);
        ego_part_init(burstPart, &g_effect_root, burstMat, g_particle_cfg, &g_particle_heap_mgr,
                      THOR_PARTICLE_CHARGE_BURST);
        g_arcs_task.state = 10;
        handScale->v.x = 1.0f;
        handScale->v.y = 1.0f;
        handScale->v.z = 1.0f;
        handScale->v.w = 0.4f;
        leftMat->n0 = &hammerPos->node;
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case 33:
        scene->state = THOR_SCENE_BALL;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case THOR_SCENE_BALL:
        ego_vec_init(impactScale, &g_scene_root);
        impactScale->v.x = 1.0f;
        impactScale->v.y = 1.0f;
        impactScale->v.z = 1.0f;
        impactScale->v.w = 0.12f;
        ego_std_mat_init(impactMat, &g_scene_root, &g_root_mat, groupPos, casterRot, impactScale);
        ego_std_mat_visit(impactMat, 0xFF);
        ego_part_init(impactPart, &g_effect_root, impactMat, g_particle_cfg, &g_particle_heap_mgr,
                      THOR_PARTICLE_BALL);
        g_caster_task.state = THOR_CASTER_KEEP_MOTION;
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case 41:
        scene->state++;
        /* fallthrough */
    case 42:
        scene->state++;
        /* fallthrough */
    case THOR_SCENE_TURN_TARGETS:
        scene->stateFrames = 0;
        scene->state++;
        /* fallthrough */
    case 44:
        scene->state = THOR_SCENE_CHARGE;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case THOR_SCENE_CHARGE:
        scene->state = THOR_SCENE_START_CHARGE;
        /* fallthrough */
    case THOR_SCENE_START_CHARGE:
        TkSetVibrateStream(7, 1, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
        chargeScale->v.x = 1.0f;
        chargeScale->v.y = 1.0f;
        chargeScale->v.z = 1.0f;
        chargeScale->v.w = 0.0385f;
        ego_part_init(chargePart, &g_effect_root, chargeMat, g_particle_cfg, &g_particle_heap_mgr,
                      THOR_PARTICLE_CHARGE);
        ego_se_init(&g_scene_ses[0], &g_scene_root, &g_root_mat, &hammerPos->node, g_effect_oef2, THOR_SE_CHARGE);
        ego_se_start(&g_scene_ses[0], 0);
        scene->stateFrames = 0;
        scene->state++;
        break;
    case THOR_SCENE_CHARGE_WAITS:
        if (burstScale->v.w > 0.03f) {
            burstScale->v.w -= 0.001f;
        }
        if (scene->stateFrames >= 67) {
            g_caster_task.state = THOR_CASTER_PLAY_BD;
            g_arcs_task.state = THOR_ARCS_RELEASE;
            g_camera_task.state = THOR_CAMERA_FOLLOW_LIGHTNING;
            handScale->v.x = 1.0f;
            handScale->v.y = 1.0f;
            handScale->v.z = 1.0f;
            handScale->v.w = 0.044999998f;
            rightMat->n0 = (EgoVec *)head;
            ego_part_stop(rightPart);
            ego_part_init(rightPart, &g_effect_root, rightMat, g_particle_cfg, &g_particle_heap_mgr,
                          THOR_PARTICLE_LIGHTNING_HEAD);
            ego_se_init(&g_scene_ses[2], &g_scene_root, &g_root_mat, (EgoVec *)head, g_effect_oef2, THOR_SE_LIGHTNING);
            ego_se_start(&g_scene_ses[2], 0);
            scene->state++;
        }
        break;
    case THOR_SCENE_LIGHTNING_RUNS:
        if (head->flags & 1) {
            ego_part_free(rightPart);
            ego_part_stop(rightPart);
            ego_std_mat_detach(rightMat);
            ego_std_mat_free(rightMat);
            scene->state = THOR_SCENE_STRIKE;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case THOR_SCENE_STRIKE:
        scene->state = THOR_SCENE_START_STRIKE;
        /* fallthrough */
    case THOR_SCENE_START_STRIKE:
        handScale->v.x = 1.0f;
        handScale->v.y = 1.0f;
        handScale->v.z = 1.0f;
        handScale->v.w = 0.28f;
        sceVu0CopyVector(&leftPos->v, head->position);
        leftMat->n0 = leftPos;
        ego_part_stop(leftPart);
        ego_part_init(leftPart, &g_effect_root, leftMat, g_particle_cfg, &g_particle_heap_mgr, THOR_PARTICLE_STRIKE);
        ego_se_init(&g_scene_ses[1], &g_scene_root, leftMat, &g_root_pos, g_effect_oef2, THOR_SE_STRIKE);
        ego_se_start(&g_scene_ses[1], 0);
        scene->stateFrames = 0;
        scene->state++;
        break;
    case THOR_SCENE_STRIKE_BLUR:
        if (scene->stateFrames >= 8) {
            ego_blur_init(blur, &g_effect_root, leftPos, &g_root_mat);
            initBlurFade(blur);
            ego_blur_start_fade(blur, 0, 1.0f / 29.0f, 1.0f / 29.0f);
            scene->stateFrames = 0;
            scene->state++;
        }
        /* fallthrough */
    case THOR_SCENE_STRIKE_FLASH:
        if (scene->stateFrames >= 30) {
            flash->current.r = flash->current.g = flash->current.b = 255.0f;
            flash->current.a = 0.0f;
            flash->target.r = flash->target.g = flash->target.b = 255.0f;
            flash->target.a = 128.0f;
            ego_flash_start_fade_and_detach(flash, 1.0f / 30.0f, 1);
            scene->state++;
        }
        break;
    case THOR_SCENE_STRIKE_ENDS:
        if (scene->stateFrames >= 58) {
            MsSetChrPos(g_target_ids, &scene->chrPos);
            sceVu0CopyVector(&targets->center.v, &scene->groupCenter);
            ego_part_free(burstPart);
            ego_part_stop(burstPart);
            scene->state = THOR_SCENE_SHOW_TARGETS;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case THOR_SCENE_SHOW_TARGETS:
        MsEffectEndMotion(caster->id, 0);
        g_camera_task.state = THOR_CAMERA_TARGETS;
        scene->stateFrames = 0;
        scene->state++;
        break;
    case THOR_SCENE_FREE_ARCS:
        if (scene->stateFrames > 0) {
            ego_node_detach(&blur->node);
            ego_node_free(&blur->node);
            ego_part_free(impactPart);
            ego_part_stop(impactPart);
            ego_part_free(leftPart);
            ego_part_stop(leftPart);
            ego_th_line_detach(head);
            ego_th_line_free(head);
            ego_th_line_detach(cameraHead);
            ego_th_line_free(cameraHead);
            ego_th_cst_detach(arc);
            ego_th_cst_free(arc);
            ego_th_cst_detach(thinArcs);
            ego_th_cst_free(thinArcs);
            ego_th_tgt_detach(firstTarget);
            ego_th_tgt_free(firstTarget);
            ego_th_tgt_detach(lastTarget);
            ego_th_tgt_free(lastTarget);
            scene->state++;
        }
        break;
    case THOR_SCENE_FLASH_FADES:
        if (scene->stateFrames >= 2) {
            flash->current.r = flash->current.g = flash->current.b = 255.0f;
            flash->current.a = 128.0f;
            flash->target.r = flash->target.g = flash->target.b = 255.0f;
            flash->target.a = 0.0f;
            ego_flash_start_fade_and_detach(flash, 0.1f, 1);
            MsSetDamage(g_caster_id, -5, 0);
            light->factors[0] = light->factors[1] = light->factors[2] = light->factors[3] = 1.0f;
            light->color[0] = light->color[1] = light->color[2] = 1.0f;
            ego_bg_val_start_fade_with_threshold(light, 0, 0.02f, 1.0f);
            scene->state++;
        }
        break;
    case THOR_SCENE_UW_WAIT_END:
        if (scene->stateFrames >= 50) {
            scene->state = THOR_SCENE_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case THOR_SCENE_END:
        g_caster_task.state = THOR_CASTER_END;
        g_arcs_task.state = THOR_ARCS_END;
        g_camera_task.state = THOR_CAMERA_END;
        ego_chr_detach(summoner);
        ego_chr_restore(summoner);
        ego_task_unlink(call->task);
        break;
    }

    scene->stateFrames++;
    scene->totalFrames++;
}
