#include "common.h"
#include "p8_api.h"

extern int MsGetRamChrDisableZan(int);

int zanmato_target_can_slice(int index)
{
    return MsGetRamChrDisableZan(effect_target_get_chr_id(index)) == 0;
}
