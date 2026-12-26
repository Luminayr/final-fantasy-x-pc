#include "common.h"

#include "ovl_resident.h"
#include "p8_motion.h"
#include "yojimbo_scene.h"

extern P8Motion g_yuna_motion_seq;
extern P8Motion g_caster_motion_seq;

void op_et_notice3_origin_on(void);

#define SCENE_CLEANUP yojimbo_summon_scene_cleanup
#define FULL_SCENE
#include "../../yojimbo_scene_cleanup.inc.c"
