/* Effect 09524: turns the second and the third light of the characters to fixed directions and sets them to double
 * strength, with the ambient light at zero. All three then fade to black within 5 frames. */
#include "ovl_vec.h"
#include "light_mgr.h"
#include "p8_api.h"

extern LightMgr g_light_mgr;

void baaj_spark_multi_light_cb(void)
{
    Vec4 pitch_yaw;
    Vec4 color;
    /* DEBT(FAKE): keeps the zero in a register; with 0.0f in its places 16 instructions
     * off, in chains a = b = 0.0f 17 to 24 */
    float zero = 0.0f;
    LightSlot *light;

    pitch_yaw.x = zero;
    pitch_yaw.y = -2.3911011f;
    effect_light_mgr_set_dir(&g_light_mgr, 1, &pitch_yaw.x, 1);

    pitch_yaw.x = zero;
    pitch_yaw.y = 1.7453293f;
    effect_light_mgr_set_dir(&g_light_mgr, 2, &pitch_yaw.x, 1);

    light = &g_light_mgr.col[1];
    light->cur[0] = 2.0f;
    light->cur[1] = 2.0f;
    light->cur[2] = 2.0f;
    light = &g_light_mgr.col[2];
    light->cur[0] = 2.0f;
    light->cur[1] = 2.0f;
    light->cur[2] = 2.0f;
    light = &g_light_mgr.col[3];
    light->cur[0] = zero;
    light->cur[1] = zero;
    light->cur[2] = zero;
    color.x = zero;
    color.y = zero;
    color.z = zero;
    effect_light_mgr_set_color(&g_light_mgr, 1, &color.x, 5);
    effect_light_mgr_set_color(&g_light_mgr, 2, &color.x, 5);
    effect_light_mgr_set_color(&g_light_mgr, 3, &color.x, 5);
}
