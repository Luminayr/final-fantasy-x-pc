#include "three_pass_mesh_state.h"
#include "p8_math.h"

typedef MeshEffect09630 MeshSceneWork;
#include "mesh_blend.inc.c"

#include "ovl_resident.h"
#include "p8_api.h"
extern MeshEffect09630 *g_scene_work;
extern struct MdcHdr *g_shiva_mdc;
extern struct MdcHdr *g_prop_mdc;

void effect_gs_set_test_tex1_zbuf_clamp(void);
void mesh_draw_two_pass(void *, void *, void *, void *, void *, void *, s32, s32, s32);

void dark_shiva_summon_blend_draw_task(P8Task *task) {
    float screenMatrix[4][4] __attribute__((aligned(16)));
    float cameraMatrix[4][4] __attribute__((aligned(16)));
    float normalMatrix[4][4] __attribute__((aligned(16)));
    float lightColors[4][4] __attribute__((aligned(16)));
    float overlayMatrix[4][4] __attribute__((aligned(16)));
    MeshEffect09630 *work = g_scene_work;
    s32 finalWeight;
    s32 overlayWeight;
    void *chr;

    wrap_angle(&work->mesh.rotation.vectors.overlay[1], 0.062831856f);

    effect_camera_get_slot(0);
    sceVu0UnitMatrix(overlayMatrix);
    mtx_rot_zxy(overlayMatrix, work->mesh.rotation.vectors.overlay);
    effect_copy_screen_camera_mtx(screenMatrix, cameraMatrix);

    advance_mesh_blend(work);
    finalWeight = work->blend.finalWeight;
    overlayWeight = work->blend.overlayWeight;
    effect_get_light_color_mtx(lightColors);
    effect_gs_set_test_tex1_zbuf_clamp();

    chr = effect_target_get_handle(-1);
    Ch_TextureSetImageBase(chr, -1, 15360);
    Ch_TextureSetClutBase(chr, -1, 12000);
    Ch_TextureLoadImage(chr, -1);
    Ch_TextureLoadClut(chr, -1);
    sceVu0UnitMatrix(normalMatrix);
    mtx_rot_zxy(normalMatrix, work->poses[0].rotation.f);
    mesh_draw_two_pass(chr, g_shiva_mdc, work->transforms[0].r, normalMatrix, lightColors, overlayMatrix, finalWeight, overlayWeight, 1);

    chr = effect_target_get_handle(1);
    Ch_TextureSetImageBase(chr, -1, 15360);
    Ch_TextureSetClutBase(chr, -1, 12000);
    Ch_TextureLoadImage(chr, -1);
    Ch_TextureLoadClut(chr, -1);
    sceVu0UnitMatrix(normalMatrix);
    mtx_rot_zxy(normalMatrix, work->poses[1].rotation.f);
    mesh_draw_two_pass(chr, g_prop_mdc, work->transforms[1].r, normalMatrix, lightColors, overlayMatrix, finalWeight, overlayWeight, 0);
    mesh_draw_two_pass(chr, g_prop_mdc, work->transforms[1].r, normalMatrix, lightColors, overlayMatrix, finalWeight, overlayWeight, 1);
    effect_gs_restore_test_zbuf();
}
