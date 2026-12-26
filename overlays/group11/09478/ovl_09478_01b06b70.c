/* Overlay 09478: Zanmato, the giant blade with its reflection, the smoke at its tip and the flash of the slash. */
#include "ffx/int64.h"
#include "vu0.h"
#include "p8_math.h"
#include "paired_scene.h"
#include "animated_particle_slot.h"
#include "effect_script.h"
#include "ffx/mdc_model.h"

#include "ovl_resident.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "color_flash.h"
#include "zanmato_particles.h"

#define COPY_VEC(dst, src) MMI_COPY_VEC_A3(dst, src)

extern Scene9478 *g_scene;
extern MdcHdr *g_blade_mdc;
extern struct P8PppMgr g_particle_mgr;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

extern void zanmato_get_blade_tip_pos(float *out);

extern void effect_gs_set_test_greater_zbuf_clamp(void);
extern void mesh_draw_lit_entry(void *, void *, float (*)[4], float (*)[4], void *, s32);
extern void effect_gs_restore_test_zbuf_nowait(void);
extern void zanmato_draw_blade_reflection(struct Chr *, void *, float (*)[4], float (*)[4], float (*)[4], float (*)[4],
                                          u64, s32, float);

/* Two puffs of smoke a frame at the tip of the blade; the first register of the script is the time they have left. */
void zanmato_blade_smoke_cb(EffectScript *script)
{
    float tip[4];
    s32 alpha;
    s32 i;

    zanmato_get_blade_tip_pos(tip);
    if (script->reg[0].number > 0) {
        script->reg[0].number--;
    }
    alpha = fade_level(0x80, 0, script->reg[0].number, 80);

    i = 0;
    do {
        AnimatedParticleSlot *spark = animated_particle_pool_alloc();
        if (spark == 0) {
            break;
        }
        shape_player_init(&spark->animation, op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, ZANMATO_SPRITE_SMOKE));
        COPY_VEC(spark->pos, tip);
        spark->pos[0] += op_random(2.0f);
        spark->pos[2] += op_random(2.0f);
        spark->velocity[0] = op_random(0.03f);
        spark->velocity[1] = op_random(0.04f) + 0.1f;
        spark->velocity[2] = op_random(0.03f);
        spark->angle = op_random(PI);
        spark->acceleration[0] = spark->velocity[0] * -0.01f;
        spark->acceleration[1] = 0.003f;
        spark->acceleration[2] = spark->velocity[2] * -0.01f;
        spark->accelerationScale = 1.0f;
        spark->baseScale = op_random(0.025f) + 0.1f;
        spark->life = 32;
        spark->colorDuration = 0;
        spark->endColor.rgba[3] = alpha;
        i++;
    } while (i < 2);
}

void zanmato_slash_flash_start(void)
{
    Scene9478 *work = g_scene;
    ParticlePoseView *particle = &work->scene.particles.poses[5];
    ColorTrack *color_flash;

    particle_mgr_start(&g_particle_mgr, particle, ZANMATO_PARTICLE_SLASH_FLASH, 0.006f, 0, 0, 0);
    particle->rotation[1] = work->scene.heading;
    effect_target_get_bone_pos(-1, 76, 0, particle->translation);

    particle = &work->scene.particles.poses[9];
    particle_mgr_start(&g_particle_mgr, particle, ZANMATO_PARTICLE_SLASH_GROUND, 0.03f, 60, 0, 0);
    COPY_VEC(particle->translation, work->scene.origin.f);
    particle->translation[1] -= 0.5f;
    particle->rotation[1] = work->scene.heading;

    color_flash = &work->scene.effects.screen.flashes[0];
    set_flash(color_flash, 128, 128, 0, 0);
    effect_color_flash_start(color_flash, 20);
    effect_screen_fade_gray_start(&work->scene.effects.screen.fades[1], 0.7f, 0.5f, 30, 0);
}

