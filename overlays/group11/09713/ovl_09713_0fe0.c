#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s1_path_close[];

int yu_yevon_stage_log_close(void)
{
    effect_debug_log(g_msg_s1_path_close, g_effect_frame);
    return 1;
}
