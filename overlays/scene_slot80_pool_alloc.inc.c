/* The first free sprite, null if all are used. */
#include "scene_objects.h"

extern SceneSlot80 g_sprite_pool[256];

SceneSlot80 *scene_slot80_pool_alloc(void)
{
    int i;
    SceneSlot80 *sprite = g_sprite_pool;
    for (i = 256; i != 0; i--, sprite++) {
        if (sprite->animation == 0) {
            return sprite;
        }
    }
    return 0;
}
