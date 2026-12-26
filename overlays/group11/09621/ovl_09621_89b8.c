/* Effect 09621 (Ultimate Jecht Shot): the task that directs the scene, started by jecht_shot_init. It starts the
 * tasks for the motions of the caster, a burst, the meteor and the motions of each target; the camera has its own
 * task in ovl_09621_5808.c. The meteor falls towards the caster, stays at a bone of the caster, flies to the center
 * of the targets and breaks into 20 pieces. The damage comes at the end. */
#include "jecht_shot.h"
#include "vector_ops.h"
#include "ovl_resident.h"
#include "ffx/oef2.h"

extern JechtShotCamera g_camera_task;

extern void op_et_tex_load_triger(int);
extern int op_oef2_tex_clut_cue_check(int);
extern void EgoNdPart_set_active(void *);
extern void jecht_shot_impact_burst_start(ImpactBurst *, EgoStdMat *, EgoVec *);
extern void jecht_shot_target_hit_start(TargetHit *, EgoChr *);
extern void jecht_shot_caster_motion_start(CasterMotion *, EgoChr *, EgoStdMat *);
extern void jecht_shot_meteor_start(Meteor *, EgoStdMat *, EgoStdMat *, ScreenShake *);

static __inline__ void ego_part_set_active(EgoNdPart *part, int active)
{
    EgoPartControl args;
    args.obj = part;
    args.val = active;
    EgoNdPart_set_active(&args);
}

