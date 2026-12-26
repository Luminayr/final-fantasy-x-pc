/* Overlay 09521: Besaid splashes, start, update and end of the bubbles and of the small, middle, head and jump
 * splash, and the single droplets of the particle pool. */
#include "particle_step.h"
#include "particle_runtime.h"

#include "random_unit.h"
#include "ovl_resident.h"
#include "splash_part.h"
#include "externs.h"

typedef struct SceneVector {
    float x, y, z, w;
} __attribute__((aligned(8))) SceneVector;


extern Slot80 g_bubble_part;
extern Slot80 g_smallsplash_part;
extern Slot80 g_splash_part;
extern Slot80 g_headsplash_part;
extern Slot80 g_smallsplash2_part;
extern Slot80 g_jumpsplash_part;

extern Vec4 g_bubble_pos;
extern float g_smallsplash_base_pos[4];
extern float g_splash_base_pos[4];
extern float g_smallsplash2_base_pos[4];
extern float g_headsplash_pos[4];
extern float g_jumpsplash_pos[4];

extern char g_msg_s1_bubble_init[];
extern char g_msg_s1_bubble_close[];
extern char g_msg_s2_smallsplash_init[];
extern char g_msg_s2_smallsplash_close[];
extern char g_msg_s2_splash_init[];
extern char g_msg_s2_splash_close[];
extern SceneVector g_smallsplash2_fixed_pos;
extern char g_msg_s2_smallsplash2_init[];
extern char g_msg_s2_smallsplash2_close[];
extern char g_msg_s3_headsplash_init[];
extern char g_msg_s3_headsplash_close[];
extern char g_msg_s4_jumpsplash_init[];
extern char g_msg_s4_jumpsplash_close[];


int effect_unused_stub_return_1(void)
{
    return 1;
}

void besaid_splash_spawn_droplet(AnimatedParticlePool *pool, ShapeAnimation *animation, float *center)
{
    AnimatedParticle *droplet = anim_particle_pool_alloc(pool, animation);

    if (droplet == 0) {
        return;
    }
    droplet->remaining = 0x19;
    droplet->life = 0x19;
    droplet->flags = ANIM_PARTICLE_FADE;
    droplet->pos[0] = center[0] + RANDOM_SIGNED() * 7.0f;
    droplet->pos[1] = center[1] + RANDOM_SIGNED() * 7.0f;
    droplet->pos[2] = center[2] + RANDOM_SIGNED() * 7.0f;
    droplet->velocity[1] = RANDOM_UNIT();
    droplet->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    droplet->anim.scale = (float)((double)RANDOM_UNIT() * 0.02);
}

void besaid_splash_spawn_ball_spray(AnimatedParticlePool *pool, ShapeAnimation *animation, Vec4 *center)
{
    float direction[4];
    AnimatedParticle *droplet = anim_particle_pool_alloc(pool, animation);
    float radius;

    if (droplet == 0) {
        return;
    }
    droplet->remaining = 3;
    radius = RANDOM_UNIT() * 0.5f + 2.0f;
    direction[0] = RANDOM_SIGNED();
    direction[1] = RANDOM_SIGNED();
    direction[2] = RANDOM_SIGNED();
    direction[3] = 1.0f;
    sceVu0Normalize(direction, direction);
    droplet->pos[0] = center->x + direction[0] * radius;
    droplet->pos[1] = center->y + direction[1] * radius;
    droplet->pos[2] = center->z + direction[2] * radius;
    droplet->velocity[0] = RANDOM_SIGNED() * 0.01f;
    droplet->velocity[1] = RANDOM_SIGNED() * 0.01f;
    droplet->velocity[2] = RANDOM_SIGNED() * 0.01f;
    droplet->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    droplet->anim.scale = (RANDOM_UNIT() + 0.3f) * (1.0f / 150.0f);
    droplet->anim.alpha = 1.0f / 3.0f;
}

#define SHARED_FN besaid_splash_bubble_init
#include "shared/func_01B18BE0_09521.inc.c"
#undef SHARED_FN

#define SPLASH_BUBBLE_UPDATE besaid_splash_bubble_update
#include "shared/splash_bubble_update.inc.c"
#undef SPLASH_BUBBLE_UPDATE

int besaid_splash_bubble_close(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(&g_bubble_part);
    effect_debug_log(g_msg_s1_bubble_close, g_effect_frame);
    return 1;
}

