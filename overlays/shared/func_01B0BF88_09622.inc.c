/* Power Wave (09622, 09693): starts the glow round a character, a second model over it in purple. It begins
 * invisible; power_wave_chr_glow_task moves its alpha. The includer declares what is used here. */
void power_wave_chr_glow_start(EgoFadeModel *glow, EgoPairActor *actor, EgoStdMat *transform, void *buffer, s32 size) {
    ego_task_init(&glow->task, power_wave_chr_glow_task, glow);
    ego_task_push_back(&g_task_tag, &glow->task);

    ego_chr_ovr_init(&glow->draw, &g_effect_root, actor, transform, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_TEXTURES, 2));
    ego_chr_ovr_build_mdc(&glow->draw, buffer, size, 0xF0000, 0xBB800, 2, g_SgPacketPtr, 1);

    glow->target = actor;
    glow->draw.red = 128;
    glow->draw.green = 32;
    glow->draw.blue = 128;
    glow->draw.alpha = 0;
    glow->speed0 = 0;
    glow->state = POWER_WAVE_GLOW_START;
}
