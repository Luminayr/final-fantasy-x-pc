#ifndef FFX_HAZE_H
#define FFX_HAZE_H

/* What the script and the particle code pass to the drawing of haze, and the functions of that drawing. */

#include "ffx/types.h"

/* Filled by the effect scripts, the particles and overlay 09315. offset[3] is not a float but holds flags: with bit 0 the rim
 * keeps the alpha of color (else 0), with bit 2 the haze passes every depth test. */
typedef struct KeHazeArg {
    float pos[4];
    float color[4];
    EE_PTR(void) tbl;
    EE_PTR(u8) out;
    EE_PTR(void) mtx;
    s32 depth;
    float offset[4];
    u64 tex0;
    u64 scissor;
    u64 xyoffset;
    float width;
    float height;
} KeHazeArg;

void KeHaze_InitDrawRegs(KeHazeArg *a);
int KeHaze_MkGifPk(KeHazeArg *arg);

#endif
