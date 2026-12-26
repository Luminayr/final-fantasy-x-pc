/* Effect 09489 (Ultima Fury): the flag is one of the main program, bit 1 of g_OpSysFlags.bE. */
#include "common.h"

extern void op_et_notice3_origin_on(void);

int ego_effect_cleanup_clear_flag(void)
{
    op_et_notice3_origin_on();
    return 0;
}
