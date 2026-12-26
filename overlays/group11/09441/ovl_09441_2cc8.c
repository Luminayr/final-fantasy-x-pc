/* Effect 09441 (Tornado): two flashes in a row: the picture goes to white in 30 frames and back to normal in 60. */
#include "scene.h"

void tornado_double_flash_start(void) {
    SceneWork_09441 *work = g_scene;
    ColorTrack *flash = &work->colors[1];

    flash->end[2] = 0xFF;
    flash->end[1] = 0xFF;
    flash->end[0] = 0xFF;
    flash->end[3] = 0x80;
    flash->blend = 0x48;
    flash->start[3] = 0;
    flash->start[2] = 0;
    flash->start[1] = 0;
    flash->start[0] = 0;
    flash->delay = 0;
    flash->fix = 0;
    effect_color_flash_start(flash, 0x1E);
    flash->hold = 1;

    flash = &work->colors[2];
    flash->start[2] = 0xFF;
    flash->start[1] = 0xFF;
    flash->start[0] = 0xFF;
    flash->start[3] = 0x80;
    flash->blend = 0x48;
    flash->end[3] = 0;
    flash->end[2] = 0;
    flash->end[1] = 0;
    flash->end[0] = 0;
    flash->fix = 0;
    flash->delay = 0x1F;
    effect_color_flash_start(flash, 0x3C);
}
