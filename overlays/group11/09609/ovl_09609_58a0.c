#include "scene.h"

void reels_attack_volley_init_selected(void) {
    ReelsScene *scene = g_scene;
    BounceGroup *group = &scene->bounce;

    if (group->mode == 1) {
        effect_caster_weapon_hide();
    }
    group->delay = 0;
    group->next = 0;
    group->count = scene->current->count;
    group->completed = 0;
}
