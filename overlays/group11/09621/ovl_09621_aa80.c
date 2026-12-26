/* Effect 09621 (Ultimate Jecht Shot): starts a fade of the background colour of the battle map (EgoBgValL), to a
 * given colour or back to the original one. If a fade was started before, the new one starts from the goal of that
 * one. */
#include "ego_bg_val_l.h"
#include "ovl_resident.h"

void EgoBgValL_start_color_fade(BgColorFade *arg)
{
    EgoFloat4 color;
    EgoBgValL *light = arg->light;

    if (!(light->flags & 8)) {
        color.x = light->mapColor.x * light->scale.x;
        color.y = light->mapColor.y * light->scale.y;
        color.z = light->mapColor.z * light->scale.z;
        color.w = light->mapColor.w * light->scale.w;
        sceVu0CopyVector(&light->originalColor, &color);
    } else {
        sceVu0AddVector(&color, &light->color, &light->colorDelta);
    }
    sceVu0CopyVector(&light->color, &color);

    if (arg->restore) {
        sceVu0SubVector(&light->colorDelta, &light->originalColor, &color);
        light->flags |= 0x10;
    } else {
        sceVu0SubVector(&light->colorDelta, arg->color, &color);
    }

    light->colorProgress = 0.0f;
    light->colorRate = arg->rate;
    light->flags |= 8;
}
