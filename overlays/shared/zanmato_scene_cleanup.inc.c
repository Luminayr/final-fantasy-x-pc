/* 09478, 09654: end of the scene: the sword goes, the targets and the camera get their old state. The includer
 * declares what is used here. */
void effect_target_draw_flags_restore(int idx);

void zanmato_scene_cleanup(void)
{
    int i;

    Ch_Dispose(effect_target_get_handle(0));
    effect_chr_dispose_with_mgrp(ZANMATO_MODEL_SWORD);
    for (i = 1; i < g_targets.count; i++) {
        effect_target_draw_flags_restore(i);
    }
    if (g_scene->cleanedUp == 0) {
        effect_set_opponents_visible(1);
        effect_target_set_org_mtx(-1, 0);
        effect_motion_seq_end(&g_motion_seq, 0);
        effect_set_other_allies_visible(1);
        effect_camera_free();
    }
}
