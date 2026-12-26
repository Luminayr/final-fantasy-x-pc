#include "ego_cam_state.h"

typedef struct {
    EgoCam *cam;
    float damp;
} EgoCamDamp;

void EgoCam_set_eye_damp(EgoCamDamp *arg)
{
    EgoCam *cam = arg->cam;

    cam->eyeMode = EGO_CAM_EYE_DAMPED;
    cam->eyeDamp = arg->damp;
}
