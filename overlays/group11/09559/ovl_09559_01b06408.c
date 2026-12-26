/* Effect 09559 (Delta Attack): sets the first camera of the scene by a position and a direction. */
#include "scene_camera.h"
#include "vu0.h"
#include "ovl_resident.h"

void scene_camera_set_yaw_pos(u_long128 *pos, int yaw) {
    SceneCamera *camera = scene_camera_get_slot(0);
    camera->useMatrix = 1;
    pppGetRotMatrixY(camera->transform, -yaw - 0x4000);
    MMI_COPY_VEC_A3(&camera->transform[3], pos);
    sceVu0InversMatrix(camera->transpose, camera->transform);
}
