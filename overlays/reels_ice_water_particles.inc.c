/* Particles of the ice ball and of the water ball in the reels scenes. The including file defines the numbers of the
 * shapes: REELS_ICE_SHAPE, REELS_WATER_DROP_SHAPE, REELS_WATER_MIST_SHAPE (names by role). The includer declares
 * REELS_SPRITE_ICE_MIST, AnimatedParticleSlot, ShapeAnimation and what else is used here. */
void reels_elem_spawn_ice_particles(float *origin) {
    ShapeAnimation *shape;
    AnimatedParticleSlot *particle;

    shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_ICE_MIST);
    particle = animated_particle_pool_alloc();
    if (particle != 0) {
        shape_player_init(&particle->animation, shape);
        particle->pos[0] = origin[0] + op_random(2.0f);
        particle->pos[1] = origin[1];
        particle->pos[2] = origin[2] + op_random(2.0f);
        particle->pos[3] = 1.0f;
        particle->velocity[0] = op_random(0.1f);
        particle->velocity[1] = -(op_random_p(0.1f) + 0.2f);
        particle->velocity[2] = op_random(0.1f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = 0.0f;
        particle->acceleration[1] = 0.01f;
        particle->acceleration[2] = 0.0f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.2f;
        particle->life = -1;
        particle->colorDuration = 0;
        particle->endColor.rgba[0] = 140;
        particle->endColor.rgba[1] = 150;
        particle->endColor.rgba[2] = 180;
        particle->endColor.rgba[3] = 24;

        if ((g_SgFrameCount & 7) == 0) {
            particle = animated_particle_pool_alloc();
            if (particle != 0) {
                shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_ICE_SHAPE);
                shape_player_init(&particle->animation, shape);
                particle->pos[0] = origin[0] + op_random(2.0f);
                particle->pos[1] = origin[1];
                particle->pos[2] = origin[2] + op_random(2.0f);
                particle->pos[3] = 1.0f;
                particle->velocity[0] = op_random(0.25f);
                particle->velocity[1] = -op_random_p(0.5f);
                particle->velocity[2] = op_random(0.25f);
                particle->angle = op_random(3.1415927f);
                particle->acceleration[0] = 0.0f;
                particle->acceleration[1] = 0.025f;
                particle->acceleration[2] = 0.0f;
                particle->accelerationScale = 1.0f;
                particle->baseScale = (op_random(0.2f) + 1.0f) * 0.02f;
                particle->life = -1;
                particle->colorDuration = 0;
            }
        }
    }
}

void reels_elem_spawn_water_particles(float *origin) {
    AnimatedParticleSlot *particle;
    ShapeAnimation *shape;

    if ((g_SgFrameCount & 3) == 0) {
        particle = animated_particle_pool_alloc();
        if (particle != 0) {
            shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_WATER_DROP_SHAPE);
            shape_player_init(&particle->animation, shape);
            particle->pos[0] = origin[0] + op_random(2.0f);
            particle->pos[1] = origin[1];
            particle->pos[2] = origin[2] + op_random(2.0f);
            particle->pos[3] = 1.0f;
            particle->velocity[0] = op_random(0.25f);
            particle->velocity[1] = -(op_random_p(0.5f) + 0.5f);
            particle->velocity[2] = op_random(0.25f);
            particle->angle = op_random(3.1415927f);
            particle->acceleration[0] = 0.0f;
            particle->acceleration[1] = 0.05f;
            particle->acceleration[2] = 0.0f;
            particle->accelerationScale = 1.0f;
            particle->baseScale = (op_random(0.2f) + 1.0f) * 0.08f;
            particle->endColor.rgba[3] = 0;
            particle->startColor.rgba[3] = 160;
            particle->life = 32;
            particle->colorDuration = 32;

            particle = animated_particle_pool_alloc();
            if (particle != 0) {
                shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_WATER_MIST_SHAPE);
                shape_player_init(&particle->animation, shape);
                particle->pos[0] = origin[0] + op_random(2.0f);
                particle->pos[1] = origin[1];
                particle->pos[2] = origin[2] + op_random(2.0f);
                particle->pos[3] = 1.0f;
                particle->velocity[0] = op_random(0.1f);
                particle->velocity[1] = -(op_random_p(0.3f) + 0.2f);
                particle->velocity[2] = op_random(0.1f);
                particle->angle = op_random(3.1415927f);
                particle->acceleration[0] = 0.0f;
                particle->acceleration[1] = 0.01f;
                particle->acceleration[2] = 0.0f;
                particle->accelerationScale = 1.0f;
                particle->baseScale = (op_random(0.2f) + 1.0f) * 0.1f;
                particle->colorDuration = 0;
                particle->life = -1;
                particle->endColor.rgba[0] = 160;
                particle->endColor.rgba[1] = 200;
                particle->endColor.rgba[2] = 180;
                particle->endColor.rgba[3] = 64;
            }
        }
    }
}
