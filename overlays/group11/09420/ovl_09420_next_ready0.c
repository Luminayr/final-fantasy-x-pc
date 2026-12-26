#include "common.h"
#include "ovl_resident.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern int g_effect_id;

#include "shared/timed_effect_ready_poll_ungated.inc.c"
