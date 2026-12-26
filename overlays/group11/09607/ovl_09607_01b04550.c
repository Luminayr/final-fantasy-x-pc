/* Effect 09607 (Hellfire): the point that the camera of the beams looks at ends 28 units above the ground
 * point. */
#include "common.h"

extern float g_beam_camera_target_end[];
extern void dark_hellfire_ground_cam_local(float *);

void dark_hellfire_cam_target_y28(void)
{
    float target[4];

    dark_hellfire_ground_cam_local(target);
    g_beam_camera_target_end[0] = target[0];
    g_beam_camera_target_end[1] = -28.0f;
    g_beam_camera_target_end[2] = target[2];
}
