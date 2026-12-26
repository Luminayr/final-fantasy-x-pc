#include "camera_commands.h"
#include "ego_cam_type.h"
#include "vu0.h"
#include "ovl_resident.h"
#include "vu0_overlay.h"

extern EgoClass g_ego_cam_class; /* EgoCam */
extern int MsEffectCameraGet(int, u32, int);
extern void MsBattleSpecialCameraPause(int);
extern int MsCameraResetMove(s32, int);

void EgoCam_start_depth_ramp(CameraRange *args)
{
    EgoCam *cam = args->object;
    if (args->mode < 2) {
        cam->rampLeft.w = 1.0f;
        cam->rampRate.w = args->rate;
        cam->rampEnd.w = args->distance;
        cam->rampDelta.w = cam->depth - cam->rampEnd.w;
        cam->depthMode = args->mode;
    }
}

void EgoCam_set_flag(CameraFlag *args)
{
    EgoCam *cam = args->object;
    if (args->set != 0) {
        cam->flags |= (1 << args->shift);
    } else {
        cam->flags &= ~(1 << args->shift);
    }
}

int EgoCam_init(CameraInit *args)
{
    EgoCam *cam = args->object;
    EgoNode *parent = args->parent;

    cam->node.klass = &g_ego_cam_class;
    cam->node.mark = 0xFF;
    cam->node.last = &cam->node;
    cam->node.first = &cam->node;
    cam->node.parent = parent;
    cam->node.b1B = 0;
    if (parent != 0) {
        cam->node.next = parent;
        cam->node.prev = parent->last;
        if (parent->last == parent) {
            parent->first = &cam->node;
        } else {
            parent->last->next = &cam->node;
        }
        parent->last = &cam->node;
        parent->count++;
    }

    OVL_CAMERA_RESET(&cam->eye);

    cam->targetSource = 0;
    cam->eyeSource = 0;
    cam->flags = 0;
    cam->baseRoll = 0;
    cam->roll = 0;
    cam->offsetMode = 0;
    cam->depthMode = 0;
    cam->id = MsEffectCameraGet(1, 0, 7);
    cam->originalDepth = MsCameraGetScrDpt();
    cam->rampEnd.w = cam->depth = args->distance;
    cam->rampLeft.w = 0.0f;
    MsBattleSpecialCameraPause(1);
    MsCameraResetMove(cam->id, 0);
    return MsCameraResetMove(cam->id, 1);
}
