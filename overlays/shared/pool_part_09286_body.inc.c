/* Body of the start of the pool of simple particles; the parameters are buf and count. It returns the task of the pool. */
    int i;
    P8Task *task;

    g_simple_particle_pool = buf;
    for (i = 0; i < count; i++, buf++) {
        buf->active = 0;
    }
    g_simple_particle_next_index = 0;
    g_simple_particle_pool_size = count;
    g_part_unk = 0;
    task = effect_task_alloc(simple_particle_pool_update);
    effect_task_enqueue(task);
    return task;
