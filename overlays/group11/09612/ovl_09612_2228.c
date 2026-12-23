#include "particle_part_scene.h"


extern u8 D_01B01030[];
extern PartScene9612 *D_01B0A568;
extern float float_table_sample_smooth(void *, int, int, float);

void dark_ifrit_summon_platform_rise_step(void)
{
    PartScene9612 *s = D_01B0A568;
    float d = float_table_sample_smooth(D_01B01030, 5, 1, s->phase);
    float f3;

    float f2;
    float f6;

    float f5;
    float f4;
    float f1;

    f3 = s->vec1510[1];
    f2 = 65.0f;
    f6 = 47.0f;
    f5 = f3;
    f4 = f3;

    f5 += f2;
    f3 += f2;
    f1 = s->phase;
    f4 += f6;
    f2 = 0.1f;

    f5 += d;
    f4 += d;
    f3 += d;
    f1 += f2;

    s->parts.objects[5].trans.v.y = f5;
    *(volatile float *)&s->parts.objects[3].trans.v.y = f3;
    s->phase = f1;
    *(volatile float *)&s->vec1500[1] = f4;
}
