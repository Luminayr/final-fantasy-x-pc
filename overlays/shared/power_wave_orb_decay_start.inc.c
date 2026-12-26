/* Shared: starts the light that is left where an orb was (particle 6). The includer declares EgoDecayEffect, EgoTask,
 * EgoVec and what else is used here. */
void power_wave_orb_decay_start(EgoDecayEffect *light, EgoVec *target) {
    ego_task_init((EgoTask *)light, power_wave_orb_decay_task, light);
    ego_task_push_back(&g_task_tag, (EgoTask *)light);

    ego_th_line_init(&light->origin, &g_effect_root, target);
    light->remaining = 80.0f;
    ego_vec_init(&light->scale, &g_effect_root);
    light->scale.v.x = 1.0f;
    light->scale.v.y = 1.0f;
    light->scale.v.z = 1.0f;
    light->scale.v.w = 0.15f;
    ego_std_mat_init(&light->transform, &g_effect_root, &g_root_mat, &light->origin, &g_root_rot, &light->scale);
    light->transform.order = 1;
    ego_part_init(&light->effect, &g_effect_root, &light->transform, g_particle_cfg, &g_particle_heap_mgr, 6);
    light->state = 0;
}
