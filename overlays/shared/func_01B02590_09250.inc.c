/* One function shared by containers 09250, 09395, 09414, 09415, 09419, 09420, 09521, 09532, 09533, 09549, 09685, 09713: the includer defines SHARED_FN and SHARED_S*, the overlay symbols it uses, and declares the types and externs. */
AnimatedParticle *SHARED_FN(AnimatedParticlePool *pool, ShapeAnimation *animation)
{
    int i;
    AnimatedParticle *particle = pool->items;
    for (i = 0; i < pool->count; i++, particle++) {
        if (particle->active == 0) {
            SHARED_S1(particle, animation);
            return particle;
        }
    }
    return 0;
}
