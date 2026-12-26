#include "p6_ring.h"

extern EgoClass g_ego_vec_stk_class; /* EgoVecStk */

typedef struct {
    EgoSourceRing *stack; /* 0x00 */
    EgoNode *parent;      /* 0x04 */
    u8 *storage;          /* 0x08 */
    u16 capacity;         /* 0x0C */
    u16 stride;           /* 0x0E */
    EgoNode *source;      /* 0x10 */
} EgoVecStkInit;

void EgoVecStk_init(EgoVecStkInit *args)
{
    EgoAttachNode(&args->stack->ring.node, args->parent, &g_ego_vec_stk_class);
    args->stack->ring.capacity = args->capacity;
    args->stack->source = args->source;
    args->stack->ring.storage = args->storage;
    args->stack->ring.stride = args->stride;
    args->stack->ring.usedCount = 0;
    args->stack->ring.writeIndex = 0;
    args->stack->ring.readIndex = 0;
}
