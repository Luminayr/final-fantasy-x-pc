/* Effect 09475 (Kozuka): draws a knife that sticks in the target and fades out. */
#include "ffx/model_work.h"
#include "triangle_scene.h"
#include "mdc_draw.h"
#include "p8_math.h"
#include "ovl_resident.h"

extern void effect_copy_screen_camera_mtx(void *, void *);
extern void effect_get_light_color_mtx(void *);
extern void effect_get_light_dir_mtx(void *);

void kozuka_draw_embedded_knife(Matrix model)
{
    int opaque;
    OverlayDraw draw;
    float model_screen_mtx[4][4];
    float screen_mtx[4][4];
    float camera_mtx[4][4];
    float lightColors[4][4];
    float lightDirections[4][4];
    TriangleScene *scene = g_scene;

    draw.flags = 28;
    draw.workBuffer = Sg_PacketGetPtr();
    draw.blend.alpha = 68;
    draw.blend.fix = 128;
    draw.x0A = 0;
    draw.u = 0;
    draw.v = 0;
    draw.red = 128;
    draw.green = 128;
    draw.blue = 128;
    draw.textureOffsets.texture = 0;
    draw.textureOffsets.palette = 0;
    draw.alpha = fade_level(128, 0, scene->fadeFrames, TRIANGLE_FADE_FRAMES);
    opaque = 128;
    draw.baseLevel = opaque;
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
    draw.lightLevel = 0;
    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    sceVu0MulMatrix(model_screen_mtx, camera_mtx, model);
    sceVu0MulMatrix(model_screen_mtx, screen_mtx, model_screen_mtx);
    effect_get_light_color_mtx(lightColors);
    effect_get_light_dir_mtx(lightDirections);

    draw.matrix = model_screen_mtx;
    draw.lightColors = lightColors;
    draw.lightPositions = lightDirections;
    draw.localMatrix = model;
    op1_mdc_draw(g_embedded_knife_mdc, mdcRequest(&draw), model, camera_mtx, screen_mtx);
}
