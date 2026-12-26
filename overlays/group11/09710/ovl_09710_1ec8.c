#include "looping_particle.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern float g_swim_float_move_y;
extern int g_effect_frame;
extern struct Chr *g_yuna_chr;
extern char g_msg_s1_swimmove_init[];

extern void effect_debug_draw_matrix_axes(void *, float);
extern void chr_get_elem_mtx_normalized(void *, int, void *);
extern void mtx_look_dir(float (*)[4], float *);

int macalania_spring3_swimmove_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_swimmove_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_MOVE);
    SetPartPosition(part, 0.0f, 0.0f, 0.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.2059500068f);
    return 1;
}

#define SHARED_FN macalania_spring3_swimmove_update
#define SHARED_S1 g_swim_float_move_y
#include "shared/func_01B01F78_09710.inc.c"
#undef SHARED_FN
#undef SHARED_S1
