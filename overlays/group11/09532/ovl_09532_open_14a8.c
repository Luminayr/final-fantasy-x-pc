/* 09532: draws one animated sprite, first changing to its next picture if the time of the present one is over. A
 * second matrix lies z_bias nearer to the camera. */
#include "animated_particle.h"

#include "ovl_resident.h"
extern float g_shape_draw_mtx[4][4];
extern float g_shape_draw_zbias_mtx[4][4];
extern float g_shape_post_rot_mtx[4][4];
extern float g_shape_pre_rot_mtx[4][4];

extern void op_unit_m_scale(void *, float);

void *particle_anim_draw_zbias(ParticleAnimation *anim, ShapeDrawParams *draw, void *packet, float z_bias)
{
    float camera_mtx[4][4];
    float screen_mtx[4][4];

    MsCopyScreenMatrix(screen_mtx);
    MsCopyCameraMatrix(camera_mtx);
    sceVu0UnitMatrix(g_shape_draw_mtx);
    sceVu0UnitMatrix(g_shape_post_rot_mtx);
    sceVu0UnitMatrix(g_shape_pre_rot_mtx);
    op_unit_m_scale(g_shape_draw_mtx, anim->scale);
    sceVu0MulMatrix(g_shape_draw_mtx, g_shape_pre_rot_mtx, g_shape_draw_mtx);
    sceVu0RotMatrixZ(g_shape_draw_mtx, g_shape_draw_mtx, anim->rotation);
    sceVu0MulMatrix(g_shape_draw_mtx, g_shape_post_rot_mtx, g_shape_draw_mtx);
    sceVu0ApplyMatrix(g_shape_draw_mtx[3], camera_mtx, anim->pos);
    sceVu0CopyMatrix(g_shape_draw_zbias_mtx, g_shape_draw_mtx);
    g_shape_draw_zbias_mtx[3][2] -= z_bias;
    sceVu0MulMatrix(g_shape_draw_zbias_mtx, screen_mtx, g_shape_draw_zbias_mtx);
    sceVu0MulMatrix(g_shape_draw_mtx, screen_mtx, g_shape_draw_mtx);
    draw->matrix = g_shape_draw_mtx;
    draw->secondMatrix = g_shape_draw_zbias_mtx;
    anim->timer -= 0x200;
    if (anim->timer == 0) {
        ShapeFrame *frame;
        anim->index++;
        if (anim->index >= anim->data->frameCount) {
            anim->index = 0;
        }
        frame = &anim->data->frames[anim->index];
        anim->frame = frame;
        anim->image = ParticleFrameImage(anim->data, frame->offset);
        anim->timer += frame->duration;
    }
    SHAPE_RGBA(*draw)[0] = anim->r;
    SHAPE_RGBA(*draw)[1] = anim->g;
    SHAPE_RGBA(*draw)[2] = anim->b;
    SHAPE_RGBA(*draw)[3] = (u8)(int)(anim->alpha * 127.0f);
    draw->packet = packet;
    return op_shape_draw(anim->image, draw);
}
