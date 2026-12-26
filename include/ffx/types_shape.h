#ifndef FFX_TYPES_SHAPE_H
#define FFX_TYPES_SHAPE_H

#include "common.h"

/* Flag 0x20 selects the explicit ordering-table index instead of packet depth. */
typedef struct __attribute__((aligned(8))) ShapeParams {
    s16 p0, p1;
    s16 otIndex;
    s16 depthBias;
} ShapeParams;

/* Shared by ATEL, animated effects and particle trails. */
typedef struct ShapeDrawParams {
    u16 field00;
    u16 flags;
    u32 color; /* red, green, blue, alpha; see SHAPE_RGBA */
    ShapeParams params;
    EE_PTR(void) matrix;
    EE_PTR(void) packet;
    u8 field18;
    u8 pad19[3];
    EE_PTR(void) secondMatrix;
} ShapeDrawParams;

/* The four colour channels of a ShapeDrawParams, as bytes. */
#define SHAPE_RGBA(draw) ((u8 *)&(draw).color)

/* Standalone callers and particle players reserve a trailing quadword. */
typedef struct ShapeDrawWork {
    ShapeDrawParams draw;
    u8 pad20[16];
} ShapeDrawWork;

#endif
