/* Effect 09539 (Thunder Fury): one frame of an effect on the Ego runtime. It runs the tasks, then the nodes of the
 * scene, and ends the effect when flag 1 of the task list is set and nothing is left in the tree of drawn nodes. */
#include "ego_objects.h"
#include "../../ego_visit.h"
#include "ovl_resident.h"

extern int g_start_state;
extern u8 *g_ego_packet_ptr;
extern u8 *g_packet_buf_start;
extern int g_effect_id;
extern struct HeapMgr g_particle_heap_mgr;
extern struct HeapMgr *g_sys_table_ptr;
extern u8 g_ego_visit_mark;
extern EgoStdMat g_root_mat;
extern EgoTaskTag g_task_tag;
extern EgoNode g_scene_root;
extern EgoNode g_effect_root;

extern void ego_sync_camera_and_pause(void);

int ego_effect_tick(void)
{
    if (g_start_state < 4) {
        return 0;
    }
    g_sys_table_ptr = &g_particle_heap_mgr;
    g_ego_packet_ptr = g_packet_buf_start;
    ego_sync_camera_and_pause();

    g_ego_visit_mark++;
    ego_task_tag_run_tasks(&g_task_tag);
    ego_std_mat_visit(&g_root_mat, g_ego_visit_mark);
    ego_ctrl_visit(&g_scene_root, g_ego_visit_mark);
    ego_ctrl_visit(&g_effect_root, g_ego_visit_mark);

    if ((g_task_tag.flags & 1) && g_effect_root.count == 0) {
        MsEffectTerminate(g_effect_id);
    }
    return 0;
}
