#include "jecht_shot.h"
#include "ovl_resident.h"
#include "effect_start_states.h"
#include "ffx/oef2.h"

extern int g_start_state;                  /* state of the loading */
extern int g_effect_id;                  /* key of the effect: character, kind and serial */
extern EgoTaskTag g_precam_task_tag;

int jecht_shot_pre_update(void)
{
    /* Loading steps: go on to the next step in the same frame as soon as the present one is done. */
    for (;;) {
        switch (g_start_state) {
        case EFFECT_START_WAIT_CUE:
            if (op_et_cue_busy_check(OEF2_USER_EGO) == 0) {
                g_start_state++;
                continue;
            }
            return 0;
        case EFFECT_START_WAIT_TEXTURES:
            if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) != 0) {
                return 0;
            }
            g_start_state++;
            continue;
        case EFFECT_START_WAIT_SOUNDS:
            if (op_oef2_sound_cue_check(OEF2_USER_EGO) != 0) {
                return 0;
            }
            MsEffectReady(g_effect_id, 0);
            g_start_state = EFFECT_START_READY;
            break;
        }

        if (g_start_state < EFFECT_START_READY) {
            return 0;
        }

        func_002B37A0();
        g_ego_visit_mark++;
        ego_task_tag_run_tasks(&g_precam_task_tag);
        ego_ctrl_visit(&g_precam_scene_root, g_ego_visit_mark);
        return 0;
    }
}
