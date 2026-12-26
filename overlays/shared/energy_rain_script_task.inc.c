/* The script task of the two Energy Rain scenes, 09436 and 09493 (under water). The includer has included scene.h and
 * defines ENERGY_RAIN_CLEANUP. */
void energy_rain_script_task(P8Task *task)
{
    EnergyRainWork *work = g_scene_work;
    int scriptDone;
    int motionDone;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    scriptDone = effect_script_run(&g_scene_script);
    motionDone = effect_motion_seq_update(&g_caster_motion_seq);
    if (scriptDone != 0 && motionDone != 0) {
        work->finished = 1;
        ENERGY_RAIN_CLEANUP();
        effect_task_free(task);
    } else {
        copy_vec(&work->casterMatrix.r[3], &work->casterPosition);
    }
}
