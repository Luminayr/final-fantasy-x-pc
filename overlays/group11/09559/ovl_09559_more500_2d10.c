#include "scene_camera.h"
#include "camera_track_modes.h"

void effect_camera_reset_tracks(SceneCamera *camera)
{
    camera->eyeTrack.mode = CAMERA_TRACK_STILL;
    camera->refTrack.mode = CAMERA_TRACK_STILL;
    camera->rollTrack.mode = CAMERA_ROLL_STILL;
    camera->depthTrack.mode = CAMERA_DEPTH_STILL;
}
