/* The pool of animated particles, with forces that act on all of them. */
#include "animated_particle.h"

void *particle_anim_draw_zbias(ParticleAnimation *, ShapeDrawParams *, void *, float);
void anim_particle_spawn(AnimatedParticle *, ShapeAnimation *);
void anim_particle_reset(AnimatedParticle *);
int particle_anim_step(AnimatedParticle *);

void anim_particle_set_alpha(AnimatedParticle *particle, float alpha)
{
    particle->anim.alpha = alpha;
}

void anim_particle_pool_init(AnimatedParticlePool *pool, AnimatedParticle *items, int count)
{
    int i;
    memset(pool, 0, sizeof(*pool));
    pool->count = count;
    pool->items = items;
    pool->gravity_on = 0;
    pool->drag_on = 0;
    pool->matrix_on = 0;
    for (i = 0; i < count; i++, items++) {
        anim_particle_reset(items);
    }
}

void anim_particle_pool_update(AnimatedParticlePool *pool)
{
    int i;
    AnimatedParticle *particle;
    particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active != 0) {
            if (particle_anim_step(particle) == 0) {
                anim_particle_reset(particle);
            } else {
                ApplyParticleForces(pool, particle);
            }
        }
    }
}

AnimatedParticle *anim_particle_pool_alloc(AnimatedParticlePool *pool, ShapeAnimation *animation)
{
    int i;
    AnimatedParticle *particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active == 0) {
            anim_particle_spawn(particle, animation);
            return particle;
        }
    }
    return 0;
}

void *anim_particle_pool_draw(AnimatedParticlePool *pool, ShapeDrawParams *draw, void *packet, float depth)
{
    int i;
    AnimatedParticle *particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active != 0) {
            UpdateParticlePosition(pool, particle);
            packet = particle_anim_draw_zbias(&particle->anim, draw, packet, depth);
        }
    }
    return packet;
}

void anim_particle_pool_set_forces(AnimatedParticlePool *pool, float gravity, float drag, float *matrix)
{
    if (gravity != 0.0f) {
        pool->gravity_on = 1;
        pool->gravity = gravity;
    } else {
        pool->gravity_on = 0;
    }
    if (drag != 0.0f) {
        pool->drag_on = 1;
        pool->drag = drag;
    } else {
        pool->drag_on = 0;
    }
    if (matrix != 0) {
        pool->matrix_on = 1;
        sceVu0CopyMatrix(pool->matrix, matrix);
    } else {
        pool->matrix_on = 0;
    }
}

int anim_particle_pool_count_active(AnimatedParticlePool *pool)
{
    int i;
    int active = 0;
    AnimatedParticle *particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active != 0) {
            active++;
        }
    }
    return active;
}
