/* Overlay 09607: Hellfire, flames in both hands of the caster, then two beams that leave sparks on a curve. */
#include "model_particle_scene.h"
#include "animated_particle_slot.h"
#include "vu0.h"
#include "vector_ops.h"
#include "hellfire_particles.h"

extern void particle_model_track_caster_bone(ParticleModel *);
extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9607 *g_scene_work;

float op_random(float a0);

void effect_task_free(P8Task *task);
ParticleModel *particle_mgr_start(void *a0, void *a1, int a2, float a6, int a3, int a4, void *a5);
int particle_mgr_free(void *a0, void *a1);
ShapeAnimation **particle_mgr_get_shape_anim(void *a0, int a1);
float bezier_eval_cubic(float a0, float a1, float a2, float a3, float a4);
void shape_player_init(ShapePlayer *, ShapeAnimation *);
AnimatedParticleSlot *animated_particle_pool_alloc(void);

ParticleModel *hellfire_hand_flames_start(void)
{
    ParticleScene9607 *scene = g_scene_work;
    ParticleModel *flame, *started;

    flame = &scene->pair[0];
    particle_mgr_start(g_particle_mgr, flame, HELLFIRE_PARTICLE_HAND_FLAME, 0.05f, 0, 0, 0);
    flame->arg.value = 0x11;
    flame->update = particle_model_track_caster_bone;

    flame = &scene->pair[1];
    started = particle_mgr_start(g_particle_mgr, flame, HELLFIRE_PARTICLE_HAND_FLAME, 0.05f, 0, 0, 0);
    flame->arg.value = 0x37;
    flame->update = particle_model_track_caster_bone;
    return started;
}

void hellfire_bezier_beams_task(P8Task *task)
{
    float pos[4];
    ParticleScene9607 *scene = g_scene_work;
    BeamPath *beam;
    int i;
    int done = 0;

    beam = scene->beams;
    for (i = 0; i < 2; i++, beam++) {
        int j;
        beam->progress += beam->step;
        if (beam->progress > 1.0f) {
            beam->progress = 1.0f;
        }
        pos[0] = bezier_eval_cubic(beam->control[0][0], beam->control[1][0], beam->control[2][0], beam->control[3][0], beam->progress);
        pos[1] = bezier_eval_cubic(beam->control[0][1], beam->control[1][1], beam->control[2][1], beam->control[3][1], beam->progress);
        pos[2] = bezier_eval_cubic(beam->control[0][2], beam->control[1][2], beam->control[2][2], beam->control[3][2], beam->progress);
        pos[3] = 1.0f;
        copy_vec(beam->model.position, pos);

        if (beam->remaining == 0) {
            particle_mgr_free(g_particle_mgr, beam);
            done = 1;
        } else {
            beam->remaining--;
        }

        for (j = 0; j < 4; j++) {
            AnimatedParticleSlot *spark = animated_particle_pool_alloc();
            if (spark == 0) {
                break;
            }
            shape_player_init(&spark->animation, *particle_mgr_get_shape_anim(g_particle_mgr, HELLFIRE_SPRITE_SPARK));
            copy_vec(spark->pos, pos);
            spark->pos[0] += op_random(8.0f);
            spark->pos[1] += op_random(8.0f);
            spark->pos[2] += op_random(8.0f);
            spark->velocity[0] = op_random(1.0f);
            spark->velocity[1] = op_random(1.0f);
            spark->velocity[2] = op_random(1.0f);
            spark->angle = op_random(3.1415927f);
            spark->acceleration[0] = 0.0f;
            spark->acceleration[1] = -0.1f;
            spark->acceleration[2] = 0.0f;
            spark->accelerationScale = 1.0f;
            spark->baseScale = (op_random(0.2f) + 1.0f) * 0.08f;
            spark->scaleFactor = 0.0f;
            spark->scaleDuration = 0x10;
            spark->scaleFrame = 0;
            spark->life = 0x10;
            spark->colorDuration = 0;
            spark->delay = 0;
        }
    }
    if (done == 1) {
        effect_task_free(task);
    }
}
