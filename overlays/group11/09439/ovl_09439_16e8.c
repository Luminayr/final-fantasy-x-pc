/* Effect 09439 (Dragon Fang): the two tasks of the scene and the functions for its script. The particle of the slam
 * starts at the caster with sound, a flash and the motion for good or bad input; if the input was good, the map goes
 * dark. Then the bursts follow, one per target and 8 to 10 frames apart, each with a screen shake and the damage;
 * they are larger and shake more if the input was good, and the light comes back. */
#include "p8_motion.h"
#include "effect_script.h"
#include "scene.h"

#include "ovl_resident.h"
#include "externs.h"
#include "vu0.h"
#include "p8_api.h"
#include "color_flash.h"
extern int g_caster_motion_seq_done;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern struct Oef2Hdr g_effect_oef2_data;
extern P8SeqCmd g_slam_sound_cmds[];
extern P8SeqCmd g_hit_success_sound_cmds[];
extern P8SeqCmd g_hit_miss_sound_cmds[];
extern const P8MotCmd g_slam_success_motion_cmds[];
extern const P8MotCmd g_slam_miss_motion_cmds[];
extern P8Targets g_targets;

void effect_overdrive_slot_reset(void);

void effect_clear_pause(void);

void dragon_fang_script_task(P8Task *task)
{
    SceneWork_09439 *work = g_scene_work;
    int scriptDone = effect_script_run(&g_scene_script);

    if (Sg_GetPause() == 0) {
        int motionDone = effect_motion_seq_update(&g_caster_motion_seq);
        if (scriptDone != 0 && motionDone != 0) {
            work->ready = 1;
            effect_clear_pause();
            effect_task_free(task);
        }
    }
}

void dragon_fang_particle_task(P8Task *task)
{
    SceneWork_09439 *work = g_scene_work;
    int finished;

    if (Sg_GetPause() == 0) {
        finished = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    } else {
        finished = 0;
    }
    if (finished == 1 && work->ready == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void dragon_fang_init_state(void)
{
    SceneWork_09439 *work = g_scene_work;

    effect_target_get_pos(-1, work->origin, 0);
    work->yaw = effect_target_get_yaw(-1);
    work->ready = 0;
    work->characterKey = -1;
    g_caster_motion_seq_done = 1;
    effect_overdrive_slot_reset();
}

void effect_clear_pause(void)
{
    Sg_SetPause(0);
}

void dragon_fang_afterimage_start(void)
{
    SceneWork_09439 *work = g_scene_work;

    work->characterKey = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}

void dragon_fang_slam_start(void)
{
    SceneWork_09439 *work = g_scene_work;
    P8PObj *slam = &work->objects[4];
    u8 *attachment;
    ColorTrack *color;

    particle_mgr_start(&g_particle_mgr, slam, 4, 0.05f, 8, 0, 0);
    MMI_COPY_VEC_A3(slam->trans.f, work->origin);
    slam->rot.v.y = work->yaw;
    slam->trans.v.y -= 0.5f;
    slam->offset.v.x = -1.7f;
    slam->offset.v.z = -10.0f;
    attachment = work->attachment;
    effect_sound_seq_init(attachment, &g_effect_oef2_data, g_slam_sound_cmds);
    slam->attachment = attachment;
    color = &work->color;
    set_flash(color, 0x80, 0x80, 0, 8);
    effect_color_flash_start(color, 0x14);
    if (g_limit_mode == 0) {
        effect_motion_seq_init(-1, &g_caster_motion_seq, g_slam_miss_motion_cmds);
    } else {
        P8Fade *fade;
        effect_motion_seq_init(-1, &g_caster_motion_seq, g_slam_success_motion_cmds);
        fade = &work->tracks[0];
        effect_screen_fade_gray_start(fade, 1.0f, 0.5f, 0x14, 8);
        fade->end[0] = 0.6f;
    }
}

void dragon_fang_vibrate_play(void)
{
    if (g_limit_mode != 0) {
        effect_vibrate_stream_play(&g_effect_oef2_data, 0, 0);
    } else {
        effect_vibrate_stream_play(&g_effect_oef2_data, 0, 1);
    }
}

void dragon_fang_target_bursts_start(void)
{
    u8 hits[16];
    P8SeqCmd *soundCmds;
    SceneWork_09439 *work = g_scene_work;
    P8PObj *object = &work->objects[6];
    TargetTrack *track = work->targets;
    int delay = 0;
    int i;

    effect_targets_pick_weighted_hits(hits);
    soundCmds = (g_limit_mode != 0) ? g_hit_success_sound_cmds : g_hit_miss_sound_cmds;
    for (i = 0; i < g_targets.count; i++) {
        u8 id = hits[i];
        u8 *attachment;
        /* particles 2 and 3 are for targets on the ground, 0 and 1 for flying ones; the first of each for good
         * input */
        if (effect_target_is_flying(id) == 0) {
            int effectId;
            float scale;
            if (g_limit_mode != 0) {
                effectId = 2;
                scale = 0.14f;
            } else {
                effectId = 3;
                scale = 0.09f;
            }
            particle_mgr_start(&g_particle_mgr, object, effectId, scale, delay, 0, particle_apply_damage);
            effect_target_get_pos(id, object->trans.f, 6);
            object->trans.v.y -= 0.5f;
        } else {
            particle_mgr_start(&g_particle_mgr, object, g_limit_mode == 0, 0.09f, delay, 0, particle_apply_damage);
            effect_target_get_pos(id, object->trans.f, 4);
        }
        object->rot.v.y = work->yaw;
        object->param.chr = effect_target_get_chr_id(id);
        attachment = work->targetAttachments[i];
        effect_sound_seq_init(attachment, &g_effect_oef2_data, soundCmds);
        object->attachment = attachment;
        object++;
        if (g_limit_mode != 0) {
            effect_screen_shake_start(track, 0x1E);
            track->start[0] = 1.0f;
            track->start[1] = 0.5f;
            track->end[0] = 4.0f;
            track->end[1] = 2.0f;
        } else {
            effect_screen_shake_start(track, 0x14);
            track->start[0] = 0.5f;
            track->start[1] = 0.25f;
            track->end[0] = 2.0f;
            track->end[1] = 1.0f;
        }
        track->delay = delay;
        track->start[2] = 0.0f;
        track->end[2] = 0.0f;
        track->flags |= 3;
        delay += 8 + (rand() % 3);
        track++;
    }
    if (g_limit_mode != 0) {
        effect_screen_fade_gray_start(&work->tracks[1], 0.5f, 1.0f, 0x1E, 0x3C);
        work->tracks[1].start[0] = 0.6f;
    }
}

void dragon_fang_afterimage_fade(void)
{
    SceneWork_09439 *work = g_scene_work;

    op_et_weapon_afterimage_fade(work->characterKey);
    work->characterKey = -1;
}
