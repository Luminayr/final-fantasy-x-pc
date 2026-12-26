#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern int g_effect_frame;
extern struct Chr *g_tidus_chr;
extern struct Chr *g_yuna_chr;
extern float g_ripple_light_tidus_surface_y;
extern float g_ripple_light_yuna_surface_y;
extern Slot80 g_ripple_light_parts[];
extern char g_msg_s1_hamonlight_init[];

extern void lake_build_surface_mtx_bone3(void *, struct Chr *, float, float);

#include "shared/lake_ripple_light_init.inc.c"

#define FIRST_CHR g_tidus_chr
#define FIRST_WATER_Y g_ripple_light_tidus_surface_y
#define SECOND_CHR g_yuna_chr
#define SECOND_WATER_Y g_ripple_light_yuna_surface_y
#include "shared/func_01B01428_09708.inc.c"
#undef FIRST_CHR
#undef FIRST_WATER_Y
#undef SECOND_CHR
#undef SECOND_WATER_Y
