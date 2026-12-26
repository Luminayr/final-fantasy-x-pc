/* The same in 5 overlays (units.json lists them), here for 09524: keeps the lights of the characters as they are now,
 * three directions and four colours, and starts the task that sets them every frame. */
#include "light_mgr.h"

#include "p8_types.h"
#include "vector_ops.h"

extern void effect_light_mgr_task(P8Task *);
extern void Sg_LightGetDir(s32, float *);
extern void Sg_LightGetColor(s32, float *);
extern void vec3_dir_to_pitch_yaw(float *, float *, float *);
extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);

void effect_light_mgr_init(LightMgr *mgr)
{
    float origin[4];
    float pitch_yaw[4];
    s32 i;
    LightSlot *dir;
    LightSlot *col;
    P8Task *task;

    for (i = 0; i < 3; i++) {
        Sg_LightGetDir(i, mgr->orig_dir[i]);
        Sg_LightGetColor(i, mgr->orig_col[i]);
    }
    Sg_LightGetColor(i, mgr->orig_col[i]);

    origin[0] = 0.0f;
    origin[3] = 1.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;

    dir = mgr->dir;
    col = mgr->col;
    for (i = 0; i < 3; i++, col++) {
        vec3_dir_to_pitch_yaw(pitch_yaw, mgr->orig_dir[i], origin);
        pitch_yaw[2] = 0.0f;
        pitch_yaw[3] = 0.0f;
        copy_vec(dir->cur, pitch_yaw);
        copy_vec(dir->start, pitch_yaw);
        copy_vec(dir->end, pitch_yaw);
        copy_vec(mgr->orig_angles[i], pitch_yaw);
        dir->timer = 0;
        dir->duration = 1;
        dir++;

        copy_vec(col->cur, mgr->orig_col[i]);
        copy_vec(col->end, col->cur);
        col->timer = 0;
        col->duration = 1;
    }

    copy_vec(col->cur, mgr->orig_col[i]);
    copy_vec(col->end, col->cur);
    col->timer = 0;
    col->duration = 1;

    task = effect_task_alloc(effect_light_mgr_task);
    task->group = 1;
    task->arg.work = mgr;
    effect_task_enqueue(task);
    mgr->task = task;
}
