/* Shared: takes a picture of the ground as the texture of the slab and starts the tasks of the slab and its pieces. */
#include "init_model_emitter.h"

extern ParticleScene9607 *g_scene_work;
extern struct YiMesh1854D8 *g_ground_slab_mesh;
extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern void hellfire_slab_emitter_task(P8Task *);
extern void hellfire_slab_pieces_emit_task(P8Task *);

void hellfire_slab_emitter_start(void)
{
    ParticleScene9607 *scene = g_scene_work;
    P8Task *task;

    yiRectToOMD_maketex(g_ground_slab_mesh, scene->bounds.min, scene->bounds.max, 128,
                  (u64)0x201D0, (u64)0x007F0000007F0000, 1.0f);
    InitModelEmitter(&scene->emitter, &scene->facing[1]);

    task = effect_task_alloc(hellfire_slab_emitter_task);
    effect_task_enqueue(task);
    scene->updateTask = task;

    task = effect_task_alloc(hellfire_slab_pieces_emit_task);
    task->arg.half[0] = 0;
    task->arg.half[1] = 0;
    effect_task_enqueue(task);
}
