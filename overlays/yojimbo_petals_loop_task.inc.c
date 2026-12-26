/* The petals that fall and the mist that rises while Yojimbo is there (09474, 09644): one new particle of each
 * every 100 frames. The includer declares P8PObj, P8Task, YojimboWork and what else is used here. */
void yojimbo_summon_petals_loop_task(P8Task *task)
{
    YojimboWork *work = g_scene;
    P8PObj *petals;

    if (--work->petalsFrames > 0) {
        return;
    }
    work->petalsFrames = 100;

    petals = particle_obj_pool_alloc();
    if (petals != 0) {
        particle_mgr_start(&g_particle_mgr, petals, YOJIMBO_PARTICLE_PETALS, 0.01f, 0, 0, 0);
        copy_vec(&petals->trans, &work->origin);
        petals->rot.f[1] = work->yaw;

        petals = particle_obj_pool_alloc();
        if (petals != 0) {
            particle_mgr_start(&g_particle_mgr, petals, YOJIMBO_PARTICLE_MIST, 0.02f, 0, 0, 0);
            copy_vec(&petals->trans, &work->origin);
            petals->rot.f[1] = work->yaw;
        }
    }
}
