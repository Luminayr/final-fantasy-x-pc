/* Effect 09649 (Hellfire, short): the task that runs the script every frame, then the motion of the caster and the
 * camera. It ends when the script has ended and the task of the targets has reported that it is finished. */
#include "p8_motion.h"
#include "effect_script.h"
#include "model_particle_scene.h"
#include "externs.h"
#include "p8_api.h"
#include "ffx/types_shape.h"

extern ShapeDrawWork g_shape_draw_work;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern ParticleScene9649 *g_scene_work;
extern u8 *g_ppp_packet_ptr;

extern void effect_camera_free_thunk(P8Task *);

void hellfire_script_task(P8Task *task)
{
    ParticleScene9649 *scene = g_scene_work;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    g_ppp_packet_ptr = g_ppp_packet_buf;
    if (effect_script_run(&g_scene_script) == 0) {
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else if (scene->finished == 1) {
        scene->acknowledged = 1;
        effect_camera_free_thunk(task);
        effect_task_free(task);
    }
}
