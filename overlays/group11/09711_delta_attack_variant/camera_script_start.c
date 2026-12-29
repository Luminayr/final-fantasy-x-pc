#include "common.h"

extern void *g_camera_keyframe;
extern int g_camera_keyframe_frames, g_camera_keyframe_index;
void scene_camera_frame_reset(void);
int scene_camera_apply_keyframe(void *);

void scene_camera_start_script(void *script)
{
    g_camera_keyframe = script;
    scene_camera_frame_reset();
    g_camera_keyframe_frames = 0;
    g_camera_keyframe_index = 0;
    scene_camera_apply_keyframe(g_camera_keyframe);
}
