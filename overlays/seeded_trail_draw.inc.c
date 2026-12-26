/* Draws a trail of turned shapes between the positions of the last 32 frames. The including file defines
 *   SEEDED_TRAIL_DRAW   the function
 *   TRAIL_ZBIAS         if the shapes get a second matrix, three units nearer to the camera
 *   TRAIL_PAUSES        if the trail stands still while the scene is paused (needs shape_player_gated.h)
 * The includer declares EffectVec, SeededTrail, ShapeDrawParams and what else is used here. */
#include "p8_math.h"

#ifdef TRAIL_PAUSES
#define TRAIL_ADVANCES (Sg_GetCurExecFrames() != 0)
#define TRAIL_TICK ShapePlayerTickGated
#else
#define TRAIL_ADVANCES 1
#define TRAIL_TICK ShapePlayerTick
#endif

void SEEDED_TRAIL_DRAW(SeededTrail *tr, EffectVec *basis, float *curPos) {
    EffectVec mat0[4];
    EffectVec mat1[4];
    EffectVec mat2[4];
#ifdef TRAIL_ZBIAS
    EffectVec mat3[4];
#endif
    EffectVec segStart;
    EffectVec diff;
    EffectVec interp;
    ShapeDrawParams *draw;
    int remain;
    int i;
    int idx;
    int seed;
    float segLen;
    float acc;

    effect_copy_screen_camera_mtx(mat1, mat2);
    draw = &g_shape_draw_work;
    draw->matrix = mat0;
#ifdef TRAIL_ZBIAS
    draw->secondMatrix = mat3;
#else
    draw->secondMatrix = 0;
#endif

    {
        MMI_COPY_VEC_A3(ShapeTrailSample(tr, tr->head), curPos);
    }
    tr->valid[tr->head] = 1;
    idx = tr->head;
    if (TRAIL_ADVANCES) {
        if (++tr->head >= 32) {
            tr->head = 0;
        }
    }

    remain = 32;
    segLen = 0.0f;
    seed = tr->seed;
    acc = 0.0f;
    TRAIL_TICK(&tr->animation);
    for (i = 0; i < tr->steps; i++) {
        if (acc >= segLen) {
            int prev = idx - 1;
            if (prev < 0) {
                prev = 31;
            }
            acc -= segLen;
            if (tr->valid[prev] != 1) {
                break;
            }
            MMI_COPY_VEC_A3(&segStart, ShapeTrailSample(tr, idx));
            sceVu0SubVector(&diff, &tr->position[prev], &segStart);
            VU0_LENGTH_XYZ_A3(segLen, &diff);
            idx--;
            if (idx < 0) {
                idx = 31;
            }
            if (--remain <= 0) {
                break;
            }
            if (segLen == 0.0f) {
                continue;
            }
        }

        seed = (seed * 0x80D + 7) & 0xFFFF;
        SHAPE_RGBA(*draw)[0] = ShapeChannel(&tr->startColor, &tr->endColor, 0, i, tr->steps);
        SHAPE_RGBA(*draw)[1] = ShapeChannel(&tr->startColor, &tr->endColor, 1, i, tr->steps);
        SHAPE_RGBA(*draw)[2] = ShapeChannel(&tr->startColor, &tr->endColor, 2, i, tr->steps);
        SHAPE_RGBA(*draw)[3] = ShapeChannel(&tr->startColor, &tr->endColor, 3, i, tr->steps);

        if (acc >= segLen) {
            MMI_COPY_VEC_A3(&interp, &segStart);
        } else {
            sceVu0ScaleVectorXYZ(&interp, &diff, acc / segLen);
            sceVu0AddVector(&interp, &segStart, &interp);
            acc += tr->spacing;
        }

        {
            float t = (float)(i + 1) / (float)tr->steps;
            float scale = tr->startScale * (1.0f - t) + tr->endScale * t;
            interp.w = 1.0f;
            sceVu0UnitMatrix(mat0);
            sceVu0ScaleVectorXYZ(&mat0[0], &basis[0], scale);
            sceVu0ScaleVectorXYZ(&mat0[1], &basis[1], scale);
            sceVu0ScaleVectorXYZ(&mat0[2], &basis[2], scale);
            sceVu0RotMatrixZ(mat0, mat0, ((float)(seed - 0x7FFF) * (1.0f / 32768.0f)) * PI);
            sceVu0ApplyMatrix(&mat0[3], mat2, &interp);
#ifdef TRAIL_ZBIAS
            sceVu0CopyMatrix(mat3, mat0);
            mat3[3].z += -3.0f;
            sceVu0MulMatrix(mat3, mat1, mat3);
#endif
            sceVu0MulMatrix(mat0, mat1, mat0);
        }

        if (SHAPE_RGBA(*draw)[3] != 0) {
            draw->packet = op_shape_draw(SeededTrailImage(tr, seed), draw);
        }
    }
}
