/* Shared: loads the model of the reaper, with its size, angle and motions. The includer declares what is used here. */
int reaper_chr_init(void)
{
    g_reaper_fade_done = 0;
    if (g_reaper_chr == 0) {
        g_reaper_chr = Ch_Allocate(0x3015);
        ChN_ReadSystemMGRP(0x3015, 1);
        Ch_SetMotionType(g_reaper_chr, 1);
        Ch_SetFieldMode(g_reaper_chr, 1);
        Ch_SetGravMode(g_reaper_chr, 0);
    }
    g_reaper_anchor_scale[2] = g_reaper_anchor_scale[1] = g_reaper_anchor_scale[0] = g_reaper_scale;
    g_reaper_anchor_scale[3] = 1.0f;
    g_reaper_anchor_rot[0] = 0.0f;
    g_reaper_anchor_rot[1] = 0.0f;
    g_reaper_anchor_rot[2] = 0.0f;
    g_reaper_anchor_rot[3] = 0.0f;
    effect_sys_motion_seq_init(&g_reaper_motion_seq, g_reaper_motion_cmds, g_reaper_chr);
    return 1;
}
