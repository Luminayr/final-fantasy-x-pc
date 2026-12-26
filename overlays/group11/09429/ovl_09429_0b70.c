/* Effect 09429 (Rainbow, Photon Wings): start of the scene. Particles and glow sprites appear one after another on 22
 * bones of the caster, who is drawn brighter. From frame 140 on rays fly around the center of the targets, from 144 on
 * with screen blur and shake; each target gets three bursts, the first after 153 to 160 frames. The first two bring
 * only the hit motion, the third the damage. rainbow_main_task ends the effect when motion, particles, blur and shake
 * are done. */
#include "common.h"
#include "ffx/types.h"
#include "p8_motion.h"
#include "blur_track.h"
#include "particle_shake.h"
#include "attached_particle.h"
#include "common.h"
#include "ffx/oef2.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_effects.h"
#include "target_shade_pulse.h"
#include "p8_api.h"
#include "vector_ops.h"
extern u8 g_work_mem[];
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern u8 *g_shape_packet_buf;
extern P8PppMgr g_particle_mgr;
extern Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern P8Targets g_targets;
extern int g_caster_joint_ids[];
extern P8SeqCmd g_caster_sound_cmds[];
extern P8SeqCmd g_targets_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern P8Motion g_motion_seq;
extern BlurTrack *g_screen_blur;
extern ParticleShake *g_screen_shake;
extern void rainbow_main_task(P8Task *);
extern void rainbow_emit_rays_task(P8Task *);
extern void rainbow_attach_bone_cb(P8PObj *);

extern P8Task *attached_particle_pool_init(AttachedParticle *, int);
extern AttachedParticle *attached_particle_pool_alloc(void);

/* Reserves 0x60 bytes for each sound. */
typedef struct {
    P8SoundFollower follower;
    u8 pad5C[4];
} RainbowSound;

/* Work memory of the scene, behind the particle heap and the packet buffers. */
typedef struct {
    P8PObj casterParts[22];         /* 0x0000; two for each of the eleven steps */
    P8PObj targetParts[8][3];       /* 0x1A20 */
    BlurTrack blur;                 /* 0x36A0 */
    ParticleShake shake;            /* 0x36BC */
    TargetShadePulse shadePulse;    /* 0x36EC */
    AttachedParticle bonded[32];    /* 0x3720 */
    RainbowSound sounds[2];         /* 0x4520; of the caster and of the targets */
} RainbowWork;

#define RAINBOW_WORK ((RainbowWork *)(heap + WORK_RAINBOW))

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_PARTICLE_OBJECTS = 0x160000,
    WORK_RAINBOW = 0x165000
};

