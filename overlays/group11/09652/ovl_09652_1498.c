/* Effect 09652 (Oblivion): the start entry of the short version; 09198 is the full one. It links the effect archive
 * of the overlay with a second data block and hands the scene program stored in it to the resident Opus interpreter.
 * The archive holds one program, 24 textures, two models, one vibration pattern, sounds and one particle set. The
 * callbacks for the particles are in the two runtime files next to this one. */
#include "v6_runtime.h"

extern Oef2Hdr g_effect_oef2;
extern u8 g_work_mem[];
extern struct Oef2Hdr g_tex_data_oef2;

OvlR6Obj *opu_init(int a, void *b, Oef2Hdr *c, void *d, int e, int f, int g);
void opus_ovl_init(OvlR6Obj *);
void op_oef2_set(Oef2Hdr *, void *);

void opus_ovl_boot_with_bank_late(int effectKey)
{
    V6DebugState *debug = &g_OpDebugControls;
    void *end = g_work_mem;
    Oef2Hdr *effect;
    void *script;

    if (g_OpDebugMode == 0) {
        (&g_OpusHandlePool)->ovl = &g_effect_oef2;
    } else if (debug->h40 & 0x10) {
        (&g_OpusHandlePool)->ovl = debug->wA8;
    } else {
        (&g_OpusHandlePool)->ovl = &g_effect_oef2;
    }
    effect = (&g_OpusHandlePool)->ovl;
    op_oef2_set2(effect);
    script = op_oef2_a_get(effect, OEF2_TABLE_SCRIPTS, 0);
    op_oef2_set(effect, &g_tex_data_oef2);
    opus_ovl_init(opu_init(1, script, effect, end, 0x200, 0, effectKey));
}
