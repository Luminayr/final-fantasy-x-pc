/* Overlay 09494: Blitz Ace under water, start and end of the scene and its two tasks: one runs the script and the
 * motions, the other one draws the particles and ends the effect when both are done. */
#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"
#include "ffx/types_shape.h"

extern ShapeDrawWork g_shape_draw_work;
extern int g_effect_id;
extern u8 *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern int g_caster_motion_seq_done;
extern P8Motion g_partner_motion_seq;
extern int g_partner_motion_seq_done;
extern u8 *g_shape_packet_buf;

void blitz_ace_uw_cleanup(void);

void blitz_ace_script_task(P8Task *task)
{
    BlitzAceWork *work = g_scene_work;
    int scriptDone;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    scriptDone = effect_script_run(&g_scene_script);
    if (Sg_GetPause() == 0) {
        int motionDone = effect_motion_seq_update(&g_caster_motion_seq);
        effect_motion_seq_update(&g_partner_motion_seq);
        if (scriptDone == 0 || motionDone == 0) {
            copy_vec(&work->casterMatrix.r[3], &work->casterPosition);
            copy_vec(&work->ballMatrix.r[3], &work->ballPosition);
        } else {
            work->finished = 1;
            blitz_ace_uw_cleanup();
            effect_task_free(task);
        }
    }
}

void blitz_ace_uw_particle_task(P8Task *task)
{
    BlitzAceWork *work = g_scene_work;
    int noneLeft;

    if (Sg_GetPause() == 0) {
        noneLeft = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    } else {
        noneLeft = 0;
    }
    if (noneLeft == 1 && work->finished == 1) {
        effect_target_set_org_mtx(-1, 0);
        MsEffectTerminate(g_effect_id);
    }
}

void blitz_ace_uw_init_state(void)
{
    BlitzAceWork *work = g_scene_work;

    effect_target_get_pos(-1, &work->origin, 0);
    work->yaw = effect_target_get_yaw(-1);
    work->finished = 0;
    work->partnerModel = -1;
    work->afterimage = -1;
    g_caster_motion_seq_done = 1;
    g_partner_motion_seq_done = 1;
    effect_overdrive_slot_reset();
}

void blitz_ace_uw_cleanup(void)
{
    BlitzAceWork *work = g_scene_work;

    Sg_SetPause(0);
    Ch_Dispose(effect_target_get_handle(1));
    if (work->partnerModel != -1) {
        Ch_Dispose(effect_target_get_handle(2));
    }
}

void blitz_ace_load_extra_chrs(void)
{
    BlitzAceWork *work = g_scene_work;

    effect_chr_load_start(BLITZ_ACE_MODEL_BALL);
    if (work->partnerModel != -1) {
        effect_chr_load_start(work->partnerModel);
    }
}
