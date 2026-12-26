#ifndef FFX_OMD_TRIANGLE_H
#define FFX_OMD_TRIANGLE_H

#include "common.h"

/* Textured triangle with vertex colours of an OMD mesh (OmdGT3 of ffx/types_task.h). */
typedef struct {
    u8 color[3][4];
    u16 vertex[3];
    u16 pad12;
    u16 uv[3][2];
} ColorTriangle;

/* Vertex of an OMD mesh, 7 fractional bits. */
typedef struct {
    s16 x, y, z;
} MeshVertex;

/* First 0x14 bytes of OmdH: offsets are relative to the header. */
typedef struct {
    s32 flags;
    s32 primOffset;
    s32 vertexOffset;
    s32 normalOffset;
    s16 primCount;
} MeshHeader;


#endif
