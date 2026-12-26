/* The same in 21 overlays (units.json lists them), here for 09526 (Jecht Beam): two functions of the Ego runtime, the
 * visit of a vector node and the matrix of a rotation. */
#include "common.h"

extern float eff_sin_t[];

#define P6_SIN(a) eff_sin_t[((a) & 0xFFFF) >> 4]
#define P6_COS(a) eff_sin_t[((a) + 0x4000 & 0xFFFF) >> 4]

void EgoIVec_visit_thunk(void *m);
void ego_mtx_mul(float (*dst)[4], float (*a)[4], float (*b)[4]);

/* Built without optimization: `register` keeps the parameters out of the stack, so it stands in the original. */
void ego_ivec_visit(register void *node, register unsigned char mark)
{
    struct {
        void *node;
        unsigned char done;
        unsigned char mark;
    } args;

    args.node = node;
    args.mark = mark;
    EgoIVec_visit_thunk(&args);
}

#include "shared/func_01B088C8_09047.inc.c"
