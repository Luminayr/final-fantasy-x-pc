#ifndef OVL_09641_EXTERNS_H
#define OVL_09641_EXTERNS_H

/* Shared extern declarations for overlay container 09641. */
extern struct HeapMgr *g_PppCurrentHeapMgr;
extern int g_caster_id;
extern EgoTaskTag g_precam_task_tag;
extern unsigned char g_ego_visit_mark;
extern EgoNode g_precam_scene_root;
extern EgoNode g_precam_effect_root;
extern void Ch_MotionSetHokan(struct Chr *, int);
extern void ego_color_scalar_fade_start(void *);
extern void EgoChr_get_scale_thunk(void *);
extern void EgoChr_set_org_mtx_thunk(void *);
extern void EgoChr_set_pos_thunk(void *);
extern void EgoChr_init(void *);
extern void EgoVec_init(void *);
extern void EgoRtPos2_init(void *);
extern void EgoIVec_init(void *);
extern void EgoStdMat_init(void *);
extern void EgoListItm_unlink(void *);

#endif /* OVL_09641_EXTERNS_H */
