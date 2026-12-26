/* Effect 09437 (Blitz Ace): one frame of the way back. The caster flies to his place in 20 frames and turns by 18
 * degrees in each. When he is there he gets his own placement back and the motion of the landing, dust rises, and the
 * picture goes from half to full brightness in 30 frames. */
#include "p8_motion.h"
#include "common.h"

#include "p8_math.h"
#include "scene.h"
extern const P8MotCmd g_landing_motion_cmds[];
extern P8Motion g_caster_motion_seq;

void blitz_ace_backflip_return_update(void)
{
    BlitzAceWork *work = g_scene_work;

    if (work->flipFrames > 0) {
        float t;
        work->flipFrames -= 1;
        t = (float)work->flipFrames / 20.0f;
        lerp_vec(&work->casterPosition, work->pathStart.f, work->origin.f, t);
        wrap_angle(&work->casterRotation.f[1], 0.31415927f);
        effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, &work->casterRotation);

        if (work->flipFrames == 0) {
            effect_target_set_org_mtx(-1, 0);
            effect_motion_seq_init(-1, &g_caster_motion_seq, g_landing_motion_cmds);
            particle_mgr_start(&g_particle_mgr, &work->particles[0], BLITZ_ACE_PARTICLE_LANDING, 0.02f, 0, 0, 0);
            copy_vec(&work->particles[0].trans, &work->origin);
            work->particles[0].rot.f[1] = work->yaw;
            work->particles[0].trans.f[1] -= 0.5f;
            effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 30, 0);
        }
    }
}
