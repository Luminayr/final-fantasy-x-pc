#ifndef OVL_09431_EXTERNS_H
#define OVL_09431_EXTERNS_H

/* Shared extern declarations for overlay container 09431. */
extern int g_update_paused;
extern void *g_ego_packet_ptr;
extern float g_caster_ground_y;
struct HeapMgr;
extern EgoTaskTag g_task_tag;
extern EgoNode g_scene_root;
extern EgoNode g_effect_root;
extern struct HeapMgr g_particle_heap_mgr;
extern EgoPartRes *g_particle_cfg;
extern void EgoShake_start(void *);
extern void EgoThTgt_init(void *);
extern void EgoThTgt_free(void *);
extern void EgoThTgt_detach(void *);
extern void EgoChr_get_optpos17_thunk(void *);
extern void EgoIVec_free_thunk(void *);
extern void EgoIVec_detach_thunk(void *);
extern void EgoSe_start_thunk(void *);
extern void EgoSe_init(void *);
extern int g_caster_id;
extern EgoVec g_ego_unit_scale;
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;

#endif /* OVL_09431_EXTERNS_H */
