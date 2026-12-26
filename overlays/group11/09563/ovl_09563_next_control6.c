/* Overlay 09563: start and stop of a camera script. */
#include "scene.h"
#include "shared/scene_camera_start_script.inc.c"

void scene_camera_seq_stop(void)
{
    g_camera_keyframe = 0;
}
