/* Overlay 09655: the start of a camera script. */
#include "camera_keyframe.h"

extern CameraKeyframe *g_camera_keyframe;
extern int g_camera_keyframe_frames, g_camera_keyframe_index;

int scene_camera_apply_keyframe(CameraKeyframe *);

#include "shared/scene_camera_start_script.inc.c"
