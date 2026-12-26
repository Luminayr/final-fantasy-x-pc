#ifndef OVL_09647_EXTERNS_H
#define OVL_09647_EXTERNS_H

/* Shared extern declarations for overlay container 09647. */
extern struct HeapMgr *g_PppCurrentHeapMgr;
extern int g_start_state;
extern void *g_packet_buf_start;
extern int g_effect_id;
extern EgoVec g_root_pos;
extern EgoIVec g_root_rot;
extern EgoTaskTag g_precam_task_tag;
extern unsigned char g_ego_visit_mark;
extern EgoNode g_precam_effect_root;
extern struct HeapMgr g_particle_heap_mgr;
extern void EgoCtrl_visit(void *);
extern void EgoTaskTag_run_tasks(void *);
extern EgoVec g_target_center;

#endif /* OVL_09647_EXTERNS_H */
