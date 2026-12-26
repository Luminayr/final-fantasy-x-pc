/* Overlay 09494: Blitz Ace under water, small effects of the kick that the script calls: the ball bound to the
 * caster, the speed lines before the camera and the flash at the ball. */
#include "common.h"

#include "p8_math.h"
#include "ovl_resident.h"
#include "scene.h"

extern int g_limit_mode;

extern void Ch_SetDirF(struct Chr *, float);

void blitz_ace_ball_clear_mtx(void)
{
    effect_target_set_org_mtx(1, 0);
}

#include "shared/blitz_ace_place_partner.inc.c"

void blitz_ace_speedlines_update(P8PObj *lines)
{
    float screen_mtx[4][4];
    float camera_mtx[4][4];
    float offset[4];
    float scale;

    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    sceVu0InversMatrix(lines->basis.matrix, camera_mtx);
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 5.0f;
    offset[3] = 1.0f;
    sceVu0ApplyMatrix(&lines->trans, lines->basis.matrix, offset);
    lines->trans.f[3] = 1.0f;
    scale = effect_camera_get_depth_scale() * 0.001f;
    lines->scale.f[3] = scale;
    lines->scale.f[2] = scale;
    lines->scale.f[1] = scale;
    lines->scale.f[0] = scale;
    if (lines->frame >= 0x1C) {
        int color;
        if (lines->param.countdown > 0) {
            lines->param.countdown--;
        }
        color = fade_level(0x1000, 0, lines->param.countdown, 6);
        lines->channels[3] = color;
        lines->channels[2] = color;
        lines->channels[1] = color;
        lines->channels[0] = color;
    }
}

void blitz_ace_uw_kick_pose_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *lines;
    struct Chr *ball;

    copy_vec(&work->casterPosition, &work->origin);
    ball = effect_target_get_handle(1);
    if (work->partnerModel != -1) {
        Ch_BindToElem(ball, 0, 0);
    }
    lines = &work->particles[7];
    Ch_BindToElem(ball, effect_target_get_handle(-1), 0x12);
    particle_mgr_start(&g_particle_mgr, lines, BLITZ_ACE_PARTICLE_SPEEDLINES, 0.001f, 0, 0, 0);
    lines->on_tick = blitz_ace_speedlines_update;
    lines->mode = 2;
    lines->param.countdown = 6;
}

int blitz_ace_is_kick_timed_miss(void)
{
    return g_limit_mode == 0;
}

void blitz_ace_track_ball_opt6_once(P8PObj *flash)
{
    effect_target_get_opt_pos(1, 6, &flash->trans);
    flash->on_tick = 0;
}

void blitz_ace_kick_flash_start(void)
{
    BlitzAceWork *work = g_scene_work;
    P8PObj *flash = &work->particles[5];

    particle_mgr_start(&g_particle_mgr, flash, BLITZ_ACE_PARTICLE_KICK_FLASH, 0.007f, 12, 0, 0);
    flash->rot.f[0] = PI / 4.0f;
    flash->on_tick = blitz_ace_track_ball_opt6_once;
    flash->rot.f[1] = work->yaw;
}

void blitz_ace_ball_unbind(void)
{
    Ch_BindToElem(effect_target_get_handle(1), 0, 0);
}

void blitz_ace_speedlines_stop(void)
{
    particle_mgr_free(&g_particle_mgr, &g_scene_work->particles[7]);
}
