/* Effect 09705 (event scene, light show for 14 weapons): starts one of the two sparkles of the first set of particles
 * at the place of the active weapon. The weapons 2 to 5, 12 and 13 have it turned. */
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"

extern float g_first_sparkle_positions[][4];
extern float g_second_sparkle_positions[][4];
extern Slot80 g_sparkle_parts[];
extern char g_msg_s1_kirakira_init[];

int celestial_mirror_find_active_slot(void);

int celestial_mirror_sparkle_init(Slot80 *part)
{
    int index;
    int slot;

    effect_debug_log(g_msg_s1_kirakira_init, g_effect_frame);
    index = part - g_sparkle_parts;
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, MIRROR_PARTICLE_SPARKLE);
    slot = celestial_mirror_find_active_slot();
    /* Bug of the original: without an active slot the entry before the table is read; effect_debug_error does
     * nothing. */
    if (slot == -1) {
        effect_debug_error(g_msg_weapon_num);
    }
    if (index == 0) {
        sceVu0CopyVector(&part->pose.position.x, g_first_sparkle_positions[slot]);
    } else {
        sceVu0CopyVector(&part->pose.position.x, g_second_sparkle_positions[slot]);
    }
    if (slot >= 2 && slot < 6) {
        SetPartAngles(part, 0, 0, -0x4000);
    } else if (slot >= 12 && slot < 14) {
        SetPartAngles(part, 0, 0x4718, 0x4718);
    } else {
        SetPartAngles(part, 0, 0, 0);
    }
    SetPartScale(part, 0.127597004f);
    return 1;
}
