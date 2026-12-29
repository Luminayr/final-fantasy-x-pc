/* Shared P6 -O0 helper (137 instances): VU0 4x4 matrix multiply with lock/unlock. */
#include "shared/ego/effect_scheduler.h"
#include "shared/battle/resident_api.h"
#include "shared/draw/vu0_overlay.h"


void ego_mtx_mul(register void *out, register void *m0, register void *m1)
{
    DIntr();
    OVL_MUL_MATRIX_NR(out, m0, m1);
    EIntr();
}
