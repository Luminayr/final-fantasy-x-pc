/* Overlay 09716: death of a boss, small effects that the script calls: two kinds of sparks at random places near it,
 * the change of its colors in 80 frames, and the white flash that also stops its texture animation. */
#include "common.h"
#include "effect_script.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern struct T6_PackBuf *g_caster_hsv_palette;

struct Chr;
extern void op_chara_hsv(struct Chr *, void *, int, int, int, int);
struct Chr;
extern void Ch_TextureSetAnimTimer(struct Chr *chr, int value);

static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

/* From 0, with duration frames left, to end when none is left. */
static inline int ramp_int(int end, int left, int duration)
{
    int elapsed = duration - left;
    return (elapsed * end) / duration;
}

void boss_hsv_death_spawn_sparks1_step(EffectScript *script)
{
    BossHsvDeathWork *work = g_scene_work;

    if (--script->reg[0].number <= 0) {
        P8PObj *spark;

        script->reg[0].number = rand() % 6 + 5;
        spark = particle_obj_pool_alloc();
        if (spark != 0) {
            float sizeChange = op_random(0.2f);
            particle_mgr_start(&g_particle_mgr, spark, 1, (sizeChange + 1.0f) * 0.3f, 0, 0, 0);
            copy_vec(&spark->trans, &work->position);
            spark->rot.v.y = work->rotation.v.y;
            spark->offset.v.x = op_random(30.0f) + 30.0f;
            spark->offset.v.y = op_random(40.0f) + -60.0f;
            spark->offset.v.z = op_random(30.0f) + 30.0f;
        }
    }
}

void boss_hsv_death_spawn_sparks0_step(EffectScript *script)
{
    BossHsvDeathWork *work = g_scene_work;

    if (--script->reg[0].number <= 0) {
        P8PObj *spark;

        script->reg[0].number = rand() % 6 + 5;
        spark = particle_obj_pool_alloc();
        if (spark != 0) {
            float sizeChange = op_random(0.2f);
            particle_mgr_start(&g_particle_mgr, spark, 0, (sizeChange + 1.0f) * 0.3f, 0, 0, 0);
            copy_vec(&spark->trans, &work->position);
            spark->rot.v.y = work->rotation.v.y;
            spark->offset.v.x = op_random(30.0f) + 30.0f;
            spark->offset.v.y = op_random(50.0f) + -60.0f;
            spark->offset.v.z = op_random(30.0f) + 30.0f;
        }
    }
}

void boss_hsv_death_hsv_shift_task(P8Task *task)
{
    BossHsvDeathWork *work = g_scene_work;
    int framesLeft;
    int hue;
    int value;
    int saturation;

    framesLeft = work->hsvFrames;
    if (framesLeft > 0) {
        framesLeft--;
        work->hsvFrames = framesLeft;
    }

    hue = ramp_int(256, framesLeft, 80);
    saturation = ramp_int(-64, framesLeft, 80);
    value = ramp_int(-40, framesLeft, 80);

    op_chara_hsv(effect_target_get_handle(-1), g_caster_hsv_palette, hue, saturation, value, 0);
    if (work->hsvFrames <= 0) {
        effect_task_free(task);
    }
}

void boss_hsv_death_flash_stop_tex_anim(void)
{
    ColorTrack *flash = &g_scene_work->flash;

    flash->start[2] = 0xFF;
    flash->start[1] = 0xFF;
    flash->start[0] = 0xFF;
    flash->start[3] = 0x80;
    flash->end[2] = 0xFF;
    flash->end[1] = 0xFF;
    flash->end[0] = 0xFF;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 0x1E);
    Ch_TextureSetAnimTimer(effect_target_get_handle(-1), 0);
}
