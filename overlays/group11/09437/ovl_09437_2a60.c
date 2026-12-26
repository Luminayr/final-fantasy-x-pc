/* Keeps the speed lines in front of the camera; they fade in over 8 frames and out over the last 6. */
#include "common.h"

#include "ovl_resident.h"
#include "scene.h"

static inline s32 channel_level(s32 frame, s32 frames)
{
    return (frame << 12) / frames;
}

void blitz_ace_speedlines_update(P8PObj *lines)
{
    float screen_mtx[4][4];
    float camera_mtx[4][4];
    float offset[4];
    s32 frame;

    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    sceVu0InversMatrix(lines->basis.matrix, camera_mtx);
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = 5.0f;
    offset[3] = 1.0f;
    sceVu0ApplyMatrix(&lines->trans, lines->basis.matrix, offset);
    lines->trans.f[3] = 1.0f;
    lines->scale.f[0] = lines->scale.f[1] = lines->scale.f[2] = lines->scale.f[3] = effect_camera_get_depth_scale() * 0.001f;

    frame = lines->frame;
    if (frame < 9) {
        lines->channels[0] = lines->channels[1] = lines->channels[2] = lines->channels[3] = channel_level(frame, 8);
    }
    if (frame >= 28) {
        if (lines->param.countdown > 0) {
            lines->param.countdown--;
        }
        lines->channels[0] = lines->channels[1] = lines->channels[2] = lines->channels[3] = channel_level(lines->param.countdown, 6);
    }
}
