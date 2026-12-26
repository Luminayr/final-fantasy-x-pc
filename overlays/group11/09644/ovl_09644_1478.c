#include "common.h"

#include "ovl_resident.h"
#include "p8_motion.h"
#include "yojimbo_scene.h"
#include "externs.h"
extern P8Motion g_caster_motion_seq;


#define SCENE_CLEANUP yojimbo_summon_short_scene_cleanup
#include "../../yojimbo_scene_cleanup.inc.c"
