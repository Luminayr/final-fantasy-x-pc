#include "scene.h"
#include "p8_math.h"

void particle_fade_out_60f_tick(P8PObj *particle) {
    s32 left = --particle->param.countdown;
    s32 level = fade_level(0x1000, 0, left, 60);

    particle->channels[3] = level;
    particle->channels[2] = level;
    particle->channels[1] = level;
    particle->channels[0] = level;
    if (left == 0) {
        particle->on_tick = 0;
    }
}