int besaid_splash_small_init(void)
{
    effect_debug_log(g_msg_s2_smallsplash_init, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    start_splash_part(&g_smallsplash_part, 6, 0.03125f);
    Ch_OptposGet(g_tidus_chr, 6, g_smallsplash_base_pos);
    return 1;
}

int besaid_splash_small_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_smallsplash_part.pose.position.x = g_smallsplash_base_pos[0];
    g_smallsplash_part.pose.position.y = g_smallsplash_base_pos[1] - 0.5f + 0.2f;
    g_smallsplash_part.pose.position.z = g_smallsplash_base_pos[2] + 1.0f;
    if (!RunPart(&g_smallsplash_part)) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(&g_smallsplash_part);
        effect_debug_log(g_msg_s2_smallsplash_close);
        return 0;
    }
    return 1;
}

int besaid_splash_medium_init(void)
{
    effect_debug_log(g_msg_s2_splash_init);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    start_splash_part(&g_splash_part, 4, 0.0234375f);
    Ch_OptposGet(g_tidus_chr, 6, g_splash_base_pos);
    return 1;
}

int besaid_splash_medium_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_splash_part.pose.position.x = g_splash_base_pos[0];
    g_splash_part.pose.position.y = g_splash_base_pos[1] - 0.2f - 0.1f;
    g_splash_part.pose.position.z = g_splash_base_pos[2] + 1.0f;
    if (!RunPart(&g_splash_part)) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(&g_splash_part);
        effect_debug_log(g_msg_s2_splash_close);
        return 0;
    }
    return 1;
}

int besaid_splash_small2_init(void)
{
    float point4[4];
    float point6[4];
    SceneVector fixedPos = g_smallsplash2_fixed_pos;

    effect_debug_log(g_msg_s2_smallsplash2_init);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    start_splash_part(&g_smallsplash2_part, 7, 0.038000003f);
    Ch_OptposGet(g_tidus_chr, 6, point6);
    Ch_OptposGet(g_tidus_chr, 4, point4);
    g_smallsplash2_base_pos[0] = fixedPos.x;
    g_smallsplash2_base_pos[1] = point6[1] - 0.5f;
    g_smallsplash2_base_pos[2] = fixedPos.z;
    return 1;
}

int besaid_splash_small2_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_smallsplash2_part.pose.position.x = g_smallsplash2_base_pos[0];
    g_smallsplash2_part.pose.position.y = g_smallsplash2_base_pos[1] - 0.5f;
    g_smallsplash2_part.pose.position.z = g_smallsplash2_base_pos[2];
    if (!RunPart(&g_smallsplash2_part)) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(&g_smallsplash2_part);
        effect_debug_log(g_msg_s2_smallsplash2_close);
        return 0;
    }
    return 1;
}

int besaid_splash_head_init(void)
{
    effect_debug_log(g_msg_s3_headsplash_init);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    start_splash_part(&g_headsplash_part, 1, 0.03125f);
    Ch_OptposGet(g_tidus_chr, 1, g_headsplash_pos);
    g_headsplash_pos[1] += 1.0f;
    return 1;
}

int besaid_splash_head_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_headsplash_part.pose.position.x = g_headsplash_pos[0];
    g_headsplash_part.pose.position.y = g_headsplash_pos[1];
    g_headsplash_part.pose.position.z = g_headsplash_pos[2];
    if (!RunPart(&g_headsplash_part)) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(&g_headsplash_part);
        effect_debug_log(g_msg_s3_headsplash_close);
        return 0;
    }
    return 1;
}

int besaid_splash_jump_init(void)
{
    effect_debug_log(g_msg_s4_jumpsplash_init);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    start_splash_part(&g_jumpsplash_part, 2, 0.03125f);
    Ch_OptposGet(g_tidus_chr, 1, g_jumpsplash_pos);
    g_jumpsplash_pos[1] -= 5.0f;
    return 1;
}

int besaid_splash_jump_update(void)
{
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    MsCopyScreenMatrix(g_pppScreenMatrix);
    MsCopyCameraMatrix(g_pppCameraMatrix);
    g_jumpsplash_part.pose.position.x = g_jumpsplash_pos[0];
    g_jumpsplash_part.pose.position.y = g_jumpsplash_pos[1];
    g_jumpsplash_part.pose.position.z = g_jumpsplash_pos[2];
    if (!RunPart(&g_jumpsplash_part)) {
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppAllFreePObject(&g_jumpsplash_part);
        effect_debug_log(g_msg_s4_jumpsplash_close);
        return 0;
    }
    return 1;
}
