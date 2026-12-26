/* Overlay 09487: Death Fury, a debug line in 3D; an end behind the plane z = w is moved onto it. */
#include "common.h"
#include "ffx/int64.h"

#include "ovl_resident.h"
extern float g_debug_line_screen_mtx[4][4];

extern void sceVu0DivVectorXYZ(float *, float *, float);
extern void sceVu0FTOI4Vector(int *, float *);
extern void effect_debug_emit_line_xyz(u32, u32, u32, u32, u32, u32, u64);

int effect_debug_line_draw_clip(float *start, float *end, u64 rgba)
{
    float world0[4];
    float world1[4];
    float proj0[4];
    float proj1[4];
    float screen0[4];
    float screen1[4];
    int fixed0[4];
    int fixed1[4];
    float way01[4];
    float way10[4];
    int clipped1 = 0;
    int clipped0 = 0;

    sceVu0CopyVector(world0, start);
    sceVu0CopyVector(world1, end);
    world0[3] = 1.0f;
    world1[3] = 1.0f;
    sceVu0ApplyMatrix(proj0, g_debug_line_screen_mtx, world0);
    sceVu0ApplyMatrix(proj1, g_debug_line_screen_mtx, world1);
    sceVu0DivVectorXYZ(screen0, proj0, proj0[3]);
    sceVu0DivVectorXYZ(screen1, proj1, proj1[3]);
    /* behind the plane: the depth is above the range of the z buffer, or w is negative */
    if (screen0[2] > 1048562.5f) {
        clipped0 = 1;
    }
    if (screen1[2] > 1048562.5f) {
        clipped1 = 1;
    }
    if (screen0[3] < 0.0f) {
        clipped0 = 1;
    }
    if (screen1[3] < 0.0f) {
        clipped1 = 1;
    }
    if (clipped0 == 0 && clipped1 == 0) {
    } else if (clipped0 != 0 && clipped1 != 0) {
        return 0;
    } else if (clipped0 == 0 && clipped1 != 0) {
        float depth1 = proj1[2] - proj1[3];
        float depth0 = proj0[2] - proj0[3];
        double t = (double)(depth0 / (depth1 - depth0));
        float ratio;
        if (t < 0.0) {
            t = 0.0 - t;
        }
        ratio = (float)t;
        sceVu0SubVector(way01, proj1, proj0);
        sceVu0ScaleVector(way01, way01, ratio);
        sceVu0AddVector(proj1, way01, proj0);
    } else {
        float depth0 = proj0[2] - proj0[3];
        float depth1 = proj1[2] - proj1[3];
        double t = (double)(depth1 / (depth0 - depth1));
        float ratio;
        if (t < 0.0) {
            t = 0.0 - t;
        }
        ratio = (float)t;
        sceVu0SubVector(way10, proj0, proj1);
        sceVu0ScaleVector(way10, way10, ratio);
        sceVu0AddVector(proj0, way10, proj1);
    }
    sceVu0DivVectorXYZ(screen0, proj0, proj0[3]);
    sceVu0DivVectorXYZ(screen1, proj1, proj1[3]);
    sceVu0FTOI4Vector(fixed0, screen0);
    sceVu0FTOI4Vector(fixed1, screen1);
    effect_debug_emit_line_xyz(fixed1[0], fixed1[1], fixed1[2], fixed0[0], fixed0[1], fixed0[2], rgba);
    return 1;
}
