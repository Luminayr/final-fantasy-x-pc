/* Effect 09490 (Power Shot): one frame of the effect camera: the tracks of position, target, roll and depth, the
 * shake, and the result for the camera of the battle. The tracks stand still while the game does. */
#include "common.h"
#include "vu0.h"
#include "effect_camera.h"

#include "ovl_resident.h"

extern s32 g_effect_camera_id;

extern void MsCameraSetRect(s32, s32, void *);
extern void MsCameraSetRoll(s32, float);
extern void effect_camera_track_step(EffectTrack *, EffectVec *);
extern void effect_camera_roll_step(EffectRamp *, float *);
extern void effect_camera_depth_step(EffectRamp *, float *);
extern void effect_camera_shake_apply(EffectCamera *);

void effect_camera_update_gated(EffectCamera *camera) {
    EffectVec position;
    EffectVec target;

    if (Sg_GetCurExecFrames() != 0) {
        effect_camera_track_step(&camera->track[1], &camera->target);
        effect_camera_track_step(&camera->track[0], &camera->position);
        effect_camera_roll_step(&camera->ramp[0], &camera->roll);
        effect_camera_depth_step(&camera->ramp[1], &camera->screenDepth);
        switch (camera->shakeMode) {
        case 0:
            break;
        case 1:
            effect_camera_shake_apply(camera);
            break;
        }
    }

    if (camera->active == 1) {
        s32 cameraId;
        if (camera->useTransform == 0) {
            MMI_COPY_VEC_A3(&position, &camera->position);
            MMI_COPY_VEC_A3(&target, &camera->target);
        } else {
            sceVu0ApplyMatrix(&position, &camera->transform, &camera->position);
            sceVu0ApplyMatrix(&target, &camera->transform, &camera->target);
        }
        cameraId = g_effect_camera_id;
        MsCameraSetRect(cameraId, 1, &position);
        MsCameraSetRect(cameraId, 0, &target);
        MsCameraSetRoll(cameraId, camera->roll);
        MsCameraSetScrDpt(cameraId, camera->screenDepth);
    }
}
