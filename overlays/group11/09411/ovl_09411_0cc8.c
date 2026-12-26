/* Effect 09411 (event scene with Klikk): keeps a spray at attach point 2 of the actor, turned as that point is. */
#include "p8_types.h"
#include "vu0.h"
#include "p8_api.h"

struct Chr;
extern void Ch_OptposGetMatrix(struct Chr *a, s32 b, sptr c, void *d);

void klikk_appear_attach_opt2_cb(P8PObj *spray)
{
    Ch_OptposGetMatrix(effect_target_get_handle(-1), 2, 0, spray->basis.matrix);
    spray->mode = 2;
    MMI_COPY_VEC_A3(&spray->trans, &spray->basis.mtx[3]);
}
