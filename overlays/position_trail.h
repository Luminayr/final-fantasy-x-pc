#ifndef FFX_OVERLAY_POSITION_TRAIL_H
#define FFX_OVERLAY_POSITION_TRAIL_H

#include "p6_overlay.h"
#include "ego.h"

struct ShapeAnimation;

/* The trail behind an orb of Total Annihilation (09431): sprites along the last four places of `source`.
 * total_annihilation_orb_trail_start sets it up. */
typedef struct {
    EgoTask task;
    u32 state;
    int pad1C, frame;
    struct ShapeAnimation *animation;
    EgoStdMat *source;
    u8 pad2C[4];
    float history[4][4];
    EgoVec position, scale;
    EgoIVec rotation;
    EgoStdMat transform;
    EgoNdPart part;
} PositionTrail;

extern void total_annihilation_orb_trail_task(EgoTaskCall *);

#endif
