#ifndef FFX_EGO_TRAIL_H
#define FFX_EGO_TRAIL_H

#include "p6_overlay.h"
#include "p6_ring.h"

/* Ribbon behind a moving point: EgoVecStk collects the positions, EgoDttTail draws them. */

/* Ring buffer of the last positions of `source` (EgoVecStk). */
typedef EgoSourceRing EgoVecStk;

typedef struct {
    EgoVecStk *history;
    EgoNode *parent;
    void *data;
    u16 capacity;
    u16 elementSize;
    EgoNode *source;
} EgoVecStkInit;

typedef struct EgoDttTail {
    EgoNode node;
    EgoVecStk *history;         /* 0x1C */
    s16 priority;               /* 0x20 */
    u8 pad22[2];
} EgoDttTail;

typedef struct EgoDttTailInit {
    EgoDttTail *tail;
    EgoNode *parent;
    EgoVecStk *history;
} EgoDttTailInit;

/* Position that is the sum of two others. */
typedef struct EgoSumVec {
    EgoVec base;
    EgoVec *a, *b;              /* 0x30 */
    u8 pad38[8];
} EgoSumVec;


extern void EgoVecStk_init(void *);
extern void EgoVecStk_detach(void *);
extern void EgoDttTail_init(EgoDttTailInit *);
extern void EgoDttTail_detach(void *);
extern void EgoSumVec_init(void *);
extern void EgoSumVec_detach_thunk(void *);

static __inline__ void ego_vec_stk_init(EgoVecStk *history, EgoNode *parent, void *data, u16 capacity, u16 elementSize,
                                        EgoVec *source)
{
    EgoVecStkInit args;
    args.history = history;
    args.parent = parent;
    args.data = data;
    args.capacity = capacity;
    args.elementSize = elementSize;
    args.source = &source->node;
    EgoVecStk_init(&args);
}

static __inline__ void ego_vec_stk_detach(EgoVecStk *history)
{
    EgoVecStk *arg = history;
    EgoVecStk_detach(&arg);
}

static __inline__ void ego_dtt_tail_init(EgoDttTail *tail, EgoNode *parent, EgoVecStk *history)
{
    EgoDttTailInit args;
    args.tail = tail;
    args.parent = parent;
    args.history = history;
    EgoDttTail_init(&args);
}

static __inline__ void ego_dtt_tail_detach(EgoDttTail *tail)
{
    EgoDttTail *arg = tail;
    EgoDttTail_detach(&arg);
}

static __inline__ void ego_sum_vec_init(EgoSumVec *position, EgoNode *parent, EgoVec *a, EgoVec *b)
{
    struct { EgoSumVec *position; EgoNode *parent; EgoVec *a, *b; } args;
    args.position = position;
    args.parent = parent;
    args.a = a;
    args.b = b;
    EgoSumVec_init(&args);
}

static __inline__ void ego_sum_vec_detach(EgoSumVec *position)
{
    EgoSumVec *arg = position;
    EgoSumVec_detach_thunk(&arg);
}

#endif
