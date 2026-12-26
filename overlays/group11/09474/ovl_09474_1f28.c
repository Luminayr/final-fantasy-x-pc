#include "ffx/model_work.h"
#include "common.h"
#include "p8_api.h"

extern struct MdcHdr *g_yuna_mdc;

struct Chr;

void yojimbo_summon_capture_yuna_mdc(void)
{
    void *chr = effect_target_get_handle(0);

    effect_target_set_texture_base(0, 0x3C00, 0x2EE0);
    op_mdc_all_make_delhide(g_yuna_mdc, chr, 2, Sg_PacketGetPtr());
    effect_target_set_texture_base(0, -1, -1);
}
