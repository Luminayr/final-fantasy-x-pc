/* Effect 09491 (Spiral Cut, underwater): the two tasks and the start state of the scene. The effect script moves the
 * caster in 30 frames to a place in front of the first target, where a particle starts, the damage of all targets is
 * applied and the screen flashes. After 20 frames the caster moves back in 30 frames. These steps are in
 * ovl_09491_0ed8.c. 09434 is the version above water and uses the same init. */
#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"
#include "ovl_resident.h"
#include "externs.h"
#include "scene.h"
#include "p8_api.h"

extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern int g_effect_id;
extern P8SeqCmd g_caster_sound_cmds[];
extern int g_caster_motion_seq_done;

extern void ovl_0ed0(void);

void spiral_cut_script_task(P8Task *task)
{
    SpiralCutWork *work = g_scene_work;
    int scriptDone = effect_script_run(&g_scene_script);
    int motionDone = effect_motion_seq_update(&g_caster_motion_seq);

    if (scriptDone != 0 && motionDone != 0) {
        work->finished = 1;
        ovl_0ed0();
        effect_task_free(task);
    }
}

void spiral_cut_particle_task(P8Task *task)
{
    SpiralCutWork *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}

void spiral_cut_init_state(void)
{
    SpiralCutWork *work = g_scene_work;
    P8SoundFollower *sound = &work->casterSound;

    effect_target_get_pos(-1, &work->origin, 0);
    work->yaw = effect_target_get_yaw(-1);
    work->success = MsGetDamageLimit(g_effect_id, effect_target_get_chr_id(0));
    effect_sound_follower_start(sound, &g_effect_oef2_data, g_caster_sound_cmds, 1);
    sound->target = -1;
    work->afterimage = -1;
    work->finished = 0;
    g_caster_motion_seq_done = 1;
}
