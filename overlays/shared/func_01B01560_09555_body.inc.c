/* Body of the start function of 09555 and 09607; the parameter `effectId` is the id of the effect. */
    g_effect_id = effectId;
    effect_targets_init_battle(effectId);
    effect_save_screen_color();
    effect_task_pool_init();
    effect_list_pool_init();
    op_vram_clear(0x3400, 0x800);
    op_oef2_set2(&g_effect_oef2_data);
    effect_tex_clut_cue_range(&g_effect_oef2_data, 0, 1000);
    effect_sound_cue_range(&g_effect_oef2_data, 0, 1000);
    op_oef2_set2(g_sound_oef2_data);
    effect_sound_cue_range(g_sound_oef2_data, 0, 1000);
    g_ready_sent = 0;
    return 0;
