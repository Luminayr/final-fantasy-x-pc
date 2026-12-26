/* Overlay 09441: Tornado, starts the fall of the targets: from 200 above the height that the wind has lifted them to,
 * down to their own places in 30 frames, each after its own delay. Particles, sound and a shake follow at the impact; a
 * target that cannot jump only gets a particle and the hit. */
#include "scene.h"

#include "ovl_resident.h"
#include "externs.h"
#include "vu0.h"
#include "p8_api.h"
extern u8 g_target_impact_sound_cmds[];
extern s32 g_limit_mode;

void tornado_targets_drop_start(void) {
    float targetPos[4];
    SceneWork_09441 *work = g_scene;
    TargetTrack *track = work->tracks;
    TargetMotion_09441 *motion = work->motion;
    s32 count;
    s32 i;
    P8Task *task;

    effect_task_free(work->motionTask);
    count = g_targets.count;

    for (i = 0; i < count; i++, motion++) {
        s32 randomDelay;
        P8PObj *object;
        /* 200 units higher than it is now, above its own place, turned by chance */
        effect_target_get_pos(i, targetPos, 3);
        motion->position[0] = targetPos[0];
        motion->position[1] -= 200.0f;
        motion->position[2] = targetPos[2];
        motion->rotation[0] = op_random(3.1415927f);
        motion->rotation[1] = op_random(3.1415927f);
        motion->rotation[2] = 0;
        motion->scale[0] = 1.0f;
        motion->scale[1] = 1.0f;
        motion->scale[2] = 1.0f;
        effect_target_make_scale_rot_mtx(i, motion->matrix, motion->rotation);

        motion->matrix[3][0] = motion->position[0];
        motion->matrix[3][1] = motion->position[1];
        motion->matrix[3][2] = motion->position[2];
        /* straight down in 30 frames, after a delay of 20 to 30 */
        motion->startRadius = 0.0f;
        motion->endRadius = 0.0f;
        motion->velocity[0] = 0.0f;
        motion->velocity[1] = -((motion->position[1] - targetPos[1]) / 30.0f);
        motion->velocity[2] = 0.0f;
        motion->velocity[3] = 0.0f;
        motion->acceleration[0] = 0.0f;
        motion->acceleration[1] = 0.0f;
        motion->acceleration[2] = 0.0f;
        motion->acceleration[3] = 0.0f;

        randomDelay = rand() % 11;
        motion->frames = 30;
        motion->delay = randomDelay + 20;

        /* The impact with its sound and the hit, 2 frames before the target is down; the shake begins when it is. */
        if (effect_target_can_jump(i) == 1) {
            u8 *attachment;
            s32 limitMode;
            object = &work->impacts[i];

            particle_mgr_start(&g_particle_mgr, object, TORNADO_PARTICLE_IMPACT, 0.3f, randomDelay + 48, 0,
                               tornado_target_hit_cb);
            {
                float *translation = object->trans.f;
                MMI_COPY_VEC_A3(translation, targetPos);
            }
            object->trans.v.y -= 1.0f;
            object->rot.v.y = work->targetYaw;
            object->param.chr = effect_target_get_chr_id(i);

            attachment = work->attachments[i];
            effect_sound_seq_init(attachment, &g_effect_oef2_data, g_target_impact_sound_cmds);
            limitMode = g_limit_mode;
            object->attachment = attachment;

            /* in the limit mode one more particle, which follows the target */
            if (limitMode != 0) {
                float yaw;
                object = &work->followers[i];
                particle_mgr_start(&g_particle_mgr, object, TORNADO_PARTICLE_AT_TARGET, 0.3f, 20, 0, 0);
                yaw = work->targetYaw;
                object->param.chr = i;
                object->on_tick = tornado_target_track_pos;
                object->rot.v.y = yaw;
            }

            effect_screen_shake_start(track, 15);
            track->start[0] = 2.0f;
            track->start[1] = 1.0f;
            track->start[2] = 0;
            track->end[0] = 2.0f;
            track->end[1] = 1.0f;
            track->end[2] = 0;
            track->delay = randomDelay + 50;
            track->flags |= 3;
            track++;
            effect_target_set_shadow(i, -1);
        } else {
            /* a target that cannot jump: only a particle at its place with the hit after 20 frames, of size 0 outside
             * of the limit mode */
            object = &work->followers[i];
            if (g_limit_mode != 0) {
                particle_mgr_start(&g_particle_mgr, object, TORNADO_PARTICLE_AT_TARGET, 0.3f, 0, 20,
                                   tornado_target_hit_cb);
            } else {
                particle_mgr_start(&g_particle_mgr, object, TORNADO_PARTICLE_AT_TARGET, 0.0f, 0, 20,
                                   tornado_target_hit_cb);
            }
            effect_target_get_pos(i, object->trans.f, 4);
            object->rot.v.y = work->targetYaw;
            object->param.chr = effect_target_get_chr_id(i);
        }
    }

    task = effect_task_alloc(tornado_targets_drop_task);
    task->group = 1;
    effect_task_enqueue(task);
    work->motionTask = task;
    /* after 30 frames the picture gets its light back */
    effect_screen_fade_gray_start(&work->effects[1], 0.5f, 1.0f, 20, 30);
}
