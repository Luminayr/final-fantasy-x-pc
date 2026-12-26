#include "paired_scene.h"
#include "p8_api.h"

extern Scene9478 *g_scene;

int zanmato_poll_prop(void)
{
    return effect_chr_load_poll(g_scene->resourceId) == 1;
}
