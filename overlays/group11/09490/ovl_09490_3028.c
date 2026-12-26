/* Effect 09490 (Power Shot): the start of the attack: twelve balls, or in the other mode only one, for which the ball
 * in the caster's hand disappears. The second function lets a particle fade out in 60 frames. */
#include "trail_scene.h"
#include "p8_math.h"

void reels_attack_volley_init(void) {
    TrailScene *scene = g_scene;
    BounceGroup *group = &scene->bounce;
    s32 count = 12;

    if (group->mode != 0) {
        count = 1;
        effect_caster_weapon_hide();
    }
    group->count = count;
    group->delay = 0;
    group->next = 0;
    group->completed = 0;
}

void particle_fade_out_60f_tick(P8PObj *elem) {
    s32 left = elem->param.countdown - 1;
    s32 level;

    elem->param.countdown = left;
    level = fade_level(0x1000, 0, left, 60);
    elem->channels[0] = elem->channels[1] = elem->channels[2] = elem->channels[3] = level;
    if (left == 0) {
        elem->on_tick = 0;
    }
}
