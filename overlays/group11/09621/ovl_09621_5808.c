#include "jecht_shot.h"
#include "vector_ops.h"
#include "vu0.h"

extern float g_neg_zero;
extern EgoCam *g_ego_cam;

extern void op_et_tex_load_triger(int);
extern void MsCameraSetScrDpt(int, float);
extern signed char MsEffectGetTargetFlag(unsigned char);
extern int Sg_EnFocus(int);
extern int Sg_SetFocus(int, int);

/* Camera of Jecht Shot. */
void jecht_shot_camera_task(EgoTaskCall *call)
{
    EgoFloat4 v;
    JechtShotCamera *shot = call->context;

again:
    switch (shot->state) {
    case JECHT_CAMERA_SETUP:
        op_et_tex_load_triger(0);
        ego_vec_init(&shot->body, &g_precam_scene_root);
        ego_chr_get_pos(shot->actor, &shot->body.v);
        shot->body.v.w = 1.0f;
        ego_ivec_init(&shot->bodyRotation, &g_precam_scene_root);
        shot->bodyRotation.v.x = 0;
        shot->bodyRotation.v.y = 0x10000;
        shot->bodyRotation.v.z = 0;
        ego_std_mat_init(&shot->bodyFrame, &g_precam_scene_root, &g_root_mat, &shot->body, &shot->bodyRotation,
                         &g_ego_unit_scale);
        ego_vec_init(&shot->focus, &g_precam_scene_root);
        shot->focus.v.w = 1.0f;
        ego_ivec_init(&shot->rotation, &g_precam_scene_root);
        ego_std_mat_init(&shot->frame, &g_precam_scene_root, &shot->bodyFrame, &shot->focus, &shot->rotation,
                         &g_ego_unit_scale);
        shot->frame.order = 4;
        ego_rt_pos2_init(&shot->eye, &g_precam_scene_root, &shot->bodyFrame);
        ego_rt_pos2_init(&shot->target, &g_precam_scene_root, &shot->frame);
        ego_cam_init_no_pause(&shot->camera, &g_precam_scene_root, 600.0f);
        g_ego_cam = &shot->camera;
        ego_cam_set_target_damp(&shot->camera, 0.0f);
        ego_cam_set_eye_damp(&shot->camera, 0.0f);
        ego_cam_set_eye_src(&shot->camera, &shot->eye.node);
        ego_cam_set_target_src(&shot->camera, &shot->target.node);
        shot->state = JECHT_CAMERA_OPENING;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case JECHT_CAMERA_OPENING:
        shot->focus.v.x = g_neg_zero;
        shot->focus.v.y = -25.0f;
        shot->focus.v.z = -12.0f;
        shot->eye.translation[0] = shot->focus.v.x;
        shot->eye.translation[1] = shot->focus.v.y;
        shot->eye.translation[2] = shot->focus.v.z;
        shot->rotation.v.x = 0x3400;
        shot->rotation.v.y = -0x1000;
        shot->rotation.v.z = 0;
        shot->base = -40.0f;
        shot->speed = -30.0f;
        shot->turn = 2048.0f;
        shot->target.translation[0] = 0.0f;
        shot->target.translation[1] = 0.0f;
        shot->target.translation[2] = shot->base;
        g_screen_blur.fade.currentColor[3] = 0.0f;
        g_screen_blur.fade.targetColor[3] = 70.0f;
        g_screen_blur.fade.currentScalar = 0.8f;
        g_screen_blur.fade.targetScalar = 0.9f;
        g_screen_blur.position = &shot->eye.node;
        ego_blur_start_fade(&g_screen_blur, 0, 0.1f, 1.0f);
        shot->timer = 29;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_OPENING_MOVES:
        shot->target.translation[2] = shot->base + shot->speed;
        shot->rotation.v.y = -(int)(4096.0f - (2048.0f - shot->turn));
        shot->speed *= 0.9f;
        shot->turn *= 0.9f;
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_EFFECT;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_EFFECT:
        g_screen_blur.fade.currentColor[3] = 0.0f;
        g_screen_blur.fade.targetColor[3] = 0.0f;
        ego_blur_start_fade(&g_screen_blur, 0, 1.0f, 1.0f);
        shot->focus.v.x = -15.0f;
        shot->focus.v.y = 25.7f;
        shot->focus.v.z = -57.0f;
        shot->rotation.v.x = -0x400;
        shot->rotation.v.y = -0x3000;
        shot->rotation.v.z = 0;
        shot->target.translation[0] = 0.0f;
        shot->target.translation[1] = 0.0f;
        shot->target.translation[2] = -124.0f;
        Sg_EnFocus(1);
        Sg_SetFocus(0, 0x5000);
        Sg_SetFocus(1, 0x1D000);
        ego_cam_set_roll(&shot->camera, 0x600);
        shot->timer = 140;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_EFFECT_TURNS:
        shot->rotation.v.y += 0x10;
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_BURST;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_BURST:
        ego_cam_set_roll(&shot->camera, 0);
        Sg_EnFocus(0);
        shot->focus.v.x = 5.0f;
        shot->focus.v.y = -30.0f;
        shot->focus.v.z = -3.0f;
        shot->eye.translation[0] = shot->focus.v.x;
        shot->eye.translation[1] = shot->focus.v.y;
        shot->eye.translation[2] = shot->focus.v.z;
        shot->rotation.v.x = -0x400;
        shot->rotation.v.y = 0;
        shot->rotation.v.z = 0;
        shot->base = -20.0f;
        shot->target.translation[0] = 0.0f;
        shot->target.translation[1] = 0.0f;
        shot->target.translation[2] = shot->base;
        shot->speed = -80.0f;
        shot->timer = 180;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_BURST_MOVES:
        shot->target.translation[2] = shot->base + (-80.0f - shot->speed);
        shot->rotation.v.y -= 8;
        shot->speed *= 0.97f;
        if (shot->timer <= 0) {
            shot->timer = 70;
            shot->base = shot->target.translation[2];
            shot->speed = 250.0f;
            shot->state++;
        }
        break;
    case JECHT_CAMERA_BURST_MOVES_FAST:
        shot->speed *= 0.95f;
        shot->rotation.v.y -= 0x40;
        shot->target.translation[2] = shot->base - (250.0f - shot->speed);
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_METEOR;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_METEOR:
        MsCameraSetScrDpt(shot->camera.id, 300.0f);
        ego_cam_start_depth_ramp_apply(&shot->camera, 300.0f, 0.0f, 0);
        g_screen_blur.fade.currentColor[3] = 60.0f;
        g_screen_blur.fade.targetColor[3] = 0.0f;
        g_screen_blur.fade.currentScalar = 1.0f;
        g_screen_blur.fade.targetScalar = 1.0f;
        ego_blur_start_fade(&g_screen_blur, 0, 1.0f, 1.0f);
        sceVu0CopyVector(&shot->focus.v, &g_meteor_pos);
        shot->rotation.v.x = -0x2400;
        shot->rotation.v.y = 0;
        shot->rotation.v.z = 0;
        shot->target.translation[0] = 50.0f;
        shot->target.translation[1] = -50.0f;
        shot->target.translation[2] = 500.0f;
        ego_vec_init(&shot->flarePosition, &g_precam_scene_root);
        ego_rt_pos2_visit(&shot->target, g_ego_visit_mark + 1);
        sceVu0CopyVector(&shot->flarePosition.v, &shot->target.node.v);
        shot->flareScale.v.x = 1.0f;
        shot->flareScale.v.y = 1.0f;
        shot->flareScale.v.z = 1.0f;
        shot->flareScale.v.w = 0.28f;
        ego_vec_init(&shot->flareScale, &g_precam_scene_root);
        shot->flareScale.v.x = 1.0f;
        shot->flareScale.v.y = 1.0f;
        shot->flareScale.v.z = 1.0f;
        shot->flareScale.v.w = 0.28f;
        ego_std_mat_init(&shot->flareFrame, &g_precam_scene_root, &g_root_mat, &shot->flarePosition, &g_root_rot,
                         &shot->flareScale);
        ego_part_init(&shot->flare, &g_effect_root, &shot->flareFrame, g_particle_cfg, &g_particle_heap_mgr, 3);
        shot->timer = 50;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_METEOR_FALLS:
        if (shot->timer <= 0) {
            screen_shake_start(shot->shake, 4.0f, 8.0f, 4.0f, 8.0f, 0.0f, 1.0f, 35.0f, 0);
            shot->timer = 70;
            shot->state++;
        }
        v.x = 0.0f;
        v.y = 100.0f;
        v.z = -20.0f;
        v.w = 0.0f;
        sceVu0ApplyMatrix(&v, shot->frame.mA0, &v);
        sceVu0AddVector(shot->eye.translation, &g_meteor_pos, &v);
        break;
    case JECHT_CAMERA_METEOR_SHAKES:
        if (shot->timer < 41) {
            screen_shake_start(shot->shake, 4.0f, 8.0f, 4.0f, 8.0f, 1.0f, 0.0f, 30.0f, 0);
            shot->state++;
        }
        /* fallthrough */
    case JECHT_CAMERA_METEOR_SHAKE_FADES:
        v.x = 0.0f;
        v.y = 100.0f;
        v.z = -20.0f;
        v.w = 0.0f;
        sceVu0ApplyMatrix(&v, shot->frame.mA0, &v);
        sceVu0AddVector(shot->eye.translation, &g_meteor_pos, &v);
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_ABOVE_CASTER;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_ABOVE_CASTER:
        MsCameraSetScrDpt(shot->camera.id, 380.0f);
        ego_cam_start_depth_ramp_apply(&shot->camera, 380.0f, 0.0f, 0);
        shot->focus.v.x = 0.0f;
        shot->focus.v.y = -250.0f;
        shot->focus.v.z = 0.0f;
        shot->eye.translation[0] = shot->focus.v.x;
        shot->eye.translation[1] = shot->focus.v.y;
        shot->eye.translation[2] = shot->focus.v.z;
        shot->rotation.v.x = 0x1000;
        shot->rotation.v.y = 0x1000;
        shot->rotation.v.z = 0;
        shot->base = -50.0f;
        shot->target.translation[0] = 0.0f;
        shot->target.translation[1] = 0.0f;
        shot->target.translation[2] = shot->base;
        shot->speed = -3.0f;
        shot->timer = 40;
        shot->state++;
        ego_se_init(&shot->sound, &g_scene_root, &g_root_mat, &g_root_pos, g_tex_se_oef2, 2);
        shot->sound.flags |= 6;
        ego_se_start(&shot->sound, 0);
        /* fallthrough */
    case JECHT_CAMERA_ABOVE_FREE_FLARE:
        if (shot->timer < 40) {
            ego_part_free(&shot->flare);
            ego_part_stop(&shot->flare);
            shot->state++;
        }
        /* fallthrough */
    case JECHT_CAMERA_ABOVE_MOVES:
        shot->base += shot->speed;
        shot->target.translation[2] = shot->base;
        shot->speed *= 0.98f;
        if (shot->timer <= 0) {
            ego_cam_start_depth_ramp_apply(&shot->camera, 600.0f, 0.95f, 0);
            shot->timer = 40;
            shot->state++;
            shot->turnX = 0;
            shot->turnY = 0;
        }
        break;
    case JECHT_CAMERA_ABOVE_TURNS:
        shot->base += shot->speed;
        shot->target.translation[2] = shot->base;
        shot->speed *= 0.98f;
        shot->turnX += 0x10;
        shot->rotation.v.x += shot->turnX;
        if (shot->rotation.v.x >= 0x2E00) {
            shot->rotation.v.x = 0x2E00;
        }
        shot->turnY += 4;
        shot->rotation.v.y -= shot->turnY;
        if (shot->rotation.v.y <= 0x600) {
            shot->rotation.v.y = 0x600;
        }
        if (shot->timer <= 0) {
            shot->timer = 30;
            shot->base = shot->target.translation[2];
            shot->state++;
            shot->speed = 250.0f;
            shot->turn = -shot->speed;
        }
        break;
    case JECHT_CAMERA_ABOVE_MOVES_FAST:
        shot->rotation.v.x += 0x100;
        if (shot->rotation.v.x >= 0x2E00) {
            shot->rotation.v.x = 0x2E00;
        }
        shot->rotation.v.y -= 0x40;
        if (shot->rotation.v.y <= 0x600) {
            shot->rotation.v.y = 0x600;
        }
        shot->turn *= 0.9f;
        shot->target.translation[2] = shot->base - (shot->speed + shot->turn);
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_TARGETS;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_TARGETS:
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = -280.0f;
        v.w = 0.0f;
        sceVu0ApplyMatrix(&v, shot->frame.mA0, &v);
        sceVu0AddVector(&shot->focus.v, &shot->focus.v, &v);
        sceVu0AddVector(shot->eye.translation, shot->eye.translation, &v);
        shot->target.translation[2] -= -280.0f;
        {
            int index = 0;

            {
                /* Center of all characters that are hit; only the sum is taken relative to `base`. */
                struct { EgoFloat4 position, sum, base; } c, *p = &c;
                EgoFloat4 *center = &shot->center, *sum;
                float inverse;
                int count, bits;

                vec_copy(&c.base, &g_root_pos.v);
                c.sum.x = 0.0f;
                c.sum.y = 0.0f;
                c.sum.z = 0.0f;
                p->sum.w = 1.0f;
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
        sceVu0SubVector(&shot->center, &shot->center, &shot->bodyFrame.mA0[3]);
        shot->center.w = 1.0f;
        sceVu0SubVector(&shot->way, &shot->focus.v, &shot->center);
        shot->base = 1.0f;
        shot->turnX = 0;
        shot->timer = 290;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_TARGETS_APPROACH:
        shot->base -= 0.005f;
        if (shot->base <= 0.0f) {
            shot->base = 0.0f;
            shot->state++;
        }
        sceVu0ScaleVector(&v, &shot->way, shot->base);
        sceVu0AddVector(&shot->focus.v, &shot->center, &v);
        sceVu0CopyVector(shot->eye.translation, &shot->focus.v);
        /* fallthrough */
    case JECHT_CAMERA_TARGETS_TURNS:
        shot->turnX += 3;
        if (shot->turnX >= 0x80) {
            shot->turnX = 0x80;
        }
        shot->rotation.v.y += shot->turnX;
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_CASTER;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_CASTER:
        g_screen_blur.fade.currentColor[3] = 0.0f;
        g_screen_blur.fade.targetColor[3] = 0.0f;
        ego_blur_start_fade(&g_screen_blur, 0, 1.0f, 1.0f);
        shot->focus.v.x = 0.0f;
        shot->focus.v.y = -80.0f;
        shot->focus.v.z = 0.0f;
        shot->eye.translation[0] = shot->focus.v.x;
        shot->eye.translation[1] = shot->focus.v.y;
        shot->eye.translation[2] = shot->focus.v.z;
        shot->rotation.v.x = 0;
        shot->rotation.v.y = 0x3600;
        shot->rotation.v.z = -0x2400;
        shot->target.translation[0] = 0.0f;
        shot->target.translation[1] = 0.0f;
        shot->target.translation[2] = -200.0f;
        ego_chr_set_hide(shot->actor, 0);
        shot->timer = 90;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_CASTER_HOLDS:
        if (shot->timer <= 0) {
            shot->state = JECHT_CAMERA_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CAMERA_END:
        shot->timer = 0;
        shot->state++;
        /* fallthrough */
    case JECHT_CAMERA_END_FREE:
        if (shot->timer <= 0) {
            ego_cam_detach(&shot->camera);
            ego_cam_free(&shot->camera);
            ego_task_unlink(call->task);
        }
        break;
    }
    sceVu0CopyVector(&g_camera_focus, &shot->eye.node.v);
    shot->timer--;
}
