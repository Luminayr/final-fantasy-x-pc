#include "common.h"
#include "ovl_resident.h"
#include "../../ego_visit.h"
#include "effect_start_states.h"
#include "ffx/oef2.h"

extern int g_start_state;
extern u8 *g_ego_packet_ptr;
extern void *g_packet_buf_start;
extern u8 g_ego_visit_mark;
extern int g_effect_id;
extern EgoTaskTag g_precam_task_tag;
extern EgoNode g_precam_scene_root;
extern EgoNode g_precam_effect_root;
extern struct HeapMgr g_particle_heap_mgr;
extern struct HeapMgr *g_PppCurrentHeapMgr;

int ego_effect_wait_ready_and_step(void)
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
            if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
                g_start_state++;
                continue;
            }
            return 0;
        case EFFECT_START_WAIT_SOUNDS:
            if (op_oef2_sound_cue_check(OEF2_USER_EGO) == 0) {
                MsEffectReady(g_effect_id, 0);
                g_start_state = EFFECT_START_READY;
                break;
            }
            return 0;
        }
        break;
    }

    if (g_start_state >= EFFECT_START_READY) {
        func_002B37A0();
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        g_ego_packet_ptr = g_packet_buf_start;
        g_ego_visit_mark++;
        ego_task_tag_run_tasks(&g_precam_task_tag);
        ego_ctrl_visit(&g_precam_scene_root, g_ego_visit_mark);
        ego_ctrl_visit(&g_precam_effect_root, g_ego_visit_mark);
    }
    return 0;
}
