#include "common.h"

#include "ovl_resident.h"
typedef float Vec4[4] __attribute__((aligned(16)));
typedef Vec4 Mat4[4] __attribute__((aligned(16)));

#include "../../types/OvlDraw70.h"
#include "externs.h"
#include "ffx/oef2.h"

extern void *g_reaper_mdc;
extern void *g_model_draw_work_buf;
extern struct Oef2Hdr *g_effect_oef2;
extern float g_reaper_anchor_mtx[4][4];
extern int g_glow_uv_offset_u;
extern int g_glow_uv_offset_v;
extern int g_glow_uv_step_1;
extern int g_glow_uv_step_2;

sptr op1_mdc_ref_nolight(void *mdc, void *req, void *matrix, void *camera, void *screen, void *texture, float scale, void *localMatrix);

static __inline__ void set_draw(OvlDraw70 *draw, void **tex, int *frame, int intensity, int blend)
{
    draw->workBuffer = *tex;
    draw->baseLevel = intensity;
    draw->blendAlpha = blend;
    draw->vOffset = *frame;
}

static __inline__ void scroll(int *offset, int step1, int step2)
{
    *offset = *offset + step1 + step2;
}

void death_fury_draw_glow_model(float alpha) {
    Mat4 model_mtx;
    Mat4 ref_mtx;
    Mat4 ident_mtx;
    OvlDraw70 draw;
    Mat4 scale_mtx;
    void *glow_texture;

    glow_texture = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_TEXTURES, 5);
    sceVu0UnitMatrix(ref_mtx);
    sceVu0UnitMatrix(ident_mtx);
    ref_mtx[0][0] = 0.0010000001f;
    ref_mtx[1][1] = 0.0010000001f;
    ref_mtx[2][2] = 0.0010000001f;
    memset(&draw, 0, sizeof(draw));
    draw.flags = 28;
    draw.red = 200;
    draw.green = 30;
    draw.blue = 50;
    draw.alpha = (u8)(alpha * 128.0f);
    set_draw(&draw, &g_model_draw_work_buf, &g_glow_uv_offset_v, -128, 68);
    draw.specularAlpha = 0;
    draw.specularBlue = 0;
    draw.specularGreen = 0;
    draw.specularRed = 0;
    draw.lightLevel = 0;
    draw.blendFix = 0;
    draw.uOffset = g_glow_uv_offset_u;
    scroll(&g_glow_uv_offset_u, g_glow_uv_step_1, g_glow_uv_step_2);

    draw.lightPositions = ident_mtx;
    draw.lightColors = ident_mtx;
    mtx_make_scale_uniform(scale_mtx, g_reaper_scale * 0.0010000001f);
    sceVu0MulMatrix(model_mtx, g_reaper_anchor_mtx, scale_mtx);
    op1_mdc_ref_nolight(g_reaper_mdc, &draw, model_mtx, 0, 0, glow_texture, 0.0f, ref_mtx);
}
