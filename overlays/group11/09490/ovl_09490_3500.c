#include "trail_scene.h"
#include "p8_math.h"

void reels_aurochs_throw_flash_start(void) {
    TrailScene *work = g_scene;
    P8PObj *sub = &work->objects[2];

    particle_mgr_start(&g_particle_mgr, sub, REELS_AUROCHS_THROW_FLASH, 0.1f, 0, 0, 0);
    effect_caster_weapon_get_pos(sub->trans.f);
    sub->rot.v.x = PI / 100.0f;
    sub->rot.v.y = work->yaw;
    sub->offset.v.y = 4.0f;
}
