#include "common.h"
#include "p7_overlay.h"

struct Chr;

float doom_get_target_thickness(int chr_id)
{
    int id = MsGetChrModelID(chr_id);
    struct Chr *chr = MsGetChrHandle(chr_id);

    switch (id) {
    case 0x1015:
        return Ch_GetThicknessBtl(chr) + 18.0f;
    case 0x102D:
        return Ch_GetThicknessBtl(chr) + 45.0f;
    case 0x1127:
        return Ch_GetThicknessBtl(chr) + 20.0f;
    case 0x108C:
        return Ch_GetThicknessBtl(chr) + 110.0f;
    case 0x111A:
        return Ch_GetThicknessBtl(chr) + 25.0f;
    case 0x112C:
        return Ch_GetThicknessBtl(chr) + 40.0f;
    default:
        return Ch_GetThicknessBtl(chr);
    }
}
