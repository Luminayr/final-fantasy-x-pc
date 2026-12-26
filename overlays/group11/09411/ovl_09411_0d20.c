/* Effect 09411 (event scene with Klikk): starts the two sprays at the actor. Both are the same particle and follow
 * attach point 2 of his model; only the sideways offset differs, 650 units of the model to one side and to the
 * other. */
#include "p8_types.h"
#include "externs.h"

extern P8PObj g_spray_parts[2];

extern void klikk_appear_attach_opt2_cb(P8PObj *);

void klikk_appear_start_spray(void)
{
    P8PObj *spray = &g_spray_parts[0];

    particle_mgr_start(&g_particle_mgr, spray, KLIKK_APPEAR_PARTICLE_SPRAY, 0.02f, 0, 0, 0);
    spray->on_tick = klikk_appear_attach_opt2_cb;
    spray->offset.v.x = 3000.0f;
    spray->offset.v.y = 100.0f;
    spray->offset.v.z = 650.0f;

    spray++;
    particle_mgr_start(&g_particle_mgr, spray, KLIKK_APPEAR_PARTICLE_SPRAY, 0.02f, 0, 0, 0);
    spray->on_tick = klikk_appear_attach_opt2_cb;
    spray->offset.v.x = 3000.0f;
    spray->offset.v.y = 100.0f;
    spray->offset.v.z = -650.0f;
}
