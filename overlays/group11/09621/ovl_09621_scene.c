#include "jecht_shot.h"
#include "vector_ops.h"
#include "vu0.h"
#include "ovl_resident.h"

extern void jecht_shot_debris_piece_start(DebrisPiece *, EgoChr *, int, EgoFloat4 *, EgoFloat4 *);

void jecht_shot_meteor_task(EgoTaskCall *call)
{
    EgoFloat4 v;
    Meteor *meteor = call->context;
    int i;

again:
    switch (meteor->state) {
    case JECHT_METEOR_WAIT:
        meteor->timer = 67;
        meteor->state++;
        /* fallthrough */
    case JECHT_METEOR_SETUP_GLOW:
        if (meteor->timer > 0) {
            break;
        }
        ego_rt_pos2_init(&meteor->center, &g_scene_root, &meteor->tracking.base);
        meteor->center.translation[0] = 0.0f;
        meteor->center.translation[1] = 0.0f;
        meteor->center.translation[2] = 0.0f;
        ego_ivec_init(&meteor->rotation, &g_scene_root);
        meteor->rotation.v.x = meteor->sourceRotation.v.x;
        meteor->rotation.v.y = meteor->sourceRotation.v.y + 0x4000;
        meteor->rotation.v.z = meteor->sourceRotation.v.z;
        ego_std_mat_init(&meteor->transforms[0], &g_scene_root, &g_root_mat, &meteor->center.node, &meteor->rotation, &g_ego_unit_scale);
        meteor->transforms[0].order = meteor->tracking.base.order;
        ego_vec_init(&meteor->initialScale, &g_scene_root);
        meteor->initialScale.v.x = 1.0f;
        meteor->initialScale.v.y = 1.0f;
        meteor->initialScale.v.z = 1.0f;
        meteor->initialScale.v.w = 0.1f;
        ego_std_mat_init(&meteor->transforms[3], &g_scene_root, &g_root_mat, &meteor->center.node, &g_root_rot,
                         &meteor->initialScale);
        ego_part_init(&meteor->parts[2], &g_effect_root, &meteor->transforms[3], g_particle_cfg, &g_particle_heap_mgr,
                      2);
        ego_se_init(&meteor->sound, &g_scene_root, &g_root_mat, &meteor->center.node, g_tex_se_oef2, 1);
        ego_se_start(&meteor->sound, 0);
        meteor->timer = 30;
        meteor->state++;
        break;
    case JECHT_METEOR_WAIT_FALL:
        if (meteor->timer <= 0) {
            meteor->state = JECHT_METEOR_FALL;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case JECHT_METEOR_FALL:
        ego_vec_init(&meteor->offset, &g_scene_root);
        meteor->offset.v.x = 0.0f;
        meteor->offset.v.y = 0.0f;
        meteor->offset.v.z = 0.0f;
        meteor->offset.v.w = 1.0f;
        ego_vec_init(&meteor->scale, &g_scene_root);
        meteor->scale.v.x = 1.0f;
        meteor->scale.v.y = 1.0f;
        meteor->scale.v.z = 1.0f;
        meteor->scale.v.w = 0.5f;
        ego_std_mat_init(&meteor->transforms[1], &g_scene_root, &meteor->transforms[0], &meteor->offset, &g_root_rot,
                         &meteor->scale);
        meteor->transforms[1].order = meteor->transforms[0].order;
        ego_part_init(&meteor->parts[0], &g_effect_root, &meteor->transforms[1], g_particle_cfg, &g_particle_heap_mgr,
                      1);
        ego_chr_set_transparent(&meteor->model, 1.0f, 10);
        meteor->modelSize = meteor->modelScale.v.w;
        meteor->glowSize = meteor->scale.v.w;
        meteor->modelScale.v.w = 0.0f;
        meteor->scale.v.w = 0.0f;
        meteor->progress = 0.0f;
        meteor->speed = 0.0f;
        meteor->accel = 0.0f;
        meteor->size = 0.0f;
        meteor->sizeSpeed = 0.0f;
        meteor->sizeAccel = 0.0f;
        meteor->state++;
        /* fallthrough */
    case JECHT_METEOR_FALLS_GROWS:
        meteor->accel += 0.00001f;
        meteor->speed += meteor->accel;
        meteor->progress += meteor->speed;
        sceVu0SubVector(&v, &meteor->target, &meteor->start);
        sceVu0ScaleVector(&v, &v, meteor->progress);
        v.w = 0.0f;
        sceVu0AddVector(&meteor->tracking.position, &meteor->start, &v);
        sceVu0CopyVector(&g_meteor_pos, &meteor->tracking.position);
        meteor->sizeAccel += 0.00004f;
        meteor->sizeSpeed += meteor->sizeAccel;
        meteor->size += meteor->sizeSpeed;
        if (meteor->size >= 1.0f) {
            meteor->state++;
            meteor->size = 1.0f;
        }
        meteor->modelScale.v.w = meteor->modelSize * meteor->size;
        meteor->scale.v.w = meteor->glowSize * meteor->size;
        break;
    case JECHT_METEOR_FALLS:
        meteor->progress += meteor->speed;
        sceVu0SubVector(&v, &meteor->target, &meteor->start);
        sceVu0ScaleVector(&v, &v, meteor->progress);
        v.w = 0.0f;
        sceVu0AddVector(&meteor->tracking.position, &meteor->start, &v);
        sceVu0CopyVector(&g_meteor_pos, &meteor->tracking.position);
        if (meteor->progress >= 1.0f) {
            v.x = 1.0f;
            v.y = 1.0f;
            v.z = 1.0f;
            v.w = 0.0f;
            ego_part_start_color_fade(&meteor->parts[0], &v, 10);
            sceVu0CopyVector(&meteor->tracking.position, &meteor->target);
            meteor->state = JECHT_METEOR_AT_CASTER;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case JECHT_METEOR_AT_CASTER:
        ego_mov_mat_set_parent(&meteor->tracking, meteor->hand, 0.25f);
        ego_vec_init(&meteor->endOffset, &g_scene_root);
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = -100.0f;
        v.w = 0.0f;
        sceVu0ApplyMatrix(&v, meteor->transforms[1].mA0, &v);
        sceVu0AddVector(&meteor->endOffset.v, &meteor->center.node.v, &v);
        ego_vec_init(&meteor->endScale, &g_scene_root);
        meteor->endScale.v.x = 1.0f;
        meteor->endScale.v.y = 1.0f;
        meteor->endScale.v.z = 1.0f;
        meteor->endScale.v.w = 0.1f;
        ego_std_mat_init(&meteor->transforms[2], &g_scene_root, &g_root_mat, &meteor->endOffset, &meteor->rotation,
                         &meteor->endScale);
        ego_part_init(&meteor->parts[1], &g_effect_root, &meteor->transforms[2], g_particle_cfg, &g_particle_heap_mgr,
                      10);
        screen_shake_start(meteor->shake, 3.0f, 8.0f, 3.0f, 8.0f, 1.0f, 1.0f, 15.0f, 0);
        meteor->timer = 30;
        meteor->state++;
        /* fallthrough */
    case JECHT_METEOR_CHANGE_GLOW:
        if (meteor->timer < 11) {
            ego_part_free(&meteor->parts[0]);
            ego_part_stop(&meteor->parts[0]);
            meteor->initialScale.v.x = 1.0f;
            meteor->initialScale.v.y = 1.0f;
            meteor->initialScale.v.z = 1.0f;
            meteor->initialScale.v.w = 0.1f;
            if (!(meteor->parts[2].flags & 4)) {
                ego_part_free(&meteor->parts[2]);
            }
            ego_part_stop(&meteor->parts[2]);
            ego_part_init(&meteor->parts[2], &g_effect_root, &meteor->transforms[3], g_particle_cfg,
                          &g_particle_heap_mgr, 11);
            meteor->state++;
        }
        /* fallthrough */
    case JECHT_METEOR_SPIN_SLOWS:
        meteor->spin.v.z = (int)((float)meteor->spin.v.z * 0.93f);
        if (meteor->spin.v.z >= -32) {
            meteor->spin.v.z = 0;
            meteor->state++;
        }
        break;
    case JECHT_METEOR_SPIN_STOPPED:
        if (meteor->timer <= 0) {
            meteor->state = JECHT_METEOR_WAIT_FADE;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case JECHT_METEOR_WAIT_FADE:
        meteor->timer = 31;
        meteor->state = JECHT_METEOR_FADE_GLOW;
        /* fallthrough */
    case JECHT_METEOR_FADE_GLOW:
        if (meteor->timer < 11) {
            v.x = 1.0f;
            v.y = 1.0f;
            v.z = 1.0f;
            v.w = 0.0f;
            ego_part_start_color_fade(&meteor->parts[2], &v, 10);
            meteor->state++;
        }
        break;
    case JECHT_METEOR_FREE_GLOW:
        if (meteor->timer <= 0) {
            ego_part_free(&meteor->parts[2]);
            ego_part_stop(&meteor->parts[2]);
            meteor->state = JECHT_METEOR_LEAVE_CASTER;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case JECHT_METEOR_LEAVE_CASTER:
        ego_mov_mat_set_parent(&meteor->tracking, &g_root_mat, 1.0f);
        ego_mov_mat_visit(&meteor->tracking, g_ego_visit_mark);
        sceVu0CopyVector(&meteor->endOffset.v, &meteor->center.node.v);
        meteor->endScale.v.x = 1.0f;
        meteor->endScale.v.y = 1.0f;
        meteor->endScale.v.z = 1.0f;
        meteor->endScale.v.w = 0.1f;
        meteor->rotation.v.x = 0x3000;
        meteor->rotation.v.y = 0x1000;
        meteor->rotation.v.z = 0;
        meteor->transforms[2].order = 1;
        if (!(meteor->parts[1].flags & 4)) {
            ego_part_free(&meteor->parts[1]);
        }
        ego_part_stop(&meteor->parts[1]);
        {
            int index = 0;

            ego_part_init(&meteor->parts[1], &g_effect_root, &meteor->transforms[2], g_particle_cfg,
                          &g_particle_heap_mgr, 9);
            sceVu0CopyVector(&meteor->start, &meteor->tracking.position);
            {
                /* Center of all characters that are hit; only the sum is taken relative to `base`. */
                struct { EgoFloat4 position, sum, base; } c, *p = &c;
                EgoFloat4 *center = &v, *sum;
                float inverse;
                int count, bits;

                vec_copy(&c.base, &g_root_pos.v);
                p->sum.w = 1.0f;
                c.sum.x = 0.0f;
                c.sum.y = 0.0f;
                c.sum.z = 0.0f;
                count = 0;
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
        sceVu0SubVector(&meteor->target, &v, &meteor->start);
        meteor->progress = 0.0f;
        meteor->state++;
        break;
    case JECHT_METEOR_FLIES_TO_TARGETS:
        meteor->progress += 0.1f;
        sceVu0ScaleVector(&v, &meteor->target, meteor->progress);
        sceVu0AddVector(&meteor->tracking.position, &meteor->start, &v);
        meteor->tracking.position.w = 1.0f;
        if (meteor->progress >= 0.9f) {
            sceVu0AddVector(&meteor->tracking.position, &meteor->start, &meteor->target);
            meteor->tracking.position.w = 1.0f;
            meteor->state = JECHT_METEOR_BREAK;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case JECHT_METEOR_BREAK:
        if (!(meteor->parts[1].flags & 4)) {
            ego_part_free(&meteor->parts[1]);
        }
        ego_part_stop(&meteor->parts[1]);
        sceVu0CopyMatrix(meteor->matrix, Ch_GetRootGlobalMatrix((Chr *)meteor->model.chr, 0));
        sceVu0ScaleVector(&meteor->matrix[0], &meteor->matrix[0], 62500.0f);
        sceVu0ScaleVector(&meteor->matrix[1], &meteor->matrix[1], 62500.0f);
        sceVu0ScaleVector(&meteor->matrix[2], &meteor->matrix[2], 62500.0f);
        sceVu0InversMatrix(meteor->matrix, meteor->matrix);
        for (i = 0; i < JECHT_DEBRIS_COUNT; i++) {
            jecht_shot_debris_piece_start(&meteor->pieces[i], &meteor->model, i, &meteor->tracking.position,
                                          meteor->matrix);
        }
        screen_shake_start(meteor->shake, 2.0f, 5.0f, 6.0f, 14.0f, 1.0f, 0.0f, 20.0f, 0);
        meteor->state++;
        /* fallthrough */
    case JECHT_METEOR_PIECES_FLY: {
        int finished = JECHT_TASK_FINISHED;

        for (i = 0; i < JECHT_DEBRIS_COUNT; i++) {
            DebrisPiece *piece = &meteor->pieces[i];
            finished &= piece->state;
        }
        if (finished) {
            meteor->state = JECHT_METEOR_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    }

    case JECHT_METEOR_END:
        ego_std_mat_detach(&meteor->transforms[3]);
        ego_std_mat_free(&meteor->transforms[3]);
        ego_std_mat_detach(&meteor->transforms[1]);
        ego_std_mat_free(&meteor->transforms[1]);
        ego_std_mat_detach(&meteor->transforms[0]);
        ego_std_mat_free(&meteor->transforms[0]);
        ego_rt_pos2_detach(&meteor->center);
        ego_rt_pos2_free(&meteor->center);
        ego_node_detach(&meteor->tracking.base.node);
        ego_mov_mat_free(&meteor->tracking);
        ego_chr_detach(&meteor->model);
        ego_chr_restore(&meteor->model);
        Ch_Dispose((Chr *)meteor->model.chr);
        ego_task_unlink(call->task);
        meteor->state = JECHT_TASK_FINISHED;
        break;
    }
    meteor->timer--;
}
