#ifndef FFX_OP_DEFERRED_H
#define FFX_OP_DEFERRED_H

/* Korean International can queue the request itself for a later PATH3 draw.
 * The queue entry holds a copy of the transforms, so callers may reuse them. */
void op_packet_add_ot_deferred(void *pkt, s32 depth, int unused, int isShape, int kind);
enum { OP_DRAW_DEFERRED = 1 };

#define OP_SAVE_TRANSFORMS(copy, req, secondMatrixArg, first, second, field, field2) \
    do { \
        (copy)->matrix = __builtin_memcpy((u8 *)(copy) + (first), (req)->matrix, 64); \
        if ((req)->secondMatrix) \
            (copy)->secondMatrix = __builtin_memcpy((u8 *)(copy) + (second), (req)->secondMatrix, 64); \
    } while (0)
#define OP_DRAW_DEPTH(depth, copy, scale) \
    do { \
        const float *m = (copy)->secondMatrix ? (copy)->secondMatrix : (copy)->matrix; \
        (depth) = (int)(m[14] * (1.0f / m[15]) * 16.0f); \
    } while (0)
#endif
