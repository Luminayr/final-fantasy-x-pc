/* Effect 09552 (Jump): start and main task of the scene. The caster, with an afterimage on the weapon, moves from frame
 * 56 to 83 to a point in front of the first target; particles appear at its place when it leaves. When it arrives,
 * particles, a flash and a screen shake follow and the damage is applied. For a flying target that is 3 frames earlier
 * and at the height of its body, with more particles on the ground. From frame 120 on the caster moves back to the
 * battle position, and the main task ends the effect. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "particle_shake.h"
#include "p8_character_path.h"
#include "color_track.h"
#include "p8_effects.h"
#include "p8_particle_setup.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "p8_api.h"

/* The particles of the effect, named after what the scene does with them. */
enum JumpParticle {
    JUMP_PARTICLE_HIT_FLYING = 0,
    JUMP_PARTICLE_HIT = 1,         /* the target stands on the ground */
    JUMP_PARTICLE_GROUND_HIT = 2,  /* below HIT_FLYING */
    JUMP_PARTICLE_TAKE_OFF = 3     /* at the caster when it leaves */
};

extern PppPropOps g_particle_prop_ops[];
extern P8SeqCmd g_caster_sound_cmds[];
extern P8SeqCmd g_hit_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern P8Motion g_caster_motion_seq;
extern P8CharacterPath g_caster_paths[];
extern ColorTrack g_hit_flash;
extern ParticleShake g_screen_shake;
extern P8SoundFollower g_caster_sound_follower;
extern s32 g_weapon_afterimage_id;
extern s32 g_afterimage_frames_left;
extern s32 g_return_delay_frames_left;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_particles[];
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern int effect_target_is_party(int);

void jump_main_task(P8Task *task);
void jump_snap_target_y_cb(P8PObj *particle);

