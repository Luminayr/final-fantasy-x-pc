/* Effect 09649 (Hellfire): the camera of the hit looks at the middle of the targets; its height stays as it is. */
#include "common.h"

extern float g_hit_camera_target[];

extern void hellfire_targets_center_cam_local(float *);

void hellfire_update_cam_target_xz(void)
{
    float target[4];

    hellfire_targets_center_cam_local(target);
    g_hit_camera_target[0] = target[0];
    g_hit_camera_target[2] = target[2];
}
