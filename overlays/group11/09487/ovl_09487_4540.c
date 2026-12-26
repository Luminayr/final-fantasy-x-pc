#include "group11/09734/sys_motion_seq.h"
#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern struct Chr *g_reaper_chr;
extern SysMotionEntry g_reaper_motion_cmds[];
extern float g_reaper_scale;
extern float g_reaper_anchor_rot[4];
extern float g_reaper_anchor_scale[4];
extern int g_reaper_fade_done;
extern SysMotionSeq g_reaper_motion_seq;

struct Chr;

#include "shared/reaper_chr_init.inc.c"
