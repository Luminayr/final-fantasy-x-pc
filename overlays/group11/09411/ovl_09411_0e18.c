/* Effect 09411 (event scene with Klikk): starts the splash at the origin of the scene. */
#include "p8_types.h"
#include "externs.h"

extern P8PObj g_splash_part;

void klikk_appear_start_splash(void)
{
    P8PObj *splash = &g_splash_part;

    particle_mgr_start(&g_particle_mgr, splash, KLIKK_APPEAR_PARTICLE_SPLASH, 0.1f, 0, 0, 0);
    splash->trans.v.x = 0.0f;
    splash->trans.v.y = 0.0f;
    splash->trans.v.z = 0.0f;
    splash->trans.v.w = 1.0f;
}
