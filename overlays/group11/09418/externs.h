#ifndef OVL_09418_EXTERNS_H
#define OVL_09418_EXTERNS_H
#include "p6_overlay.h"
#include "ego.h"
#include "ffx/int64.h"

/* Shared extern declarations for overlay container 09418. */
extern unsigned short g_debug_pad_held;
extern unsigned short g_debug_pad_trig;
extern unsigned char g_debug_move_mode;
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;
extern EgoTaskTag g_task_tag;
extern struct HeapMgr g_particle_heap_mgr;
extern float Sg_GetSuimen(void);
extern void effect_debug_line_pkt_alloc(void);
extern void effect_debug_line_pkt_free(void);
extern void effect_debug_emit_line_xy(unsigned int, unsigned int, unsigned int, unsigned int, u64);
extern void EgoVec_init(void *);
extern void EgoStdMat_init(void *);
extern void EgoNdPart_init(void *);
extern void EgoNdPart_stop_thunk(void *);
extern void EgoNdPart_free(void *);
extern void EgoTask_init(void *);
extern void EgoListItm_unlink(void *);
extern void EgoTaskTag_push_back(void *);

#endif /* OVL_09418_EXTERNS_H */
