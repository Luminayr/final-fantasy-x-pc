/* Effect 09724 (Icefall, Winter Storm, Krysta, Ice Gem): draw callbacks for two shapes of the ice, which reflect a
 * texture. They differ in the shape, in the turn of the reflection (0.94 or 0) and in where the particle keeps its
 * colour. 09484 uses the same. */
#include "common.h"
#include "oef_texture.h"
#include "ffx/types.h"
#include "externs.h"

extern HeapMgr *g_PppCurrentHeapMgr;

extern void vu0_env_tri_set_rot(float, float);
extern void vu0_env_tri_draw(OmdH *, float (*)[4], u64, int, int);

void effect_env_tri_draw_shape1_rot094(ScriptWork *work, int arg)
{
    T6_LtRes *resources;
    s16 *color;
    float (*matrix)[4];
    Oef2Texture *texture;

    vu0_env_tri_set_rot(0.94f, g_env_tri_rot_y);
    matrix = work->m50;
    color = (s16 *)(work->data + 0x70);
    resources = g_PppCurrentHeapMgr->res;
    texture = oef2Texture(&g_effect_oef2_data, 0);
    vu0_env_tri_draw(DISC_PTR(OmdH, resources[2].shape), matrix, texture->header.tex0, color[3] >> 7, 1);
}

void effect_env_tri_draw_shape8_rot0(ScriptWork *work, int arg)
{
    T6_LtRes *resources;
    s16 *color;
    float (*matrix)[4];
    Oef2Texture *texture;

    vu0_env_tri_set_rot(0.0f, g_env_tri_rot_y);
    matrix = work->m50;
    color = (s16 *)(work->data + 0x90);
    resources = g_PppCurrentHeapMgr->res;
    texture = oef2Texture(&g_effect_oef2_data, 0);
    vu0_env_tri_draw(DISC_PTR(OmdH, resources[17].shape), matrix, texture->header.tex0, color[3] >> 7, 1);
}
