#ifndef OVL_09432_EXTERNS_H
#define OVL_09432_EXTERNS_H

/* Shared extern declarations for overlay container 09432. */
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;
extern EgoNode g_scene_root;
extern EgoNode g_effect_root;
extern struct HeapMgr g_particle_heap_mgr;
extern void EgoFlash_init(void *);
extern void EgoFlash_start_fade_and_detach(void *);
extern void EgoVec_init(void *);
extern void EgoStdMat_init(void *);
extern void EgoNdPart_init(void *);
extern void EgoTask_init(void *);
extern void EgoTask_free(void *);
extern void EgoListItm_unlink(void *);
extern void EgoTaskTag_push_back(void *);

#endif /* OVL_09432_EXTERNS_H */
