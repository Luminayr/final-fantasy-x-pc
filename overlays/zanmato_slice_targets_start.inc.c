/* Cuts the hit targets of Yojimbo's Zanmato in two halves (long form 09478, short form 09654). The includer defines
 * ZanmatoScene. */
#include "ovl_resident.h"
#include "effect_target_table.h"
#include "paired_scene.h"
#include "p8_math.h"
#include "group11/09654/externs.h"

extern EffectTargetTable g_targets;
extern ZanmatoScene *g_scene;
extern void zanmato_sliced_targets_task(P8Task *);

extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);

void zanmato_slice_targets_start(void)
{
    float identity[16];
    float model[16];
    float turn[16];
    float lightMatrix[16];
    float casterPos[4];
    float targetPos[4];
    float angles[4];
    void *vertices;
    ZanmatoScene *work;
    SlicedTarget *item;
    void *mesh_buf;
    int i;

    vertices = g_slice_vertex_buf;
    work = g_scene;
    mesh_buf = g_slice_tri_buf;
    item = work->scene.effects.items;
    sceVu0UnitMatrix(identity);
    effect_target_get_pos(-1, casterPos, 0);

    for (i = 1; i < g_targets.count; i++, item++) {
        effect_target_set_motion_speed(i, 0);
        item->mode = work->mode;
        if (item->mode == 1) {
            float speed;

            sceVu0RotMatrixY(model, identity, effect_target_get_yaw(i));
            sceVu0CopyMatrix(lightMatrix, model);
            effect_target_get_pos(i, targetPos, 0);
            vec3_dir_to_pitch_yaw(angles, casterPos, targetPos);
            sceVu0RotMatrixY(turn, identity, wrapped_angle(-angles[1] + PI));
            sceVu0MulMatrix(model, turn, model);
            item->vertices = vertices;
            mesh_buf = zanmato_slice_target_mesh(effect_target_get_handle(i), model, lightMatrix, mesh_buf, &vertices,
                                                 &item->upperMesh, &item->lowerMesh, &item->planeY, &item->height);
            effect_target_get_root_mtx(i, item);
            effect_target_get_root_mtx(i, item->lowerMatrix);
            targetPos[0] = 0.0f;
            targetPos[1] = item->height;
            targetPos[2] = 0.0f;
            targetPos[3] = 1.0f;
            sceVu0ApplyMatrix(targetPos, item, targetPos);
            item->height = targetPos[1];
            item->rot[0] = 0;
            item->rot[1] = 0;
            item->rot[2] = 0;
            item->drot[0] = 0;
            item->drot[1] = op_random(0.08f);
            item->drot[2] = op_random(0.1f);
            speed = op_random_p(1.0f) + 2.0f;
            item->fadeDelay = 20;
            item->fadeFrames = 30;
            item->alpha = 128;
            item->speed = speed;
            item->deceleration = speed * 0.02f;
            effect_target_set_visible_appear(i, 0);
            effect_target_draw_flags_save(i);
        } else {
            effect_target_set_visible(i, 1);
        }
        item->delay = 55;
    }

    work->scene.slicedTargetsTask = effect_task_alloc(zanmato_sliced_targets_task);
    effect_task_enqueue(work->scene.slicedTargetsTask);
}
