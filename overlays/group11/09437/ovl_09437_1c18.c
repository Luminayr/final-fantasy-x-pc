/* Effect 09437 (Blitz Ace): the task of the scene. Every frame it runs the script and, unless the game is paused, the
 * motions of the caster and the partner, and puts the caster and the ball at their places. When the script and the
 * motion of the caster have both ended, it cleans up and ends itself. */
#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"
#include "ffx/types_shape.h"
extern ShapeDrawWork g_shape_draw_work;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern P8Motion g_partner_motion_seq;

extern void blitz_ace_cleanup(void);

void blitz_ace_script_task(P8Task *task)
{
    BlitzAceWork *work = g_scene_work;
    s32 script_done;
    s32 motion_done;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    script_done = effect_script_run(&g_scene_script);
    if (Sg_GetPause() != 0) {
        return;
    }
    motion_done = effect_motion_seq_update(&g_caster_motion_seq);
    effect_motion_seq_update(&g_partner_motion_seq);
    if (script_done == 0 || motion_done == 0) {
        copy_vec(&work->casterMatrix.r[3], &work->casterPosition);
        copy_vec(&work->ballMatrix.r[3], &work->ballPosition);
        return;
    }
    work->finished = 1;
    blitz_ace_cleanup();
    effect_task_free(task);
}
