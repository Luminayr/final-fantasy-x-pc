#ifndef OVL_09559_SCENE_H
#define OVL_09559_SCENE_H

#include "camera_keyframe.h"
#include "scene_camera.h"
#include "scene_objects.h"

extern SceneCurve g_curve_pool[32];
extern LineTrail g_line_trail_pool[512];
extern int g_line_trail_next_index;
extern int g_line_trail_wrap_index;
extern SceneSlot80 g_sprite_pool[256];
extern CameraKeyframe *g_camera_keyframe;
extern int g_camera_keyframe_frames;
extern int g_camera_keyframe_index;

extern int scene_camera_apply_keyframe(CameraKeyframe *);

#endif
