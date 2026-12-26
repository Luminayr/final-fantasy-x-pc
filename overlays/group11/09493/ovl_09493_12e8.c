#include "common.h"
#include "externs.h"
#include "scene.h"

extern P8SeqCmd g_charge_orb_sound_cmds[];
extern void energy_rain_track_sword_tip(P8PObj *);

void energy_rain_charge_orb_start(void)
{
    EnergyRainWork *work = g_scene_work;
    P8PObj *orb = &work->particles[4];

    particle_mgr_start(&g_particle_mgr, orb, ENERGY_RAIN_PARTICLE_CHARGE_ORB, 0.09f, 0, 0, 0);
    orb->rot.f[1] = work->yaw;
    orb->on_tick = energy_rain_track_sword_tip;
    effect_sound_seq_init(&work->sounds[1], &g_effect_oef2_data, g_charge_orb_sound_cmds);
    orb->attachment = &work->sounds[1];
    effect_screen_fade_gray_start(&work->fades[0], 1.0f, 0.5f, 50, 0);
}
