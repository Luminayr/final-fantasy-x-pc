/* Summoning Bahamut: the model with its fading light, and the start of the trail behind it. The includer defines
 * SCENE_TYPE, the type of the scene. */
#include "ffx/model_work.h"
#include "mdc_draw.h"
#include "model_trail.h"

extern SCENE_TYPE *g_scene_work;
extern MdcHdr *g_bahamut_mdc;

void yiSetBackColor(void *a0);
struct Chr *effect_target_get_handle(int a0);
void effect_target_set_texture_base(int a0, int a1, int a2);
void Ch_TextureLoadImage(struct Chr *a0, int a1);
void Ch_TextureLoadClut(void *a0, int a1);
void effect_copy_screen_camera_mtx(void *a0, void *a1);
void sceVu0MulMatrix(void *a0, void *a1, void *a2);
int sceGsSyncPath(int a0, int a1);
void op_oef2_tex_clut_ovl_trans(u32 a0);
void shape_player_init(ModelTrail *, TrailRes *);

void bahamut_summon_back_color_lerp_step(ModelColorFade *fade)
{
    s32 remaining, duration, elapsed;

    if (fade->remaining > 0) {
        fade->remaining--;
    }
    remaining = fade->remaining;
    duration = fade->duration;
    elapsed = duration - remaining;
    fade->current[0] = (fade->start[0] * remaining + fade->end[0] * elapsed) / duration;
    fade->current[1] = (fade->start[1] * remaining + fade->end[1] * elapsed) / duration;
    fade->current[2] = (fade->start[2] * remaining + fade->end[2] * elapsed) / duration;
    fade->current[3] = 0x80;
    yiSetBackColor(fade->current);
}

void bahamut_summon_build_mdc_model(void)
{
    struct Chr *character = effect_target_get_handle(-1);

    effect_target_set_texture_base(-1, 0x3C00, 0x2EE0);
    op_mdc_all_make_delhide(g_bahamut_mdc, character, 2, Sg_PacketGetPtr());
    effect_target_set_texture_base(-1, -1, -1);
}

void bahamut_summon_draw_fading_model(void)
{
    OverlayDraw draw;
    float transform[4][4];
    float camera[4][4];
    float local[4][4];
    SCENE_TYPE *scene = g_scene_work;
    void *model = scene->model;
    struct Chr *character;

    effect_target_set_texture_base(-1, 0x3C00, 0x2EE0);
    character = effect_target_get_handle(-1);
    Ch_TextureLoadImage(character, -1);
    Ch_TextureLoadClut(character, -1);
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
    {
        int d = 100;
        draw.baseLevel = ((d - scene->set.fadeFrames) * 64) / d;
        draw.lightLevel = (scene->set.fadeFrames * 128 + (100 - scene->set.fadeFrames) * 64) / 100;
    }
    effect_copy_screen_camera_mtx(camera, local);
    sceVu0MulMatrix(transform, local, model);
    sceVu0MulMatrix(transform, camera, transform);
    draw.matrix = transform;
    draw.lightColors = scene->lightColors;
    draw.lightPositions = scene->lightPositions;
    draw.localMatrix = model;
    op1_mdc_draw(g_bahamut_mdc, mdcRequest(&draw), model, local, camera);
    sceGsSyncPath(0, 0);
    effect_target_set_texture_base(-1, -1, -1);
    op_oef2_tex_clut_ovl_trans(0xFFFFFFFFU);
}

void model_trail_init(ModelTrail *trail, TrailRes *resource)
{
    u8 *valid;
    int i;

    shape_player_init(trail, resource);
    trail->endColor.word = 0;
    trail->startColor.word = 0x80808080U;
    trail->head = 0;
    trail->startScale = 1.0f;
    trail->endScale = 1.0f;
    valid = &trail->valid[127];
    for (i = 127; i >= 0; i--) {
        *valid-- = 0;
    }
}
