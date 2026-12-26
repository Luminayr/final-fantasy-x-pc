/* Shared: draws the last particle, the curves and the trails after the 3D ordering table. The game calls it with two
 * values that it does not use. */
#include "scene_objects.h"

extern void *g_saved_ppp_packet_ptr;
extern Slot80 g_after_ot3d_part;
extern u8 *g_pppPacketPtr;

void scene_ppp_step_part(Slot80 *);
void scene_curve_pool_draw(void);
void scene_line_trail_pool_draw(void);

void scene_after_ot3d_draw_pools(void *unused0, void *unused1)
{
    g_pppPacketPtr = g_saved_ppp_packet_ptr;
    scene_ppp_step_part(&g_after_ot3d_part);
    scene_curve_pool_draw();
    scene_line_trail_pool_draw();
}
