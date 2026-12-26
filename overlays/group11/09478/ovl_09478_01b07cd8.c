/* Overlay 09478: Zanmato, the targets cut in two: the upper half rises and turns, then both fade. */
#include "effect_target_table.h"
#include "p8_math.h"
#include "paired_scene.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p1_overlay.h"
#include "p8_api.h"
extern EffectTargetTable g_targets;
extern Scene9478 *g_scene;

extern void effect_gs_restore_zbuf_clamp_fog(void);
extern void effect_gs_restore_zbuf(void);
extern void mesh_draw_lit(void *mesh, float matrix[4][4], void *vertices, int alpha);
extern void zanmato_spawn_slice_sparks(int idx, int alpha, float height);

static inline void vu0_add_xyz(float *dst, float *src) {
    VU0_ADD_XYZ_INPLACE(dst, src);
}

void zanmato_sliced_targets_task(P8Task *task) {
    float matrix[4][4];
    float rotated[4][4];
    float offset[4];
    Scene9478 *work;
    SlicedTarget *item;
    int i;
    void *chr;

    effect_gs_restore_zbuf_clamp_fog();
    work = g_scene;
    item = work->scene.effects.items;

    for (i = 1; i < g_targets.count; i++, item++) {
        /* a target that is not cut only gets the damage, and its motion goes on */
        if (item->mode == 0) {
            if (item->delay > 0) {
                item->delay--;
                if (item->delay == 0) {
                    effect_target_set_motion_speed(i, -1);
                    effect_apply_damage(effect_target_get_chr_id(i), 0);
                }
            }
            continue;
        }

        if (item->delay > 0) {
            item->delay--;
            if (item->delay == 0) {
                effect_apply_damage(effect_target_get_chr_id(i), 0);
            }
        } else {
            /* after the damage the upper half turns and goes up, slower and slower */
            wrap_angle(&item->rot[0], item->drot[0]);
            wrap_angle(&item->rot[1], item->drot[1]);
            wrap_angle(&item->rot[2], item->drot[2]);

            /* then both halves fade out; the first target that is gone ends the task for all */
            if (item->fadeDelay > 0) {
                item->fadeDelay--;
            } else {
                if (item->fadeFrames > 0) {
                    item->fadeFrames--;
                    if (item->fadeFrames == 0) {
                        for (i = 1; i < g_targets.count; i++) {
                            effect_target_set_motion_speed(i, -1);
                        }
                        work->scene.slicedTargetsTask = 0;
                        effect_task_free(task);
                        return;
                    }
                }
                item->alpha = fade_level(128, 0, item->fadeFrames, 30);
            }

            item->upperMatrix[3][1] -= item->speed;
            item->speed -= item->deceleration;
            zanmato_spawn_slice_sparks(i, item->alpha, item->height);
        }

        chr = effect_target_get_handle(i);
        Ch_TextureSetImageBase(chr, -1, 0x3C00);
        Ch_TextureSetClutBase(chr, -1, 0x2EE0);
        Ch_TextureLoadImage(chr, -1);
        Ch_TextureLoadClut(chr, -1);

        sceVu0UnitMatrix(rotated);
        mtx_rot_zxy(rotated, item->rot);
        sceVu0UnitMatrix(matrix);
        /* the turn is round the point at the height -planeY, not round the origin of the model */
        matrix[3][1] = item->planeY;
        sceVu0MulMatrix(rotated, matrix, rotated);
        sceVu0ApplyMatrix(rotated[3], rotated, matrix[3]);
        sceVu0CopyMatrix(matrix, item->upperMatrix);
        sceVu0MulMatrix(rotated, matrix, rotated);

        offset[0] = 0.0f;
        offset[1] = item->planeY * -2.0f;
        offset[2] = 0.0f;
        offset[3] = 1.0f;
        matrix[3][0] = 0.0f;
        matrix[3][1] = 0.0f;
        matrix[3][2] = 0.0f;
        sceVu0ApplyMatrix(offset, matrix, offset);
        vu0_add_xyz(rotated[3], offset);

        mesh_draw_lit(item->upperMesh, rotated, item->vertices, item->alpha);
        sceVu0CopyMatrix(matrix, item->lowerMatrix);
        mesh_draw_lit(item->lowerMesh, matrix, item->vertices, item->alpha);

        Ch_TextureSetImageBase(chr, -1, -1);
        Ch_TextureSetClutBase(chr, -1, -1);
    }

    effect_gs_restore_zbuf();
}
