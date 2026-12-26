#include "scene_camera.h"

int scene_camera_frame_inc(void)
{
    return scene_camera_get_slot(0)->frame++;
}
