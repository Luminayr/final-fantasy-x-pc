/* Project a scene target into screen coordinates. */
#include "screen_projection.h"
#include "effect_camera.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_api.h"
void sceVu0RotTransPers(void *dst, void *matrix, void *src, int integerDepth);

void effect_project_target_to_screen(ScreenProjection *proj)
{
    float view_screen[16];
    float screen_mtx[16];
    float camera_mtx[16];
    float pos[4];
    int scr[4];
    int hasPosition = 0;

    switch (proj->mode) {
    case PROJECTION_OFF:
        break;
    case PROJECTION_TARGET:
        effect_target_get_pos(proj->actor, pos, proj->target);
        hasPosition = 1;
        break;
    case PROJECTION_BONE:
        effect_target_get_bone_pos(proj->actor, proj->target, 0, pos);
        hasPosition = 1;
        break;
    case PROJECTION_BONE_OFFSET:
        effect_target_get_bone_pos(proj->actor, proj->target, proj->offset, pos);
        hasPosition = 1;
        break;
    case PROJECTION_CAMERA_TARGET: {
        EffectCamera *camera = effect_camera_get_slot(proj->target);
        if (camera->useTransform == 0) {
            MMI_COPY_VEC_A3(pos, &camera->target);
        } else {
            sceVu0ApplyMatrix(pos, camera, &camera->target);
        }
        hasPosition = 1;
        break;
    }
    case PROJECTION_CALLBACK:
        proj->project(proj);
        break;
    }

    if (hasPosition == 1) {
        effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
        sceVu0MulMatrix(view_screen, screen_mtx, camera_mtx);
        sceVu0RotTransPers(scr, view_screen, pos, 0);
        proj->screenX = (scr[0] >> 4) - 0x700;
        proj->screenY = (scr[1] >> 4) - 0x730;
    }
}
