#ifndef FFX_P6_BEAM_H
#define FFX_P6_BEAM_H

#include "ego_init.h"
#include "ego_th.h"
#include "p6_pair.h"

/* Runtime calls of the paired beams, see ego_init.h. */

/* Numbers of the marked points of a model (Ch_OptposGet). */
enum ChrOptPoint { CHR_OPT_POINT_BODY = 17 };

/* Colored flash of the whole screen. */
typedef struct {
    EgoNode node;
    u8 pad1C[4];
    EgoFloat4 color;            /* 0x20 */
    EgoFloat4 targetColor;      /* 0x30 */
    u8 pad40[0x20];
} PairFlash;

extern void EgoOptpos_init(void *);
extern void EgoRtPos_init(void *);
extern void EgoRtPos2_init(void *);
extern void EgoThTgt_init(void *);
extern void EgoThCst_init(void *);
extern void EgoThLine_init(void *);
extern void EgoFlash_init(void *);
extern void EgoFlash_start_fade_and_detach(void *);

/* Position that follows a marked point of a model. */
static __inline__ void ego_optpos_init(EgoVec *position, EgoNode *parent, Chr *chr, enum ChrOptPoint point)
{
    struct { EgoVec *position; EgoNode *parent; Chr *chr; enum ChrOptPoint point; } args;
    args.position = position;
    args.parent = parent;
    args.chr = chr;
    args.point = point;
    EgoOptpos_init(&args);
}

/* Position of `local` under a matrix. */
static __inline__ void ego_rt_pos_init(EgoVec *position, EgoNode *parent, EgoVec *local, EgoStdMat *mat)
{
    struct { EgoVec *position; EgoNode *parent; EgoVec *local; EgoStdMat *mat; } args;
    args.position = position;
    args.parent = parent;
    args.local = local;
    args.mat = mat;
    EgoRtPos_init(&args);
}

/* Position of the point's own offset under a matrix. */
static __inline__ void ego_rt_pos2_init(PairOrigin *position, EgoNode *parent, EgoStdMat *mat)
{
    struct { PairOrigin *position; EgoNode *parent; EgoStdMat *mat; } args;
    args.position = position;
    args.parent = parent;
    args.mat = mat;
    EgoRtPos2_init(&args);
}

static __inline__ void ego_th_tgt_init(EgoThTgt *target, EgoNode *parent, EgoVec *position, EgoThTgt *link)
{
    EgoThTgtInit args;
    args.target = target;
    args.parent = parent;
    args.position = position;
    args.link = link;
    EgoThTgt_init(&args);
}

static __inline__ void ego_th_cst_init(PairEmitter *emitter, EgoNode *parent, EgoThTgt *target, EgoVec *origin,
                                       u8 *buffer, PairPalette *palette, EgoStdMat *transform)
{
    struct {
        PairEmitter *emitter;
        EgoNode *parent;
        EgoThTgt *target;
        EgoVec *origin;
        u8 *buffer;
        PairPalette *palette;
        EgoStdMat *transform;
    } args;
    args.emitter = emitter;
    args.parent = parent;
    args.target = target;
    args.origin = origin;
    args.buffer = buffer;
    args.palette = palette;
    args.transform = transform;
    EgoThCst_init(&args);
}

static __inline__ void ego_th_line_init(EgoVec *position, EgoNode *parent, EgoVec *target)
{
    struct { EgoVec *position; EgoNode *parent; EgoVec *target; } args;
    args.position = position;
    args.parent = parent;
    args.target = target;
    EgoThLine_init(&args);
}

static __inline__ void ego_flash_init(PairFlash *flash, EgoNode *parent)
{
    struct { PairFlash *flash; EgoNode *parent; } args;
    args.flash = flash;
    args.parent = parent;
    EgoFlash_init(&args);
}

static __inline__ void ego_flash_start_fade_and_detach(PairFlash *flash, float rate, int detach)
{
    struct { PairFlash *flash; float rate; int detach; } args;
    args.flash = flash;
    args.rate = rate;
    args.detach = detach;
    EgoFlash_start_fade_and_detach(&args);
}

#endif
