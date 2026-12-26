/* The task that starts a particle at each source every 16 frames, at the end every 2. The includer defines
 * EMIT_SLOTS, the task, PARTICLE_SCENE, the type of the scene, and ANIMATION_ID, the shape. */
#include "p8_math.h"
#include "model_particle_scene.h"
#include "animated_particle_slot.h"
#include "vu0.h"

extern PARTICLE_SCENE *g_scene_work;
extern P8PppMgr g_particle_mgr[];

extern ShapeAnimation **particle_mgr_get_shape_anim(P8PppMgr *, s32);
extern float effect_target_get_ground_y(s32);
extern void sceVu0CopyMatrix(float (*)[4], float (*)[4]);
extern void mtx_scale_xyz(float (*)[4], float);
extern AnimatedParticleSlot *animated_particle_pool_alloc(void);
extern void shape_player_init(ShapePlayer *, ShapeAnimation *);
extern void sceVu0ApplyMatrix(float *, float (*)[4], float *);
extern float op_random(float);
extern float op_random_p(float);
extern void effect_task_free(P8Task *);

void EMIT_SLOTS(P8Task *task) {
    float matrix[4][4];
    /* Emit every 16 ticks, then every other tick for the final six frames. */
    s32 mask = task->arg.half[1] < 90 ? 0xF : 1;
    s32 tick = (u16)task->arg.half[0] + 1;

    task->arg.half[0] = tick;
    if ((mask & tick) == 0) {
        PARTICLE_SCENE *scene = g_scene_work;
        ShapeAnimation *animation = *particle_mgr_get_shape_anim(g_particle_mgr, ANIMATION_ID);
        Particle *source = scene->emitter.particles;
        float heightLimit = effect_target_get_ground_y(-1) - 1.0f;
        s32 i, j;

        sceVu0CopyMatrix(matrix, scene->emitter.matrix);
        MMI_COPY_VEC_A3(matrix[3], scene->emitter.position);
        mtx_scale_xyz(matrix, 0.045f);

        for (i = 0; i < 18; source++, i++) {
            /* One slot per source. The loop is in the original: the binary counts j and tests it
             * (hellfire_bezier_beams_task emits four). */
            for (j = 0; j < 1; j++) {
                AnimatedParticleSlot *p = animated_particle_pool_alloc();
                if (p == 0) {
                    break;
                }
                shape_player_init(&p->animation, animation);
                sceVu0ApplyMatrix(p->pos, matrix, source->offset);
                p->pos[0] += op_random(10.0f);
                p->pos[1] += op_random(4.0f) - 5.0f;
                p->pos[2] += op_random(10.0f);
                p->velocity[0] = op_random(0.2f);
                p->velocity[1] = op_random(0.1f) + -0.3f;
                p->velocity[2] = op_random(0.2f);
                p->angle = op_random(PI);
                p->acceleration[0] = 0.0f;
                p->acceleration[2] = 0.0f;
                p->accelerationScale = 1.0f;
                p->acceleration[1] = 0.0001f;
                p->baseScale = (op_random_p(0.5f) + 1.0f) * 0.35f;
                p->life = 32;
                p->colorDuration = 16;
                p->colorFrame = -16;
                p->startColor.rgba[3] = 0x40;
                p->endColor.rgba[3] = 0;
                p->delay = 0;
                if (heightLimit < p->pos[1]) {
                    p->pos[1] = heightLimit - 1.0f;
                }
            }
        }
    }

    task->arg.half[1] += 1;
    if (task->arg.half[1] >= 96) {
        effect_task_free(task);
    }
}
