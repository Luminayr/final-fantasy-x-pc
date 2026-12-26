/* Draws a line in eight pieces and leaves out those that are clipped. The including file defines DEBUG_LINE_EMIT, which sends
 * one piece, and declares ClipVert and what else is used here. */
#include "ffx/int64.h"
void effect_debug_draw_line_3d(void *mtx, float *from, float *to, u64 rgba)
{
    float point[4];
    float step[4];
    float proj[4];
    ClipVert vertex;
    ClipVert previous;
    int i;

    step[0] = (to[0] - from[0]) * 0.125f;
    step[1] = (to[1] - from[1]) * 0.125f;
    step[2] = (to[2] - from[2]) * 0.125f;
    point[0] = from[0];
    point[1] = from[1];
    point[2] = from[2];
    point[3] = 1.0f;
    effect_debug_line_pkt_alloc();
    for (i = 9; i != 0; i--) {
        float depth;
        sceVu0ApplyMatrix(proj, mtx, point);
        depth = proj[3];
        if (depth > 0.0f) {
            sceVu0DivVectorXYZ(proj, proj, depth);
            if (sceVu0ClipScreen(proj) == 0) {
                vu0_ftoi4_xy(&vertex.x, proj);
                vertex.f10 = proj[3];
                vertex.clipped = 0;
            } else {
                vertex.clipped = 1;
            }
        } else {
            vertex.clipped = 1;
        }
        if (i != 9 && vertex.clipped == 0 && previous.clipped == 0) {
            DEBUG_LINE_EMIT(previous.x, previous.y, previous.z, vertex.x, vertex.y, vertex.z, rgba);
        }
        previous = vertex;
        point[0] += step[0];
        point[1] += step[1];
        point[2] += step[2];
    }
    effect_debug_line_pkt_free();
}
