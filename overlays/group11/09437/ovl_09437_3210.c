/* Effect 09437 (Blitz Ace): one frame of the shot, with sparks along the way. When the ball arrives its trail ends,
 * the hit starts and does the damage, the screen flashes white for 20 frames and the ball disappears. There is one
 * hit for the ground and one for a target in the air. */
#include "common.h"

#include "p8_math.h"
#include "scene.h"

extern void blitz_ace_ball_shot_sparks_emit(void);

void blitz_ace_ball_shot_update(void)
{
    BlitzAceWork *work = g_scene_work;
    float t;

    if (work->pathFrames > 0) {
        blitz_ace_ball_shot_sparks_emit();
        work->pathFrames -= 1;
        t = (float)work->pathFrames / 12.0f;
    } else {
        t = 1.0f;
    }
    lerp_vec(&work->ballPosition, work->pathStart.f, work->pathEnd.f, t);

    if (work->pathFrames == 0) {
        s32 hit_index;
        P8PObj *hit;
        ColorTrack *flash;

        particle_mgr_free(&g_particle_mgr, &work->particles[1]);
        hit_index = effect_target_is_flying(0) == 0 ? BLITZ_ACE_PARTICLE_HIT_GROUND : BLITZ_ACE_PARTICLE_HIT;
        hit = &work->particles[hit_index];
        particle_mgr_start(&g_particle_mgr, hit, hit_index, 0.02f, 0, 0, effect_apply_damage_all);
        copy_vec(&hit->trans, &work->pathEnd);
        hit->rot.f[1] = work->yaw;

        flash = &work->flash;
        flash->start[2] = 0xFF;
        flash->start[1] = 0xFF;
        flash->start[0] = 0xFF;
        flash->start[3] = 0x80;
        flash->end[0] = 0xFF;
        flash->end[1] = 0xFF;
        flash->end[2] = 0xFF;
        flash->end[3] = 0;
        flash->delay = 0;
        flash->blend = 0x48;
        flash->fix = 0;
        effect_color_flash_start(flash, 0x14);
        effect_target_set_visible(1, 0);
        work->pathFrames -= 1;
    }
}