int rainbow_scene_init(void)
{
    float target_pos[4];
    u8 *heap = g_work_mem;
    int i;
    int j;
    int delay;
    P8PObj *obj;
    BlurTrack *blur;
    ParticleShake *shake;
    TargetShadePulse *pulse;
    RainbowSound *sound;
    P8Task *task;

    g_particle_heap_buf = heap;
    g_ppp_packet_buf = heap + WORK_PPP_PACKETS;
    g_shape_packet_buf = heap + WORK_SHAPE_PACKETS;
    {
        P8PppMgr *mgr = &g_particle_mgr;
        int chr = 0;

        mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
        particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
        effect_target_get_yaw(-1);

        /* After 40 frames the first two particles on the bones of the caster, then two more every 4 frames. */
        delay = 40;
        obj = RAINBOW_WORK->casterParts;
        for (i = 0; i < 11; i++) {
            particle_mgr_start(mgr, obj, RAINBOW_PARTICLE_CASTER_GLOW, 0.15f, delay, 0, 0);
            obj->param.chr = chr++;
            obj->on_tick = rainbow_attach_bone_cb;
            obj->mode = 2;
            obj++;
            particle_mgr_start(mgr, obj, RAINBOW_PARTICLE_CASTER_GLOW, 0.15f, delay, 0, 0);
            obj->param.chr = chr++;
            obj->on_tick = rainbow_attach_bone_cb;
            obj->mode = 2;
            obj++;
            delay += 4;
        }
    }

    for (i = 0; i < g_targets.count; i++) {
        /* three bursts for each target: the first after 153 to 160 frames, the next ones 13 to 20 frames later each;
         * the third one does the damage */
        obj = RAINBOW_WORK->targetParts[i];
        effect_target_get_pos(i, target_pos, 0);
        delay = 140;
        for (j = 0; j < 3; j++) {
            P8PObjFn cb;
            delay += rand() % 8 + 13;
            cb = (j == 2) ? particle_apply_damage : particle_apply_hit_motion_only;
            particle_mgr_start(&g_particle_mgr, obj, RAINBOW_PARTICLE_RAY, 0.2f, delay, 0, cb);
            obj->rot.v.x = op_random(0.17453293f);
            obj->rot.v.y = op_random(6.2831855f);
            obj->rot.v.z = op_random(0.17453293f);
            copy_vec4_a3(obj->trans.f, target_pos);
            obj->param.chr = effect_target_get_chr_id(i);
            obj++;
        }
    }

    particle_obj_pool_init(heap + WORK_PARTICLE_OBJECTS, 64);
    attached_particle_pool_init(RAINBOW_WORK->bonded, 32);

    /* the glow sprites, two more every 2 frames; each lives 40 frames: 16 to grow, 11 at full size, 13 to shrink,
     * down to a fifth */
    delay = 0;
    for (i = 0; i < 22; i++) {
        AttachedParticle *particle = attached_particle_pool_alloc();

        if (particle == 0) {
            break;
        }
        shape_player_init(&particle->animation,
                          *particle_mgr_get_shape_anim(&g_particle_mgr, RAINBOW_SPRITE_CASTER_GLOW));
        particle->target = -1;
        particle->baseScale = 0.2f;
        particle->joint = g_caster_joint_ids[i];
        particle->angle = 0.0f;
        particle->angularVelocity = 0.0f;
        particle->life = 40;
        particle->colorDuration = 0;
        particle->scaleFactor = 0.0f;
        particle->growFrames = 15;
        particle->holdFrames = 10;
        particle->shrinkFrames = 15;
        particle->scaleFrame = 0;
        particle->delay = delay;
        if (i & 1) {
            delay += 2;
        }
    }

    /* blur and shake while the bursts come: after 144 frames, for 76 */
    blur = &RAINBOW_WORK->blur;
    blur->onFinish = 0;
    blur->start = 80;
    blur->end = 0;
    blur->delay = 144;
    effect_screen_blur_start(blur, 76);
    g_screen_blur = blur;

    shake = &RAINBOW_WORK->shake;
    effect_screen_shake_start(shake, 76);
    shake->delay = 144;
    shake->curve[0][0] = 1.0f;
    shake->curve[0][1] = 1.0f;
    shake->curve[0][2] = 0.0f;
    shake->curve[1][0] = 4.0f;
    shake->curve[1][1] = 4.0f;
    shake->curve[1][2] = 0.0f;
    shake->flags |= 3;
    g_screen_shake = shake;
    /* the rays between frame 140 and 204 */
    g_ray_emit_delay_frames = 140;
    g_ray_emit_frames_left = 64;
    g_ray_emit_interval_timer = 0;

    /* the caster gets twice as bright in 32 frames; 111 frames after the start he gets normal again in 16 (the delay
     * begins with the next frame) */
    pulse = &RAINBOW_WORK->shadePulse;
    pulse->shadeR = 2.0f;
    pulse->shadeG = 2.0f;
    pulse->shadeB = 2.0f;
    pulse->shadeFadeFrames = 32;
    pulse->shadeFadeDelay = 0;
    pulse->endFadeFrames = 16;
    pulse->endFadeDelay = 110;
    pulse->targetIndex = -1;
    effect_target_shade_pulse_start(pulse);

    /* sounds, the motion and the tasks */
    sound = RAINBOW_WORK->sounds;
    effect_sound_follower_start(&sound->follower, &g_effect_oef2_data, g_caster_sound_cmds, 1);
    sound->follower.target = -1;
    effect_sound_follower_start(&sound[1].follower, &g_effect_oef2_data, g_targets_sound_cmds, 2);

    effect_motion_seq_init(-1, &g_motion_seq, g_caster_motion_cmds);
    task = effect_task_alloc(shape_draw_work_reset_packet);
    task->group = 1;
    effect_task_enqueue(task);
    effect_task_enqueue(effect_task_alloc(rainbow_emit_rays_task));
    task = effect_task_alloc(rainbow_main_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
