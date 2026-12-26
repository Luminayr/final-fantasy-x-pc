/* Effect 09609 (Element, Attack, Status and Aurochs Reels): the task that directs the overdrive. It first runs the
 * window in which the player stops three reels within 20 seconds, and hands the symbols to the battle code. That
 * returns up to four attacks with their targets, and the task plays the matching script for each one: the caster's
 * weapon flies at the targets and deals the damage. Also used by 09735, 09737, 09739 and 09741 (other languages). */
#include "p8_motion.h"
#include "scene.h"
#include "externs.h"
#include "ovl_resident.h"
#include "ffx/types_shape.h"

extern EffectScriptWord g_limit_window_script_code;
extern EffectScriptWord *g_reel_result_scripts[];
extern P8Targets g_targets;
extern ShapeDrawWork g_shape_draw_work;
extern int g_effect_id;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;

extern int MsRestartMagicCamera(s32);
extern u8 *MsGetTargetListWakka(int, s32 *, s32, s32 *);
extern void reels_scene_cleanup_unpause(void);
extern void effect_controller_poll_history(void);

void reels_overdrive_build_target_slots(void);

#include "../../reels_script_task.inc.c"

void reels_overdrive_particles_task(P8Task *task) {
    ReelsScene *work = g_scene;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1) {
        if (work->done == 1) {
            effect_caster_weapon_show();
            MsEffectTerminate(g_effect_id);
        }
    }
}

#include "../../reels_target_slots.inc.c"
