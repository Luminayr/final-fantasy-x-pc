#include "common.h"
#include "ffx/int64.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern float g_debug_line_screen_mtx[4][4];

extern double fabs(double);
extern void sceVu0DivVectorXYZ(float *, float *, float);
extern void sceVu0FTOI4Vector(s32 *, float *);
extern void effect_debug_emit_line_xyz(u32, u32, u32, u32, u32, u32, u64);

#define DEBUG_LINE_MAX_Z 1048562.5f /* just under 2^20; a point behind it is not drawn */
#define VEC4_FORMAT "%s %f %f %f %f"
#define print_vec(name, v) effect_debug_screen_print(VEC4_FORMAT, (name), (v)[0], (v)[1], (v)[2], (v)[3])

/* Draws a line between two points of the world. An end outside the far plane is moved along the line to the clip limit.
 * Every step is printed on the screen. Returns 0 if both ends are outside. */
s32 effect_debug_line_draw_clip_log(float *from, float *to, u64 color)
{
    float from1[4]; /* the two points with w = 1 */
    float to1[4];
    float fromClip[4]; /* in clip space */
    float toClip[4];
    float fromScreen[4]; /* divided by w */
    float toScreen[4];
    s32 fromFixed[4]; /* 28.4 for the GS */
    s32 toFixed[4];
    s32 fromOut = 0;
    s32 toOut = 0;
    float *fromClipPtr;
    float *toClipPtr;
    float *fromScreenPtr;
    float ratio;
    float range;

    sceVu0CopyVector(from1, from);
    sceVu0CopyVector(to1, to);
    from1[3] = 1.0f;
    to1[3] = 1.0f;
    fromClipPtr = fromClip;
    sceVu0ApplyMatrix(fromClipPtr, g_debug_line_screen_mtx, from1);
    toClipPtr = toClip;
    sceVu0ApplyMatrix(toClipPtr, g_debug_line_screen_mtx, to1);

    print_vec("b", fromClipPtr);

    fromScreenPtr = fromScreen;
    sceVu0DivVectorXYZ(fromScreenPtr, fromClipPtr, fromClip[3]);
    sceVu0DivVectorXYZ(toScreen, toClipPtr, toClip[3]);

    if (fromScreen[2] > DEBUG_LINE_MAX_Z) {
        fromOut = 1;
    }
    if (toScreen[2] > DEBUG_LINE_MAX_Z) {
        toOut = 1;
    }
    if (fromScreen[3] < 0.0f) {
        fromOut = 1;
    }
    if (toScreen[3] < 0.0f) {
        toOut = 1;
    }

    print_vec("b", fromScreenPtr);

    if (fromOut == 0 && toOut == 0) {
        effect_debug_screen_print("ok");
    } else if (fromOut != 0 && toOut != 0) {
        effect_debug_screen_print("out0");
        effect_debug_screen_print("out1");
        return 0;
    } else if (fromOut == 0 && toOut != 0) {
        float fromDepth;
        float step[4];

        effect_debug_screen_print("out1");
        {
            float toDepth = toClipPtr[2] - toClipPtr[3];
            fromDepth = fromClipPtr[2] - fromClipPtr[3];
            range = toDepth - fromDepth;
        }
        ratio = fabs(fromDepth / range);
        sceVu0SubVector(step, toClipPtr, fromClipPtr);
        sceVu0ScaleVector(step, step, ratio);
        sceVu0AddVector(toClipPtr, step, fromClipPtr);
    } else {
        float *out = fromClip;
        float *in = toClip;
        float inDepth;
        float step[4];

        effect_debug_screen_print("out0");
        print_vec("in", in);
        print_vec("b", out);
        {
            float outDepth = out[2] - out[3];
            inDepth = in[2] - in[3];
            range = outDepth - inDepth;
        }
        ratio = fabs(inDepth / range);
        sceVu0SubVector(step, out, in);
        sceVu0ScaleVector(step, step, ratio);
        sceVu0AddVector(fromClipPtr, step, toClipPtr);
        effect_debug_screen_print(VEC4_FORMAT, "a", fromClip[0], fromClipPtr[1], fromClipPtr[2],
                                  fromClipPtr[3]); /* DEBT(FAKE): print_vec("a", fromClipPtr) is 1 off, retail reads x through the array */
        effect_debug_screen_print("%f %f %f", range, inDepth, ratio);
    }

    sceVu0DivVectorXYZ(fromScreenPtr, fromClipPtr, fromClip[3]);
    sceVu0DivVectorXYZ(toScreen, toClipPtr, toClip[3]);
    sceVu0FTOI4Vector(fromFixed, fromScreenPtr);
    sceVu0FTOI4Vector(toFixed, toScreen);
    effect_debug_emit_line_xyz(toFixed[0], toFixed[1], toFixed[2], fromFixed[0], fromFixed[1], fromFixed[2], color);
    return 1;
}