void zanmato_blade_draw_task(P8Task *task)
{
    float bladeMatrix[4][4];
    float reflectionMatrix[4][4];
    float envMatrix[4][4];
    float textureMatrix[4][4];
    float normalMatrix[4][4];
    float lightColors[4][4];
    float offset[4];
    Scene9478 *work = g_scene;
    void *chr_handle = effect_target_get_handle(0);
    MdcHdr *blade;
    u64 *tex0;

    Ch_TextureSetImageBase(chr_handle, -1, 15360);
    Ch_TextureSetClutBase(chr_handle, -1, 12000);
    Ch_TextureLoadImage(chr_handle, -1);
    Ch_TextureLoadClut(chr_handle, -1);
    sceGsSyncPath(0, 0);
    effect_gs_set_test_greater_zbuf_clamp();

    /* part 0 of the model and parts 1 and 2 part evenly, 0.08 units a frame; the whole blade goes in the direction of
     * part 0, faster and faster */
    work->scene.offsetY -= 0.08f;
    work->scene.offsetZ -= 0.004f;
    /* after reflectionDelay the reflection turns for reflectionFrames, 1.8 degrees a frame */
    if (work->scene.reflectionDelay > 0) {
        work->scene.reflectionDelay--;
    } else if (work->scene.reflectionFrames > 0) {
        work->scene.reflectionFrames--;
        wrap_angle(&work->scene.angle, 0.031415928f);
    }

    offset[0] = 0.0f;
    offset[1] = -work->scene.offsetY;
    offset[2] = -work->scene.offsetZ;
    offset[3] = 1.0f;
    sceVu0UnitMatrix(bladeMatrix);
    mtx_rot_zxy(bladeMatrix, work->scene.poses[1].rotation.f);
    sceVu0ApplyMatrix(offset, bladeMatrix, offset);
    {
        float half = 0.5f;
        VU0_SCALE_XYZW_VF1_INPLACE(offset, half);
    }
    VU0_ADD_XYZ_INPLACE(work->scene.transforms[1].m[3], offset);

    offset[0] = 0.0f;
    offset[1] = work->scene.offsetY;
    offset[2] = work->scene.offsetZ;
    offset[3] = 1.0f;
    sceVu0UnitMatrix(bladeMatrix);
    mtx_rot_zxy(bladeMatrix, work->scene.poses[1].rotation.f);
    sceVu0ApplyMatrix(offset, bladeMatrix, offset);
    sceVu0CopyMatrix(bladeMatrix, work->scene.transforms[1].m);
    VU0_ADD_XYZ_INPLACE(bladeMatrix[3], offset);

    blade = g_blade_mdc;
    effect_get_light_color_mtx(lightColors);
    {
        void *bladeEntry = &blade->entries[0];
        sceVu0UnitMatrix(normalMatrix);
        mtx_rot_zxy(normalMatrix, work->scene.poses[0].rotation.f);

        mesh_draw_lit_entry(chr_handle, bladeEntry, work->scene.transforms[1].m, normalMatrix, lightColors, 128);
        mesh_draw_lit_entry(chr_handle, &blade->entries[1], bladeMatrix, normalMatrix, lightColors, 128);
        mesh_draw_lit_entry(chr_handle, &blade->entries[2], bladeMatrix, normalMatrix, lightColors, 128);
    }
    effect_gs_restore_test_zbuf_nowait();
    effect_gs_set_overlay_blend_state();

    sceVu0UnitMatrix(reflectionMatrix);
    sceVu0RotMatrixX(reflectionMatrix, reflectionMatrix, -HALF_PI);
    sceVu0RotMatrixY(reflectionMatrix, reflectionMatrix, HALF_PI);
    reflectionMatrix[3][0] = 1400.0f;
    reflectionMatrix[3][1] = -900.0f - work->scene.offsetY * 80.0f;
    reflectionMatrix[3][2] = -420.0f;

    sceVu0UnitMatrix(envMatrix);
    mtx_rot_zxy(envMatrix, work->scene.poses[1].rotation.f);
    sceVu0UnitMatrix(textureMatrix);
    sceVu0RotMatrixY(textureMatrix, textureMatrix, work->scene.angle);

    {
        MdcHdr *model = g_blade_mdc;
        tex0 = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_TEXTURES, 11);
        zanmato_draw_blade_reflection(chr_handle, &model->entries[2], bladeMatrix, reflectionMatrix, envMatrix, textureMatrix, *tex0, 96, 80.0f);
    }
    effect_gs_restore_test_zbuf();

    Ch_TextureSetImageBase(chr_handle, -1, -1);
    Ch_TextureSetClutBase(chr_handle, -1, -1);
}
