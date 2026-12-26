/* Effect 09437 (Blitz Ace): the pose for the kick. The caster hangs 40 units above his place with the ball at
 * element 18, speed lines run, and his weapon is hidden. */
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

extern void blitz_ace_speedlines_update(P8PObj *);

void blitz_ace_kick_pose_start(void)
{
    BlitzAceWork *work = g_scene_work;
    struct Chr *ball;
    P8PObj *lines;

    copy_vec(&work->casterPosition, &work->origin);
    work->casterPosition.f[1] -= 40.0f;
    ball = effect_target_get_handle(1);
    if (work->partnerModel != -1) {
        Ch_BindToElem(ball, 0, 0);
    }
    Ch_BindToElem(ball, effect_target_get_handle(-1), 18);
    lines = &work->particles[7];
    particle_mgr_start(&g_particle_mgr, lines, BLITZ_ACE_PARTICLE_SPEEDLINES, 0.001f, 0, 0, 0);
    lines->on_tick = blitz_ace_speedlines_update;
    lines->mode = 2;
    lines->param.countdown = 6;
    Ch_SetHideEffect(effect_target_get_weapon_handle(-1, 0), 1);
}