/* Scene of Jecht Shot. */
void jecht_shot_scene_task(EgoTaskCall *call)
{
    EgoFloat4 v;
    JechtShot *scene = call->context;
    int i;

again:
    switch (scene->state) {
    case JECHT_SCENE_SETUP:
        ego_tgts_init(&scene->targets, &g_scene_root, g_caster_id, 0, 0);
        ego_vec_init(&scene->bodyPosition, &g_scene_root);
        ego_chr_get_pos(scene->actor, &scene->bodyPosition.v);
        scene->bodyPosition.v.w = 1.0f;
        ego_ivec_init(&scene->bodyRotation, &g_scene_root);
        scene->bodyRotation.v.x = 0;
        scene->bodyRotation.v.y = 0x10000;
        scene->bodyRotation.v.z = 0;
        ego_vec_init(&scene->bodyScale, &g_scene_root);
        ego_chr_get_scale(scene->actor, &scene->bodyScale.v);
        ego_std_mat_init(&scene->bodyFrame, &g_scene_root, &g_root_mat, &scene->bodyPosition, &scene->bodyRotation,
                         &scene->bodyScale);
        ego_chr_set_org_mtx(scene->actor, &scene->bodyFrame);
        ego_bone_mat_init(&scene->handBone, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
        scene->handBone.chr = scene->actor->chr;
        scene->handBone.bone = 70;
        ego_flash_init(&scene->flash, &g_effect_root);
        jecht_shot_caster_motion_start(&scene->motion, scene->actor, &scene->bodyFrame);
        scene->state = JECHT_SCENE_SETUP_EYE_GLOWS;
        ego_se_init(&scene->sound, &g_scene_root, &g_root_mat, &g_root_pos, g_tex_se_oef2, 0);
        scene->sound.flags |= 6;
        ego_se_start(&scene->sound, 0);
        break;
    case JECHT_SCENE_SETUP_EYE_GLOWS:
        ego_bone_mat_init(&scene->headBone, &g_scene_root, &g_root_pos, &g_root_rot, &g_ego_unit_scale);
        scene->headBone.chr = scene->actor->chr;
        scene->headBone.bone = 12;
        ego_rt_pos2_init(&scene->left, &g_scene_root, &scene->headBone.base);
        scene->left.translation[0] = 1.65f;
        scene->left.translation[1] = -0.14f;
        scene->left.translation[2] = -0.4f;
        ego_rt_pos2_init(&scene->right, &g_scene_root, &scene->headBone.base);
        scene->right.translation[0] = 1.65f;
        scene->right.translation[1] = -0.14f;
        scene->right.translation[2] = 0.4f;
        ego_vec_init(&scene->eyeScale, &g_scene_root);
        scene->eyeScale.v.x = 1.0f;
        scene->eyeScale.v.y = 1.0f;
        scene->eyeScale.v.z = 1.0f;
        scene->eyeScale.v.w = 0.05f;
        ego_std_mat_init(&scene->leftFrame, &g_scene_root, &g_root_mat, &scene->left.node, &g_root_rot,
                         &scene->eyeScale);
        ego_part_init(&scene->leftGlow, &g_effect_root, &scene->leftFrame, g_particle_cfg, &g_particle_heap_mgr, 6);
        ego_std_mat_init(&scene->rightFrame, &g_scene_root, &g_root_mat, &scene->right.node, &g_root_rot,
                         &scene->eyeScale);
        ego_part_init(&scene->rightGlow, &g_effect_root, &scene->rightFrame, g_particle_cfg, &g_particle_heap_mgr, 6);
        scene->state = JECHT_SCENE_WAIT_EFFECT;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case JECHT_SCENE_WAIT_EFFECT:
        scene->timer = 110;
        scene->state++;
        /* fallthrough */
    case JECHT_SCENE_START_EFFECT:
        if (scene->timer <= 0) {
            ego_vec_init(&scene->position, &g_scene_root);
            scene->position.v.x = -15.0f;
            scene->position.v.y = 19.7f;
            scene->position.v.z = -57.0f;
            scene->position.v.w = 1.0f;
            ego_vec_init(&scene->scale, &g_scene_root);
            scene->scale.v.x = 1.0f;
            scene->scale.v.y = 1.0f;
            scene->scale.v.z = 1.0f;
            scene->scale.v.w = 6.0f;
            ego_std_mat_init(&scene->effectFrame, &g_scene_root, &scene->bodyFrame, &scene->position, &g_root_rot,
                             &scene->scale);
            ego_part_init(&scene->effect, &g_effect_root, &scene->effectFrame, g_particle_cfg, &g_particle_heap_mgr, 7);
            ego_bg_val_l_init(&scene->light, &g_effect_root);
            screen_shake_start(scene->shake, 1.0f, 2.0f, 4.0f, 8.0f, 1.0f, 0.0f, 15.0f, 0);
            scene->state = JECHT_SCENE_WAIT_BURST;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_SCENE_WAIT_BURST:
        scene->timer = 60;
        scene->state++;
        /* fallthrough */
    case 41:
        scene->state++;
        break;
    case JECHT_SCENE_START_BURST:
        if (scene->timer <= 0) {
            scene->position.v.x = 5.0f;
            scene->position.v.y = -30.0f;
            scene->position.v.z = -3.0f;
            scene->position.v.w = 1.0f;
            jecht_shot_impact_burst_start(&scene->burst, &scene->bodyFrame, &scene->position);
            scene->state = JECHT_SCENE_WAIT_FLASH;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_SCENE_WAIT_FLASH:
        scene->timer = 177;
        scene->state++;
        /* fallthrough */
    case JECHT_SCENE_START_FLASH:
        if (scene->timer <= 0) {
            scene->flash.current.r = scene->flash.current.g = scene->flash.current.b = scene->flash.current.a = 0.0f;
            scene->flash.target.r = scene->flash.target.g = scene->flash.target.b = scene->flash.target.a = 255.0f;
            ego_flash_start_fade(&scene->flash, 0.2f, 1);
            scene->timer = 4;
            scene->state++;
        }
        break;
    case JECHT_SCENE_START_METEOR:
        if (scene->timer <= 0) {
            MsSetChrVisible(21, 0);
            MsSetChrVisible(22, 0);
            scene->flash.target.r = scene->flash.target.g = scene->flash.target.b = scene->flash.target.a = 0.0f;
            ego_flash_start_fade_and_detach(&scene->flash, 1.0f / 15.0f, 1);
            scene->light.targetScale.x = scene->light.targetScale.y = scene->light.targetScale.z =
                scene->light.targetFogScale.x = scene->light.targetFogScale.y = scene->light.targetFogScale.z =
                    scene->light.targetFogScale.w = 0.0f;
            ego_bg_val_l_start_fade(&scene->light, 0, 1.0f);
            scene->scale.v.x = 1.0f;
            scene->scale.v.y = 1.0f;
            scene->scale.v.z = 1.0f;
            scene->scale.v.w = 0.36f;
            scene->effectFrame.parent = &g_root_mat;
            scene->effectFrame.n0 = &g_root_pos;
            if (!(scene->effect.flags & 4)) {
                ego_part_free(&scene->effect);
            }
            ego_part_stop(&scene->effect);
            ego_part_init(&scene->effect, &g_effect_root, &scene->effectFrame, g_particle_cfg, &g_particle_heap_mgr, 3);
            jecht_shot_meteor_start(&scene->meteor, &scene->handBone.base, &scene->bodyFrame, scene->shake);
            scene->state = JECHT_SCENE_HIDE_EFFECT;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_SCENE_HIDE_EFFECT:
        if (g_camera_task.state >= JECHT_CAMERA_METEOR) {
            ego_part_set_active(&scene->effect, 0);
            scene->state++;
        }
        break;
    case JECHT_SCENE_SHOW_EFFECT:
        if (g_camera_task.state >= JECHT_CAMERA_ABOVE_CASTER) {
            ego_part_set_active(&scene->effect, 1);
            scene->state = JECHT_SCENE_WAIT_IMPACT;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_SCENE_WAIT_IMPACT:
        scene->timer = 125;
        scene->state++;
        /* fallthrough */
    case 61:
        if (scene->timer < 11) {
            scene->state++;
        }
        break;
    case JECHT_SCENE_IMPACT:
        if (scene->timer <= 0) {
            {
                int index;

                {
                    /* Center of all characters that are hit; only the sum is taken relative to `base`. */
                    struct { EgoFloat4 position, sum, base; } c, *p = &c;
                    EgoFloat4 *center = &scene->position.v, *sum;
                    float inverse;
                    int count, bits;

                    count = 0;
                    index = 0;
                    vec_copy(&c.base, &g_root_pos.v);
                    c.sum.x = 0.0f;
                    c.sum.y = 0.0f;
                    c.sum.z = 0.0f;
                    p->sum.w = 1.0f;
                    for (; index < g_target_count; index++) {
                        if (MsEffectGetTargetFlag(g_target_ids[index])) {
                            chr_get_btl_pos(g_target_ids[index], &c.position);
                            OVL_VEC3_SUB(&c.position, &c.position, &c.base);
                            sum = &c.sum;
                            OVL_VEC3_ADD(sum, sum, &c.position);
                            count++;
                        }
                    }
                    sum = &c.sum;
                    inverse = 1.0f / count;
                    OVL_VEC3_SCALE_KEEP_F(&c.position, sum, inverse, bits);
                    OVL_VEC3_ADD(center, &c.base, &c.position);
                    center->w = 1.0f;
                }
            }
            scene->scale.v.x = 1.0f;
            scene->scale.v.y = 1.0f;
            scene->scale.v.z = 1.0f;
            scene->scale.v.w = 0.7f / 25.0f;
            scene->effectFrame.n0 = &scene->position;
            if (!(scene->effect.flags & 4)) {
                ego_part_free(&scene->effect);
            }
            ego_part_stop(&scene->effect);
            ego_part_init(&scene->effect, &g_effect_root, &scene->effectFrame, g_particle_cfg, &g_particle_heap_mgr, 8);
            op_oef2_tex_clut_cue_multi(g_tex_se_oef2, 21, 25, OEF2_USER_EGO);
            v.x = 200.0f;
            v.y = 200.0f;
            v.z = 200.0f;
            v.w = 128.0f;
            ego_bg_val_l_start_color_fade(&scene->light, &v, 0.02f, 0);
            for (i = 0; i < scene->targets.count; i++) {
                jecht_shot_target_hit_start(&scene->hits[i], &scene->targets.chrs[i]);
            }
            scene->timer = 90;
            scene->state++;
        }
        break;
    case JECHT_SCENE_SECOND_IMPACT:
        if (scene->timer <= 0) {
            if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
                ego_bg_val_l_start_color_fade(&scene->light, &v, 1.0f, 1);
                scene->leftFrame.n0 = &scene->position;
                scene->eyeScale.v.x = 1.0f;
                scene->eyeScale.v.y = 1.0f;
                scene->eyeScale.v.z = 1.0f;
                scene->eyeScale.v.w = 0.07f;
                scene->leftFrame.n2->v.w *= 0.9f * 0.8f;
                if (!(scene->leftGlow.flags & 4)) {
                    ego_part_free(&scene->leftGlow);
                }
                ego_part_stop(&scene->leftGlow);
                ego_part_init(&scene->leftGlow, &g_effect_root, &scene->leftFrame, g_particle_cfg, &g_particle_heap_mgr,
                              12);
                ego_se_init(&scene->finish, &g_scene_root, &g_root_mat, &g_root_pos, g_tex_se_oef2, 3);
                scene->finish.flags |= 6;
                ego_se_start(&scene->finish, 0);
                for (i = 0; i < scene->targets.count; i++) {
                    scene->hits[i].state = JECHT_HIT_SECOND;
                }
                scene->timer = 62;
                scene->state++;
            }
        }
        break;
    case JECHT_SCENE_SECOND_IMPACT_ENDS:
        if (scene->timer <= 0) {
            if (!(scene->leftGlow.flags & 4)) {
                ego_part_free(&scene->leftGlow);
            }
            ego_part_stop(&scene->leftGlow);
            op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1, OEF2_USER_EGO);
            scene->state++;
        }
        break;
    case JECHT_SCENE_DAMAGE:
        if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
            scene->eyeScale.v.w = 0.05f;
            ego_part_init(&scene->leftGlow, &g_effect_root, &scene->leftFrame, g_particle_cfg, &g_particle_heap_mgr, 0);
            for (i = 0; i < scene->targets.count; i++) {
                scene->hits[i].state = JECHT_HIT_DAMAGE;
            }
            scene->timer = 90;
            scene->state++;
        }
        break;
    case JECHT_SCENE_WAIT_END:
        if (scene->timer <= 0) {
            scene->state = JECHT_SCENE_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_SCENE_END:
        scene->light.targetScale.x = scene->light.targetScale.y = scene->light.targetScale.z =
            scene->light.targetFogScale.x = scene->light.targetFogScale.y = scene->light.targetFogScale.z = 1.0f;
        scene->light.targetScale.w = scene->light.targetFogScale.w = 1.0f;
        ego_bg_val_l_start_fade_with_threshold(&scene->light, 0, 0.05f, 1.0f);
        scene->state++;
        break;
    case JECHT_SCENE_END_FREE:
        if (scene->motion.state == JECHT_TASK_FINISHED && scene->meteor.state == JECHT_TASK_FINISHED && (scene->leftGlow.flags & 4)) {
            ego_tgts_detach(&scene->targets);
            ego_tgts_free(&scene->targets);
            ego_task_unlink(call->task);
            op_et_tex_load_triger(1);
            ego_blur_detach(&g_screen_blur);
            ego_blur_free(&g_screen_blur);
        }
        break;
    }
    if (scene->state >= JECHT_SCENE_WAIT_IMPACT && scene->state < JECHT_SCENE_END) {
        sceVu0CopyVector(&scene->position.v, &g_camera_focus);
    }
    scene->time++;
    scene->timer--;
}
