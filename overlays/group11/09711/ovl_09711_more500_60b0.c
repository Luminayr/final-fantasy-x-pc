#include "scene_camera.h"

void scene_camera_frame_reset(void)
{
    scene_camera_get_slot(0)->frame = 0;
}
