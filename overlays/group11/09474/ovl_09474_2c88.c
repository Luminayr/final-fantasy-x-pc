/* 09474, Yojimbo is summoned: draws the model of Yuna. During 100 frames its own colors come up from half to full,
 * while the light on it goes out. */
#include "mdc_draw.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "yojimbo_scene.h"
extern MdcHdr *g_yuna_mdc;

void yojimbo_summon_draw_yuna_mdc_task(P8Task *task) {
    OverlayDraw draw;
    float model_screen_mtx[16];
    float screen_mtx[16];
    float camera_mtx[16];
    YojimboWork *w = g_scene;
    void *chr;
    float (*model)[4];

    effect_target_set_texture_base(0, 0x3C00, 0x2EE0);
    chr = effect_target_get_handle(0);
    Ch_TextureLoadImage(chr, -1);
    Ch_TextureLoadClut(chr, -1);

    if (w->yunaFadeFrames > 0) {
        w->yunaFadeFrames -= 1;
    }

    model = &w->yunaMatrix.r[0].f;
    draw.flags = 0x5C;
    draw.workBuffer = Sg_PacketGetPtr();
    draw.blend.alpha = 0x44;
    draw.blend.fix = 0x80;
    draw.x0A = 0;
    draw.textureOffsets.texture = 0;
    draw.textureOffsets.palette = 0;
    draw.u = 0;
    draw.v = 0;
    draw.red = 0x80;
    draw.green = 0x80;
    draw.blue = 0x80;
    draw.alpha = 0x80;
    draw.specular[0] = 0;
    draw.specular[1] = 0;
    draw.specular[2] = 0;
    draw.specular[3] = 0;
    draw.packet = 0;
    draw.points = 0;
    draw.normals = 0;
    draw.x40[0] = 0;
    draw.x40[1] = 0;
    draw.secondMatrix = 0;
    draw.x48 = 0;
    draw.baseLevel = fade_level(64, 128, w->yunaFadeFrames, 100);
    draw.lightLevel = fade_level(64, 0, w->yunaFadeFrames, 100);

    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    sceVu0MulMatrix(model_screen_mtx, camera_mtx, model);
    sceVu0MulMatrix(model_screen_mtx, screen_mtx, model_screen_mtx);

    draw.matrix = model_screen_mtx;
    draw.lightColors = w->lightColors;
    draw.lightPositions = w->lightPositions;
    draw.localMatrix = model;

    op1_mdc_draw(g_yuna_mdc, mdcRequest(&draw), model, camera_mtx, screen_mtx);
    sceGsSyncPath(0, 0);
    effect_target_set_texture_base(0, -1, -1);
}
