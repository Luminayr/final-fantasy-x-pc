#ifndef FFX_DUAL_TEXTURE_MESH_H
#define FFX_DUAL_TEXTURE_MESH_H

#include "ffx/int64.h"
#include "ffx/mdc_model.h"

typedef union {
    u_long128 quad;
    s32 rgba[4];
} MeshColor;

void mesh_draw_dual_scrolling_uv(void *context, MdcHdr *mesh, float model[][4],
                   float texture[][4], float texture2[][4], u64 tex0,
                   u64 tex1, const MeshColor *color0, const MeshColor *color1,
                   float u0, float v0, float u1, float v1);

#endif
