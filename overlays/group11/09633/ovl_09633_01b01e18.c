#include "scene.h"
#include "effect_script.h"
#include "p8_math.h"
#include "p8_api.h"

extern float g_glide_in_frames[];
extern P8PppMgr g_particle_mgr;
extern MagusSummonWork *g_scene_work;

void magus_summon_set_back_color(int red, int green, int blue);

#define MAGUS_SISTERS 0
#include "magus_backdrop.inc.c"

#define MAGUS_GLIDE_FRAMES g_glide_in_frames
#include "magus_sisters.inc.c"
