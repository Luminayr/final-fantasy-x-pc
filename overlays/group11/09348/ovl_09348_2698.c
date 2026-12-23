#include "particle_part_scene.h"


extern PartScene9348 *D_01B0AB88;
extern u8 D_01B01050[];
extern float float_table_sample_smooth(void *, int, int, float);

void ifrit_summon_platform_rise_step(void) {
    PartScene9348 *s = D_01B0AB88;
    float f = float_table_sample_smooth(D_01B01050, 5, 1, s->phase);
    float first;
    float phase;

    float base;
    float second;

    float step;
    float offset;
    float height;

    base = s->vec1570[1];
    step = 65.0f;
    first = base;
    offset = 47.0f;

    height = base + f;
    second = first;

    first = first + step;
    phase = s->phase;
    second = second + step;
    base = base + offset;
    step = 0.1f;
    first = first + f;


    s->vec14E0[1] = height;
    phase = phase + step;
    s->vec1540[1] = height;

    base = base + f;

    second = second + f;

    *(volatile float *)&s->parts.objects[3].trans.v.y = first;
    *(volatile float *)&s->phase = phase;
    *(volatile float *)&s->vec1560[1] = base;
    *(volatile float *)&s->parts.objects[5].trans.v.y = second;
}
