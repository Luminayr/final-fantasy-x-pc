/* The white flash over the scene and the color behind it (09555, 09633). The includer has the type MagusSummonWork and
 * declares the externs. */
void magus_summon_flash_white_short(void)
{
    MagusSummonWork *work = g_scene_work;
    ColorTrack *flash = &work->flashes[0];

    flash->end[2] = 255;
    flash->end[1] = 255;
    flash->end[0] = 255;
    flash->end[3] = 128;
    flash->blend = 0x48;
    flash->start[3] = 0;
    flash->start[2] = 0;
    flash->start[1] = 0;
    flash->start[0] = 0;
    flash->delay = 0;
    flash->fix = 0;
    effect_color_flash_start(flash, 20);
    flash->hold = 1;

    flash = &work->flashes[1];
    flash->start[2] = 255;
    flash->start[1] = 255;
    flash->start[0] = 255;
    flash->start[3] = 128;
    flash->blend = 0x48;
    flash->end[3] = 0;
    flash->end[2] = 0;
    flash->end[1] = 0;
    flash->end[0] = 0;
    flash->fix = 0;
    flash->delay = 21;
    effect_color_flash_start(flash, 30);
}

void magus_summon_set_back_color(s32 red, s32 green, s32 blue)
{
    s32 color[4];
    color[0] = red;
    color[1] = green;
    color[2] = blue;
    color[3] = 128;
    yiSetBackColor(color);
}
