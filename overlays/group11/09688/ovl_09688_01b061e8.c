/* Effect 09688 (Element, Attack, Status and Aurochs Reels, underwater): the scene task of the overdrive. It runs the
 * reel window script, asks the battle code for the target groups of the result, and plays one attack script per
 * group. In these the thrown ball is drawn from the model of the caster's weapon. Also used by 09736, 09738, 09740
 * and 09742, the versions for other languages. */
#include "p8_motion.h"
#include "scene.h"
#include "ffx/types_shape.h"

extern EffectScriptWord g_limit_window_script_code;
extern EffectScriptWord *g_reel_result_scripts[];
extern ShapeDrawWork g_shape_draw_work;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern void *g_shape_packet_buf;

extern int MsRestartMagicCamera(s32);
extern void reels_overdrive_build_target_slots(void);
extern void reels_scene_cleanup_unpause(void);
extern void effect_controller_poll_history(void);

#include "../../reels_script_task.inc.c"
