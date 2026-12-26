/* Overlay 09491: Spiral Cut under water, small steps that the script calls: the way to the target and back, the hit
 * with flash and sound, and the end of the afterimage of the weapon. */
#include "common.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "externs.h"
#include "scene.h"
#include "p8_api.h"

extern u8 g_impact_success_sound_cmds[];
extern u8 g_impact_miss_sound_cmds[];

void spiral_cut_uw_approach_start(void)
{
    float rotation[4];
    float offset[4];
    SpiralCutWork *work = g_scene_work;

    effect_target_get_pos(0, &work->approach, 0);
    rotation[0] = 0.0f;
    rotation[1] = effect_target_get_yaw(-1);
    rotation[2] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = effect_target_get_width(0) + 3.0f;
    vec3_add_rotated_offset(rotation, &work->approach, offset);

    copy_vec(&work->pathStart, &work->origin);
    copy_vec(&work->pathEnd, &work->approach);
    work->pathFrames = work->pathDuration = 30;
    work->afterimage = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
    effect_screen_fade_gray_start(&work->fades[0], 1.0f, 0.5f, 20, 0);
}

void spiral_cut_uw_move_update(void)
{
    float pos[4];
    SpiralCutWork *work = g_scene_work;
    float t;
    int i;

    if (work->pathFrames > 0) {
        work->pathFrames--;
    }
    t = (float)work->pathFrames / (float)work->pathDuration;
    for (i = 0; i < 3; i++) {
        float distance = work->pathEnd.f[i] - work->pathStart.f[i];
        pos[i] = work->pathStart.f[i] + curve_blend_5pt(distance, distance * 0.9f, distance * 0.2f, distance * 0.05f, 0.0f, t);
    }
    effect_target_set_pos(-1, pos);
}

void spiral_cut_uw_impact_start(void)
{
    SpiralCutWork *work = g_scene_work;
    int part;
    u8 *soundCmds;
    P8PObj *particle;
    ColorTrack *flash;

    if (work->success != 0) {
        part = 1;
        soundCmds = g_impact_success_sound_cmds;
    } else {
        part = 3;
        soundCmds = g_impact_miss_sound_cmds;
    }
    particle = &work->particles[part];
    particle_mgr_start(&g_particle_mgr, particle, part, 0.15f, 0, 2, effect_apply_damage_all);
    effect_target_get_pos(0, &particle->trans, 4);
    particle->rot.f[1] = work->yaw;
    effect_sound_seq_init(&work->hitSound, &g_effect_oef2_data, soundCmds);
    particle->attachment = &work->hitSound;

    flash = &work->flash;
    flash->start[0] = flash->start[1] = flash->start[2] = flash->start[3] = 0x80;
    flash->end[2] = flash->end[1] = flash->end[0] = 0x80;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 20);
    effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 30, 35);
}

void spiral_cut_uw_return_start(void)
{
    SpiralCutWork *work = g_scene_work;

    copy_vec(&work->pathStart, &work->approach);
    copy_vec(&work->pathEnd, &work->origin);
    work->pathFrames = work->pathDuration = 30;
}

void spiral_cut_afterimage_fade(void)
{
    SpiralCutWork *work = g_scene_work;

    op_et_weapon_afterimage_fade(work->afterimage);
    work->afterimage = -1;
}
