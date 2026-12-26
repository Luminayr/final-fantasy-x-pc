#ifndef FFX_EGO_CHR_DRAW_H
#define FFX_EGO_CHR_DRAW_H

#include "p6_overlay.h"

/* Draws the characters of one situation while the scene runs (EgoChrDraw of 09114 and 09614, see
 * EgoChrDraw_visit_simple). 09247, 09316 and 09617 have versions of the class with other members from 0x1C on. */
typedef struct EgoChrDraw {
    EgoNode node;
    int situation;              /* 0x1C see Ch_DrawMainSituation */
} EgoChrDraw;

typedef struct {
    EgoChrDraw *draw;
    EgoNode *parent;
    int situation;
} EgoChrDrawInit;


extern void EgoChrDraw_init_simple(void *);
extern void EgoChrDraw_detach(void *);
extern void EgoChrDraw_free(void *);    /* empty in retail, name from its use only */

static __inline__ void ego_chr_draw_init_simple(EgoChrDraw *draw, EgoNode *parent, int situation)
{
    EgoChrDrawInit args;
    args.draw = draw;
    args.parent = parent;
    args.situation = situation;
    EgoChrDraw_init_simple(&args);
}

static __inline__ void ego_chr_draw_detach(EgoChrDraw *draw)
{
    EgoChrDraw *arg = draw;
    EgoChrDraw_detach(&arg);
}

static __inline__ void ego_chr_draw_free(EgoChrDraw *draw)
{
    EgoChrDraw *arg = draw;
    EgoChrDraw_free(&arg);
}

#endif
