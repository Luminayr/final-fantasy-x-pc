#ifndef FFX_09490_SCENE_H
#define FFX_09490_SCENE_H

#include "effect_script.h"
#include "trail_flight.h"
#include "animated_particle_slot.h"
#include "vu0_overlay.h"
#include "p8_api.h"

typedef TrailScene ReelsScene;

extern ReelsScene *g_scene;
extern P8PppMgr g_particle_mgr;

struct Chr;
struct MdcHdr;
extern struct MdcHdr *g_weapon_mdc;

void reels_elem_spawn_fire_particles(float *);
void reels_elem_spawn_ice_particles(float *);
void reels_elem_spawn_water_particles(float *);
void reels_elem_spawn_particles(int mode, float *position);
void reels_elem_fire_trail_init(SeededTrail *);
void reels_elem_hit_start(TrailFlight *, float *, int);
void reels_elem_ball_aura_start(TrailFlight *, int);
void reels_status_ball_aura_start(TrailFlight *, int);

void blitz_weapon_build_mdc(void);
void effect_caster_weapon_show(void);
void seeded_trail_init(SeededTrail *, ShapeAnimation *);
void seeded_trail_draw_zbias_gated(SeededTrail *, EffectVec *basis, float *position);
void blitz_weapon_draw_mdc(float *angles, float *position, int alpha);

extern AnimatedParticleSlot *g_animated_particle_pool;
void effect_color_flash_task_gated(P8Task *);
void animated_particle_pool_update_gated(P8Task *);

/* The particles that the reels start by number (names by role). The others come from
 * tables by element, status or weapon. The effects 09490, 09609 and 09688 number their particles
 * differently: the same name can have another number there. */
enum ReelsParticle {
    REELS_AUROCHS_THROW_FLASH = 2,
    REELS_AUROCHS_BALL_TRAIL = 3,
    REELS_AUROCHS_HIT = 4,
    REELS_AUROCHS_AURA = 6,
    REELS_ICE_CHARGE = 11,          /* in addition, for ice (element 2) */
    REELS_ATTACK_AURA = 16,
    REELS_STATUS_AURA = 17,
    REELS_AUROCHS_GROUND = 17,      /* the same particle */
    REELS_AUROCHS_HIT_DAMAGE = 26,  /* of the one ball that deals the damage */
    REELS_AUROCHS_BALL = 34         /* at the ball in the hand */
};

/* Sprites in the particle file, named after their pictures; the numbers differ between the three effects, too. */
enum ReelsSprite {
    REELS_SPRITE_ICE_MIST = 0,       /* a white cloud, drawn faint */
    REELS_SPRITE_FIRE_TRAIL = 9      /* a flame */
};

#endif
