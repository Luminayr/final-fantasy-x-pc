#include "scene_camera.h"
#include "camera_track_modes.h"

void effect_camera_reset_tracks(SceneCamera *camera)
{
    camera->eyeTrack.mode = CAMERA_TRACK_STILL;
    camera->refTrack.mode = CAMERA_TRACK_STILL;
    camera->rollTrack.mode = CAMERA_ROLL_STILL;
    camera->depthTrack.mode = CAMERA_DEPTH_STILL;
}

void effect_camera_shake_start(SceneCamera *camera, int eyeSamples, int refSamples, float eyeAmplitude, float refAmplitude)
{
    CameraShake *shake = &camera->shake;
    shake->eyeAmplitude = eyeAmplitude;
    shake->refAmplitude = refAmplitude;
    shake->eyeSamples = eyeSamples;
    shake->refSamples = refSamples;
    camera->mode = 1;
}

void effect_camera_shake_stop(SceneCamera *camera)
{
    camera->mode = 0;
}