int jump_scene_init(void)
{
    u8 *mem = g_work_mem;
    struct Oef2Hdr *res;
    P8PppMgr *mgr;
    P8PObj *particle;
    P8Point dest_pos;
    P8Point caster_rot;
    P8Point local_offset;
    P8Task *task;
    int delay;

    {
        u8 *packets = mem + 0x40000;
        g_particle_heap_buf = mem;
        g_ppp_packet_buf = packets;
    }
    res = &g_effect_oef2_data;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(res, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);

    caster_rot.x = 0.0f;
    caster_rot.y = effect_target_get_yaw(-1);
    caster_rot.z = 0.0f;

    /* The particles at the caster when it leaves. */
    particle = &g_particles[3];
    particle_mgr_start(mgr, particle, JUMP_PARTICLE_TAKE_OFF, 0.01f, 53, 0, 0);
    effect_target_get_pos(-1, &particle->trans.v, 0);
    particle->rot.v.y = caster_rot.y;
    particle->trans.v.y -= 0.5f;
    particle->offset.v.z = -4.0f;

    /* The caster stops in front of the target, at the width of the target and 32 units more. */
    effect_target_get_pos(0, &dest_pos, 3);
    local_offset.x = 0.0f;
    local_offset.y = 0.0f;
    local_offset.z = effect_target_get_width(0) + 32.0f;
    vec3_add_rotated_offset(&caster_rot, &dest_pos, &local_offset);

    effect_chr_path_start(&g_caster_paths[0], -1, &dest_pos, 0.2f, 1.0f, 1.0f, 27);
    g_return_delay_frames_left = 120;
    g_caster_paths[0].motion.done = 1;
    g_caster_paths[0].delay = 56;
    g_caster_paths[1].flags = 0;

    /* The blast at the target, with the sound of the hit. The damage falls due when it starts. */
    if (effect_target_is_flying(0) == 0) {
        u8 *sound_seq;
        particle = &g_particles[1];
        particle_mgr_start(mgr, particle, JUMP_PARTICLE_HIT, 0.015f, 83, 0, effect_apply_damage_all);
        effect_target_get_pos(0, &particle->trans.v, 3);
        copy_vec(&particle->trans.v, &dest_pos);
        particle->rot.v.y = caster_rot.y;
        particle->trans.v.y -= 0.5f;
        particle->offset.v.z = -35.0f;
        sound_seq = mem + 0x140000;
        effect_sound_seq_init(sound_seq, res, g_hit_sound_cmds);
        particle->attachment = sound_seq;
        delay = 83;
    } else {
        u8 *sound_seq;
        particle = &g_particles[0];
        particle_mgr_start(mgr, particle, JUMP_PARTICLE_HIT_FLYING, 0.015f, 80, 0, effect_apply_damage_all);
        effect_target_get_pos(0, &particle->trans.v, 4);
        delay = 80;
        particle->rot.v.y = caster_rot.y;
        particle->on_tick = jump_snap_target_y_cb;
        particle->trans.v.x = dest_pos.x;
        particle->trans.v.z = dest_pos.z;
        particle->offset.v.z = -35.0f;
        sound_seq = mem + 0x140000;
        effect_sound_seq_init(sound_seq, res, g_hit_sound_cmds);
        particle->attachment = sound_seq;

        particle = &g_particles[2];
        particle_mgr_start(mgr, particle, JUMP_PARTICLE_GROUND_HIT, 0.015f, 83, 0, 0);
        effect_target_get_pos(-1, &particle->trans.v, 3);
        particle->rot.v.y = caster_rot.y;
        copy_vec(&particle->trans.v, &dest_pos);
        particle->trans.v.y -= 0.5f;
        particle->offset.v.z = -32.0f;
    }

    {
        struct Oef2Hdr *res2 = &g_effect_oef2_data;
        effect_screen_shake_start(&g_screen_shake, 20);
        g_screen_shake.curve[0][0] = 1.0f;
        g_screen_shake.curve[0][1] = 0.5f;
        g_screen_shake.curve[1][0] = 3.0f;
        g_screen_shake.curve[1][1] = 1.0f;
        g_screen_shake.curve[0][2] = 0.0f;
        g_screen_shake.curve[1][2] = 0.0f;
        g_screen_shake.flags |= 3;
        g_screen_shake.delay = 83;

        g_hit_flash.delay = delay;
        g_hit_flash.start[2] = 128;
        g_hit_flash.start[1] = 128;
        g_hit_flash.start[0] = 128;
        g_hit_flash.start[3] = 128;
        g_hit_flash.end[3] = 0;
        g_hit_flash.end[2] = 0;
        g_hit_flash.end[1] = 0;
        g_hit_flash.end[0] = 0;
        g_hit_flash.blend = 72;
        g_hit_flash.fix = 0;
        effect_color_flash_start(&g_hit_flash, 20);

        effect_sound_follower_start(&g_caster_sound_follower, res2, g_caster_sound_cmds, 1);
        g_caster_sound_follower.target = -1;
        g_weapon_afterimage_id = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
        g_afterimage_frames_left = 83;
        if (effect_target_is_party(-1) == 1) {
            effect_vibrate_stream_play(res2, 0, 0);
        }
    }
    effect_motion_seq_init(-1, &g_caster_motion_seq, g_caster_motion_cmds);
    task = effect_task_alloc(jump_main_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}

void jump_main_task(P8Task *task)
{
    P8Point btl_pos;
    int motion_done;

    /* The way back. */
    if (g_return_delay_frames_left > 0) {
        if (--g_return_delay_frames_left == 0) {
            effect_target_get_btl_pos(-1, &btl_pos.x);
            effect_chr_path_start(&g_caster_paths[1], -1, &btl_pos, 0.1f, 1.2f, 1.0f, 19);
            g_caster_paths[1].motion.done = 1;
        }
    }
    if (g_afterimage_frames_left > 0) {
        if (--g_afterimage_frames_left == 0) {
            op_et_weapon_afterimage_fade(g_weapon_afterimage_id);
        }
    }
    motion_done = effect_motion_seq_update(&g_caster_motion_seq);
    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && motion_done == 1 && g_afterimage_frames_left == 0 && (g_caster_paths[1].flags & P8_PATH_COMPLETE)) {
        effect_motion_seq_end(&g_caster_motion_seq, 0);
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}

/* Puts the blast at the height of the target when it starts, once. */
void jump_snap_target_y_cb(P8PObj *obj)
{
    P8Point target_pos;
    effect_target_get_pos(0, &target_pos, 4);
    obj->trans.v.y = target_pos.y;
    obj->on_tick = 0;
}
