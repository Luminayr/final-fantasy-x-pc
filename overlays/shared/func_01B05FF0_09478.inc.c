/* One function shared by containers 09478, 09654: the includer defines SHARED_FN and declares the types and externs. */
void effect_chr_dispose_with_mgrp(int id);
void effect_target_draw_flags_restore(int idx);
void effect_set_opponents_visible(int visible);
void effect_target_set_org_mtx(int idx, void *matrix);
void effect_motion_seq_end(void *motion, int a1);
void effect_set_other_allies_visible(int visible);
void effect_camera_free(void);

void SHARED_FN(void)
{
    int i;

    Ch_Dispose(effect_target_get_handle(0));
    effect_chr_dispose_with_mgrp(0x3018);
    for (i = 1; i < g_cnt_aa8[1]; i++) {
        effect_target_draw_flags_restore(i);
    }
    if (g_state_db20->cleanedUp == 0) {
        effect_set_opponents_visible(1);
        effect_target_set_org_mtx(-1, 0);
        effect_motion_seq_end(g_sym_dae0, 0);
        effect_set_other_allies_visible(1);
        effect_camera_free();
    }
}
