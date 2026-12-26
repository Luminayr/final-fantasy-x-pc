/* Effect 09705 (event scene, light show for 14 weapons): starts the light of the second set of particles at the place
 * of the active weapon. */
#include "looping_particle.h"
#include "externs.h"
#include "p8_api.h"

extern float g_light_positions[][4];
extern char g_msg_s1_hikari2_init[];

int celestial_mirror_find_active_slot(void);

int celestial_mirror_light2_init(Slot80 *part)
{
    int slot;

    effect_debug_log(g_msg_s1_hikari2_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, MIRROR_PARTICLE_LIGHT2);
    slot = celestial_mirror_find_active_slot();
    /* Bug of the original: without an active slot the entry before the table is read; effect_debug_error does
     * nothing. */
    if (slot == -1) {
        effect_debug_error(g_msg_weapon_num);
    }
    sceVu0CopyVector(&part->pose.position.x, g_light_positions[slot]);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.127597004f);
    return 1;
}
