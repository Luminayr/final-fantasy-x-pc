/* Effect 09541: three white point lights at one place, which are switched on for the model of Seymour; the debug pad
 * can move them. The last function starts the flash at its fixed place. */
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"

extern float g_light_radius;
extern float g_light_pos[4];
extern char g_msg_s1_plight_init[];
extern char g_msg_s1_plight_close[];
extern char g_msg_s1_flash_init[];

extern void effect_debug_pad_transform_ctrl(float *pos, s32 *rot, float *scale);
extern void effect_debug_draw_point(float *, float);

int bevelle_transform_lights_start(void)
{
    int i;

    effect_debug_log(g_msg_s1_plight_init, g_effect_frame);
    g_light_pos[0] = -7.69987011f;
    g_light_pos[1] = -86.8999557f;
    g_light_pos[2] = 57.1000443f;
    g_light_pos[3] = 1.0f;
    Sg_PLightAllocate(3);
    for (i = 0; i < 3; i++) {
        Sg_PLightDefine(i, g_light_pos[0], g_light_pos[1], g_light_pos[2], g_light_radius, 0xFF, 0xFF, 0xFF, i);
    }
    Ch_PLightSetEnable(g_seymour_chr, 7);
    Ch_SetCalcNorm(g_seymour_chr, 1);
    return 1;
}

int bevelle_transform_lights_update(void)
{
    int i;

    effect_debug_pad_transform_ctrl(g_light_pos, 0, 0);
    for (i = 0; i < 3; i++) {
        Sg_PLightDefine(i, g_light_pos[0], g_light_pos[1], g_light_pos[2], g_light_radius, 0xFF, 0xFF, 0xFF, i);
    }
    effect_debug_draw_point(g_light_pos, g_light_radius);
    return 1;
}

int bevelle_transform_lights_end(void)
{
    effect_debug_log(g_msg_s1_plight_close, g_effect_frame);
    Ch_SetCalcNorm(g_seymour_chr, 0);
    Ch_PLightSetEnable(g_seymour_chr, 0);
    Sg_PLightDispose();
    return 1;
}

int bevelle_transform_part0_start(Slot80 *slot)
{
    effect_debug_log(g_msg_s1_flash_init, g_effect_frame);
    StartParticlePart(slot, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(slot, -13.0f, -81.0f, 49.0f);
    SetPartAngles(slot, 0, 0x2000, 0);
    SetPartScale(slot, 0.175595999f);
    return 1;
}
