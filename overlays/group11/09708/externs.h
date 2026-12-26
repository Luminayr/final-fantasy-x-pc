#include "p8_api.h"

#include "timed_effect.h"
#ifndef OVL_09708_EXTERNS_H
#define OVL_09708_EXTERNS_H

/* Shared extern declarations for overlay container 09708. */
struct Chr;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern int g_effect_frame;
extern struct Chr *g_tidus_chr;
extern struct Chr *g_yuna_chr;
extern TtRing g_dive_tt_scene;
extern void lake_build_surface_mtx_bone3(void *, struct Chr *, float, float);
extern void chr_get_elem_mtx_normalized(struct Chr *, int, void *);
extern void mtx_look_dir(void *, void *);

#endif /* OVL_09708_EXTERNS_H */
