/* Overlay 09434: Spiral Cut, the leap to the target, the impact and the afterimage of the sword. */
#include "scene.h"

#include "ovl_resident.h"
#include "externs.h"
extern P8SeqCmd g_impact_success_sound_cmds[];
extern P8SeqCmd g_impact_miss_sound_cmds[];
extern void effect_apply_damage_all(P8PObj *obj);

extern void *effect_target_get_handle(int);
extern void effect_target_get_bone_pos(int, int, void *, void *);
extern void effect_target_get_bone_mtx_unscaled(int, int, void *);
extern float effect_target_get_width(int);
extern void vec3_add_rotated_offset(void *, void *, void *);
extern void *particle_mgr_start(void *, void *, int, float, int, int, void *);
extern int effect_target_set_gravity(int, int);
extern float vec3_distance_xz(void *, void *);
extern void effect_screen_fade_gray_start(void *, float, float, int, int);
extern float curve_blend_5pt(float, float, float, float, float, float);
extern float bezier_eval_quad(float, float, float, float);
extern void effect_target_set_pos(int, void *);
extern void effect_sound_seq_init(void *, void *, void *);
extern void effect_color_flash_start(void *, int);

void spiral_cut_afterimage_start(void)
{
    SpiralCutScene *scene = g_scene_work;

    scene->afterimageId = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}

void spiral_cut_align_bone3_once(P8PObj *obj)
{
    float turn[16];

    effect_target_get_bone_pos(-1, 3, 0, obj->trans.f);
    effect_target_get_bone_mtx_unscaled(-1, 3, obj->basis.matrix);
    sceVu0UnitMatrix(turn);
    sceVu0RotMatrixZ(turn, turn, 1.5707964f);
    sceVu0MulMatrix(obj->basis.matrix, obj->basis.matrix, turn);
    obj->on_tick = 0;
}

void spiral_cut_leap_start(void)
{
    float caster_pos[4];
    float rot[4];
    float offset[4];
    SpiralCutScene *scene = g_scene_work;
    int i;
    float distance;

    effect_target_get_pos(0, scene->target, 3);
    rot[0] = 0.0f;
    rot[1] = effect_target_get_yaw(-1);
    rot[2] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = effect_target_get_width(0) + 10.0f;
    vec3_add_rotated_offset(rot, scene->target, offset);

    scene->leapFramesLeft = 50;
    {
        P8PObj *part = &scene->parts[5];
        int delay = 28;
        for (i = 0; i < 4; i++, part++, delay += 2) {
            float speed = (op_random(0.2f) + 1.0f) * 0.075f;
            particle_mgr_start(&g_particle_mgr, part, 2, speed, delay, 0, 0);
            part->on_tick = spiral_cut_align_bone3_once;
            part->mode = 2;
        }
    }

    scene->savedGravity = effect_target_set_gravity(-1, 0);
    effect_target_get_pos(-1, caster_pos, 3);
    distance = vec3_distance_xz(caster_pos, scene->target);
    if (distance > 100.0f) {
        if (distance < 200.0f) {
            float t = (distance - 100.0f) / 100.0f;
            scene->jumpHeight = (1.0f - t) * 0.0f + t * 30.0f;
        } else {
            scene->jumpHeight = 30.0f;
        }
    } else {
        scene->jumpHeight = 0.0f;
    }

    effect_screen_fade_gray_start(&scene->leapFade, 1.0f, 0.5f, 20, 0);
}

void spiral_cut_leap_update(void)
{
    float pos[4];
    SpiralCutScene *scene = g_scene_work;
    float t;
    int i;

    if (scene->leapFramesLeft > 0) {
        scene->leapFramesLeft--;
    }
    t = (float)scene->leapFramesLeft / 50.0f;
    for (i = 0; i < 3; i++) {
        float way = scene->target[i] - scene->origin[i];
        pos[i] = scene->origin[i] + curve_blend_5pt(way, way * 0.9f, way * 0.65f, way * 0.3, 0.0f, t);
    }
    pos[1] = scene->origin[1];
    if (scene->leapFramesLeft < 23) {
        pos[1] += bezier_eval_quad(0.0f, scene->jumpHeight, 0.0f, (float)scene->leapFramesLeft / 23.0f);
    }
    effect_target_set_pos(-1, pos);
}

void spiral_cut_impact_start(void)
{
    SpiralCutScene *scene = g_scene_work;
    int part;
    void *soundCmds;
    P8PObj *obj;
    ColorTrack *flash;

    if (scene->success != 0) {
        part = 0;
        soundCmds = g_impact_success_sound_cmds;
    } else {
        part = 4;
        soundCmds = g_impact_miss_sound_cmds;
    }
    obj = &scene->parts[part];
    particle_mgr_start(&g_particle_mgr, obj, part, 0.15f, 0, 2, effect_apply_damage_all);
    effect_target_get_pos(0, obj->trans.f, 6);
    obj->rot.v.y = scene->yaw;
    if (MsGetBattleScene() == 0x018B0046) {
        obj->trans.f[1] = scene->origin[1] - 0.5f;
    } else {
        obj->trans.f[1] -= 0.5f;
    }
    effect_sound_seq_init(&scene->impactSound, &g_effect_oef2_data, soundCmds);
    obj->attachment = &scene->impactSound;

    flash = &scene->impactFlash;
    flash->start[0] = flash->start[1] = flash->start[2] = flash->start[3] = 0x80;
    flash->end[2] = flash->end[1] = flash->end[0] = 0x80;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 20);
    effect_target_set_gravity(-1, scene->savedGravity);
    effect_screen_fade_gray_start(&scene->impactFade, 0.5f, 1.0f, 30, 35);
}

void spiral_cut_afterimage_fade(void)
{
    SpiralCutScene *scene = g_scene_work;

    op_et_weapon_afterimage_fade(scene->afterimageId);
    scene->afterimageId = -1;
}
