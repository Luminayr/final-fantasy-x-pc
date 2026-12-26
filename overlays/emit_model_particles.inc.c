/* The slab that Hellfire throws (09607, 09649, 09656): moves its emitter. When the countdown ends, the slab bursts
 * into 18 pieces, and a model, two flashes, a blur and the damage motion of the targets start. The includer defines
 * PARTICLE_SCENE, the type of the scene, EMIT_PARTICLES, the function, and the numbers MODEL_ID, ROTATION,
 * HORIZONTAL_SPEED, VERTICAL_SPEED and VERTICAL_JITTER. */
#include "model_particle_scene.h"
#include "vu0.h"

extern PARTICLE_SCENE *g_scene_work;
extern P8PppMgr g_particle_mgr;
extern ParticleObjectConfig g_targets;
extern void sceVu0UnitMatrix(void *);
extern void sceVu0RotMatrixX(void *, void *, float);
extern void sceVu0MulMatrix(void *, void *, void *);
extern void sceVu0ApplyMatrix(void *, void *, void *);
extern void sceVu0ScaleVectorXYZ(void *, void *, float);
extern float op_random(float);
extern ParticleModel *particle_mgr_start(P8PppMgr *, ParticleModel *, int, float, int, int, ParticleModelUpdate);
extern void particle_model_inv_cam_mtx(ParticleModel *);
extern void effect_color_flash_start(ColorTrack *, int);
extern void effect_target_set_damage_motion(int, int);
extern void effect_zoom_blur_start(Burst *, int);

void EMIT_PARTICLES(void) {
    float matrix[4][4], point[4];
    PARTICLE_SCENE *effect = g_scene_work;
    Emitter *emitter = &effect->emitter;

    VU0_ADD_XYZ(effect->emitter.velocity, effect->emitter.velocity, effect->emitter.acceleration);
    VU0_ADD_XYZ(effect->emitter.position, effect->emitter.position, effect->emitter.velocity);
    sceVu0UnitMatrix(matrix);
    sceVu0RotMatrixX(matrix, matrix, ROTATION);
    sceVu0MulMatrix(effect->emitter.matrix, effect->emitter.matrix, matrix);
    if (--emitter->countdown == 0) {
        ParticleModel *model;
        ColorTrack *first, *second;
        Burst *burst;
        Particle *piece = emitter->particles;
        int i;

        for (i = 0; i < 18; i++, piece++) {
            sceVu0ApplyMatrix(point, emitter->matrix, piece->offset);
            sceVu0ScaleVectorXYZ(point, point, 0.045f);
            piece->position[0] = point[0] * 0.2f;
            piece->position[1] = point[1] * 0.2f;
            piece->position[2] = point[2] * 0.2f;
            piece->velocity[0] = point[0] * HORIZONTAL_SPEED;
            piece->velocity[1] = VERTICAL_SPEED + op_random(VERTICAL_JITTER);
            piece->velocity[2] = point[2] * HORIZONTAL_SPEED;
            piece->acceleration[0] = point[0] * 0.001f;
            piece->acceleration[1] = 0.3f;
            piece->acceleration[2] = point[2] * 0.001f;
            piece->acceleration[3] = 0.0f;
            piece->spin[0] = op_random(0.08726647f);
            piece->spin[1] = op_random(0.08726647f);
            piece->spin[2] = op_random(0.08726647f);
        }

        model = &effect->model;
        particle_mgr_start(&g_particle_mgr, model, MODEL_ID, 0.2f, 0, 0, 0);
        model->mode = 2;
        model->update = particle_model_inv_cam_mtx;
        MMI_COPY_VEC_A3(model->position, effect->origin);
        emitter->phase = HELLFIRE_SLAB_BROKEN;

        first = &effect->colors[0];
        first->start[0] = first->start[1] = first->start[2] = 0;
        first->start[3] = 0;
        first->end[0] = first->end[1] = first->end[2] = 255;
        first->end[3] = 128;
        first->blend = 72;
        first->fix = 0;
        first->delay = 29;
        effect_color_flash_start(first, 10);
        first->hold = 4;
        second = &effect->colors[1];
        second->start[0] = second->start[1] = second->start[2] = 255;
        second->start[3] = 128;
        second->end[0] = second->end[1] = second->end[2] = 0;
        second->end[3] = 0;
        second->blend = 72;
        second->fix = 0;
        second->delay = 43;
        effect_color_flash_start(second, 60);

        for (i = 0; i < g_targets.count; i++) {
            effect_target_set_damage_motion(i, 6);
        }
        burst = &effect->burst;
        burst->color[0] = 128;
        burst->color[1] = 128;
        burst->color[2] = 128;
        burst->color[3] = 64;
        burst->mode = 4;
        burst->phase = 0;
        burst->timer = 0;
        burst->start = 0;
        burst->end = 0;
        burst->scale = 0.05f;
        effect_zoom_blur_start(burst, 40);
    }
}
