/* Effect 09607 (Hellfire): two points for the camera to look at, 50 and 10 units above the ground. */
#include "common.h"

extern float g_slab_throw_camera_target_end[3];
extern float g_hit_camera_target[3];

void dark_hellfire_ground_cam_local(float *out);

void dark_hellfire_cam_target_y50(void)
{
    float target[4];

    dark_hellfire_ground_cam_local(target);
    g_slab_throw_camera_target_end[0] = target[0];
    g_slab_throw_camera_target_end[1] = -50.0f;
    g_slab_throw_camera_target_end[2] = target[2];
}

void dark_hellfire_cam_target_y10(void)
{
    float target[4];

    dark_hellfire_ground_cam_local(target);
    g_hit_camera_target[0] = target[0];
    g_hit_camera_target[1] = -10.0f;
    g_hit_camera_target[2] = target[2];
}
