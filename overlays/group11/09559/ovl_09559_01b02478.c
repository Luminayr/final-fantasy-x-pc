/* Effect 09559 (Delta Attack): takes the camera of the battle for the effect and puts the three cameras of the scene
 * into their first state. */
#include "scene_camera.h"
#include "externs.h"

extern SceneCamera g_scene_cameras[3];

int MsEffectCameraGet(int, u32, int);
void MsBattleSpecialCameraPause(int);
int MsCameraResetMove(int, int);
void effect_camera_reset_tracks(SceneCamera *);

void effect_camera_init_prio8(int unused) {
    int i;
    SceneCamera *camera;

    g_effect_camera_id = MsEffectCameraGet(8, 0, 7);
    MsBattleSpecialCameraPause(1);
    MsCameraResetMove(g_effect_camera_id, 0);
    MsCameraResetMove(g_effect_camera_id, 1);

    camera = g_scene_cameras;
    for (i = 2; i >= 0; i--, camera++) {
        camera->mode = 0;
        camera->targetSelect = 0;
        camera->useMatrix = 0;
        camera->active = 0;
        camera->eye[3] = 1.0f;
        camera->ref[3] = 1.0f;
        effect_camera_reset_tracks(camera);
        camera->pitch = 0.0f;
        camera->yaw = 0.0f;
        camera->roll = 0.0f;
        camera->eye[0] = 0.0f;
        camera->eye[1] = 0.0f;
        camera->eye[2] = 0.0f;
        camera->ref[0] = 0.0f;
        camera->ref[1] = 0.0f;
        camera->ref[2] = 0.0f;
        camera->screenDepth = 1024.0f;
    }

    g_active_camera_index = 0;
    g_camera_edit_last_key = -1;
}
