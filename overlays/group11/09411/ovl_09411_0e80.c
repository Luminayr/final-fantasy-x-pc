/* Effect 09411 (event scene with Klikk): starts the ripples on the ground under the actor, turned as he is and moved
 * 5 units on x and z. */
#include "p8_types.h"
#include "externs.h"

extern P8PObj g_ripples_part;

extern void effect_target_get_pos(int, void *, int);
extern float effect_target_get_yaw(int);

void klikk_appear_start_ripples(void)
{
    P8PObj *ripples = &g_ripples_part;

    particle_mgr_start(&g_particle_mgr, ripples, KLIKK_APPEAR_PARTICLE_RIPPLES, 0.1f, 0, 0, 0);
    effect_target_get_pos(-1, ripples->trans.f, 3);
    ripples->trans.v.y -= 0.5f;
    ripples->rot.v.y = effect_target_get_yaw(-1);
    ripples->offset.v.x = -5.0f;
    ripples->offset.v.z = -5.0f;
}
