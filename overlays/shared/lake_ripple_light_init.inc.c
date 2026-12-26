/* Shared: starts the light on a ripple of the lake. The includer declares Slot80, PARTICLE_PART and what else is used
 * here. */
int lake_ripple_light_init(Slot80 *slot)
{
    effect_debug_log(g_msg_s1_hamonlight_init, g_effect_frame);
    StartParticlePart(slot, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_RIPPLE_LIGHT);
    SetPartPosition(slot, 0.0f, 0.0f, 0.0f);
    SetPartAngles(slot, 0, 0, 0);
    SetPartScale(slot, 0.06f);
    return 1;
}
