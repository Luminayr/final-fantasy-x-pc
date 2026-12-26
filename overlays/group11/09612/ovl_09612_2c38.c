#include "particle_part_scene.h"
#include "p8_api.h"

extern PartScene9612 *g_scene_work;
extern void ifrit_summon_debris_part1_cb(struct ScriptWork *, void *);
extern void ifrit_summon_debris_part2_cb(struct ScriptWork *, void *);
extern void ifrit_summon_spawn_burst_rocks(void);
extern void ifrit_summon_spawn_rising_sparks(void);

void ifrit_summon_debris_explode_start(void) {
    PartScene9612 *scene = g_scene_work;
    PartCallback *firstCallbacks = scene->parts.firstCallbacks;
    ParticlePart *firstParts = scene->parts.first;
    P8PObj *firstObject = &scene->parts.objects[3];
    PartCallback *secondCallbacks = scene->parts.secondCallbacks;
    ParticlePart *secondParts = scene->parts.second;
    P8PObj *secondObject = &scene->parts.objects[5];
    BlurTrack *blur = &scene->blurs[0];
    ParticleShake *shake = &scene->shakes[0];
    ParticlePart *part;
    s32 i;

    for (i = 0x2F; i >= 0; i--) {
        firstCallbacks[i] = 0;
    }
    for (i = 0x16; i < 0x30; i++) {
        firstCallbacks[i] = ifrit_summon_debris_part1_cb;
    }
    part = firstParts;
    for (i = 0; i < 0x1A; i++, part++) {
        part->state = 0;
    }
    firstObject->partCallbacks = firstCallbacks;

    for (i = 0x1E; i >= 0; i--) {
        secondCallbacks[i] = 0;
    }
    for (i = 4; i < 0x1F; i++) {
        secondCallbacks[i] = ifrit_summon_debris_part2_cb;
    }
    part = secondParts;
    for (i = 0; i < 0x1B; i++, part++) {
        part->state = 0;
    }
    secondObject->partCallbacks = secondCallbacks;

    ifrit_summon_spawn_burst_rocks();
    ifrit_summon_spawn_rising_sparks();

    scene->blurs[0].onFinish = 0;
    blur->start = 0x64;
    blur->end = 0x28;
    blur->delay = 0;
    effect_screen_blur_start(blur, 0x50);

    effect_screen_shake_start(shake, 0x28);
    SetPartShake(shake);
}
