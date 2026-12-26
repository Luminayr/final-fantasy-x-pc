#include "ovl_resident.h"
#include "yojimbo_scene.h"

void yojimbo_summon_load_gate_tex(void)
{
    void *gate = effect_target_get_handle(2);

    Ch_TextureSetImageBase(gate, -1, 0x3540);
    Ch_TextureSetClutBase(gate, -1, 0x3BD0);
    Ch_TextureLoadImage(gate, -1);
    Ch_TextureLoadClut(gate, -1);
}

#include "shared/func_01B03248_09474.inc.c"
