/* Blitz Ace, one frame of the ball after the shot: a ring at the ball every third frame and three sparks around it in
 * every frame. Used by 09437 and 09494 (under water). The includer has included scene.h. */
void blitz_ace_ball_shot_sparks_emit(void)
{
    BlitzAceWork *work = g_scene_work;
    int i;

    if (--work->sparkDelay == 0) {
        P8PObj *obj = particle_obj_pool_alloc();
        if (obj != 0) {
            float scale = (op_random(0.2f) + 1.0f) * 0.02f;
            particle_mgr_start(&g_particle_mgr, obj, BLITZ_ACE_PARTICLE_BALL_RING, scale, 0, 0, 0);
            copy_vec(obj->trans.f, work->ballPosition.f);
            obj->rot.f[0] = work->shotRotation.f[0];
            obj->rot.f[1] = work->shotRotation.f[1];
            obj->rot.f[2] = op_random(3.1415927f);
        }
        work->sparkDelay = 3;
    }

    for (i = 0; i < 3; i++) {
        AnimatedParticleSlot *particle = animated_particle_pool_alloc();
        if (particle == 0) {
            return;
        }
        shape_player_init(&particle->animation, *particle_mgr_get_shape_anim(&g_particle_mgr, BLITZ_ACE_SPRITE_SPARK));
        copy_vec(particle->pos, work->ballPosition.f);
        particle->pos[0] += op_random(4.0f);
        particle->pos[1] += op_random(4.0f);
        particle->pos[2] += op_random(4.0f);
        particle->velocity[0] = op_random(0.3f);
        particle->velocity[1] = op_random(0.3f);
        particle->velocity[2] = op_random(0.3f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = particle->velocity[0] * -(op_random(0.01f) + 0.02f);
        particle->acceleration[1] = particle->velocity[1] * -(op_random(0.01f) + 0.02f);
        particle->acceleration[2] = particle->velocity[2] * -(op_random(0.01f) + 0.02f);
        particle->accelerationScale = 1.0f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.05f;
        particle->colorDuration = 0;
        particle->life = 31;
    }
}
