/* Starts the scene of Energy Rain: divides the work memory, sets up the particles and the state, and starts the
 * effect script and the two tasks of the scene. The includer declares P8PppMgr and P8Task and defines INIT_STATE, the
 * function that sets the state, and PARTICLE_TASK, the task of the particles. */
int energy_rain_scene_start(void)
{
    u8 *buffer = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = buffer + 0x40000;
    g_shape_packet_buf = buffer + 0x140000;
    g_scene_work = (EnergyRainWork *)(buffer + 0x1C0000);
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, buffer, 0x40000);
    INIT_STATE();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(energy_rain_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    task = effect_task_alloc(PARTICLE_TASK);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
