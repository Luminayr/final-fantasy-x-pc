/* Effect 09705 (event scene, light show for 14 weapons): each weapon has a timeline and two effect flags, one that
 * starts it and one that ends it. The update steps the timelines whose flag is set. Below are the bluish white flash
 * of the screen and the start of a sparkle, whose place depends on the weapon that is active now. */
#include "looping_particle.h"
#include "timed_effect.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
typedef struct SlotPair {
    int a;
    int b;
} SlotPair;

extern int g_active_tt_scene_index;
extern float g_first_sparkle_positions[][4];
extern float g_second_sparkle_positions[][4];
extern Slot80 g_sparkle_parts[];
extern int g_effect_flags[28];
extern int g_tt_scene_ended[14];
extern int g_fill_flash_countdown;
extern TtRing g_tt_scenes[14];
extern char g_msg_s1_fill_flash_init[];
extern char g_msg_s1_fill_flash_close[];
extern char g_msg_s1_kirakira2_init[];

void Sg_Flash(int, int, int, int);
int timed_effect_ring_end(TtRing *);

int celestial_mirror_find_active_slot(void)
{
    int i;
    for (i = 0; i < 14; i++) {
        if (g_effect_flags[i * 2] == 1 && g_effect_flags[i * 2 + 1] == 0) {
            return i;
        }
    }
    return -1;
}

void celestial_mirror_update_weapon_rings(void)
{
    int i, flag;

    for (i = 0; i < 28; i++) {
        g_effect_flags[i] = AtelGetEffectFlag(i);
    }
    for (i = 0, flag = 0; i < 14; i++, flag += 2) {
        if (g_effect_flags[flag] != 0 && g_tt_scene_ended[i] == 0) {
            timed_effect_ring_update(&g_tt_scenes[i]);
        }
    }
    for (i = 0, flag = 0; i < 14; i++, flag += 2) {
        if (g_effect_flags[flag + 1] != 0 && g_tt_scene_ended[i] == 0) {
            timed_effect_ring_end(&g_tt_scenes[i]);
            g_tt_scene_ended[i]++;
        }
    }
    g_active_tt_scene_index = celestial_mirror_find_active_slot();
}

int celestial_mirror_fill_flash_init(void)
{
    effect_debug_log(g_msg_s1_fill_flash_init, g_effect_frame);
    g_fill_flash_countdown = 0x80;
    Sg_Flash(0x2C, 0xDC, 0xF2, 0xFF);
    return 1;
}

int celestial_mirror_fill_flash_update(void)
{
    g_fill_flash_countdown -= 2;
    g_fill_flash_countdown = (g_fill_flash_countdown < 0) ? 0 : (g_fill_flash_countdown > 0x80) ? 0x80 : g_fill_flash_countdown;
    return g_fill_flash_countdown != 0;
}

int celestial_mirror_fill_flash_close(void)
{
    effect_debug_log(g_msg_s1_fill_flash_close, g_effect_frame);
    return 1;
}

int celestial_mirror_sparkle2_init(Slot80 *part)
{
    int index;
    int slot;

    effect_debug_log(g_msg_s1_kirakira2_init, g_effect_frame);
    index = part - g_sparkle_parts;
    slot = celestial_mirror_find_active_slot();
    /* Bug of the original: without an active slot the entry before the table is read; effect_debug_error does
     * nothing. */
    if (slot == -1) {
        effect_debug_error(g_msg_weapon_num);
    }
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, MIRROR_PARTICLE_SPARKLE2);
    if (index == 0) {
        sceVu0CopyVector(&part->pose.position.x, g_first_sparkle_positions[slot]);
    } else {
        sceVu0CopyVector(&part->pose.position.x, g_second_sparkle_positions[slot]);
    }
    if (slot >= 2 && slot < 6) {
        SetPartAngles(part, 0, 0, -0x4000);
    } else {
        SetPartAngles(part, 0, 0, 0);
    }
    SetPartScale(part, 0.127597004f);
    return 1;
}
