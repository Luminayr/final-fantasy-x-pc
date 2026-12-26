#ifndef FFX_09431_TOTAL_ANNIHILATION_STEPS_H
#define FFX_09431_TOTAL_ANNIHILATION_STEPS_H

/* The steps of the larger tasks of Total Annihilation. The lasers wait for steps of their lightning arc. Some steps
 * lead to the next number with `state++`, most set the number of the next one. Bolts, missiles, trails, lasers, arcs and
 * bursts count in hexadecimal and mark their end with a bit; scene, caster, salvos and damage count in decimal. */

enum { ANNIHILATION_EFFECT_FINISHED = 0x2000 };  /* tested as a bit of the state */
enum { ANNIHILATION_TASK_FINISHED = 20000 };

enum AnnihilationSceneStep {
    ANNIHILATION_SCENE_SETUP = 0,
    ANNIHILATION_SCENE_START_BOLTS = 10,
    ANNIHILATION_SCENE_BOLTS_FLY = 11,
    ANNIHILATION_SCENE_START_MISSILES = 30,
    ANNIHILATION_SCENE_START_LASERS = 20,
    ANNIHILATION_SCENE_BRIGHTEN = 21,
    ANNIHILATION_SCENE_END = 10000          /* when the caster has finished */
};

/* The caster. The steps are named after the motion that they play or wait for. */
enum AnnihilationCasterStep {
    ANNIHILATION_CASTER_PLAY_186 = 0,
    ANNIHILATION_CASTER_PLAY_187 = 1,
    ANNIHILATION_CASTER_HOLDS_187 = 2,
    ANNIHILATION_CASTER_PLAY_188 = 10,
    ANNIHILATION_CASTER_WAIT_188 = 11,
    ANNIHILATION_CASTER_PLAY_190 = 20,
    ANNIHILATION_CASTER_WAIT_190 = 21
};

enum AnnihilationMissileStep {
    ANNIHILATION_MISSILE_START = 0,
    ANNIHILATION_MISSILE_TURNS = 1,
    ANNIHILATION_MISSILE_RISE = 0x10,
    ANNIHILATION_MISSILE_RISES = 0x11,
    ANNIHILATION_MISSILE_AIM = 0x20,        /* takes the position of the target and starts the trail */
    ANNIHILATION_MISSILE_HOMES = 0x21,
    ANNIHILATION_MISSILE_EXPLODE = 0x50,
    ANNIHILATION_MISSILE_EXPLODES = 0x51,
    ANNIHILATION_MISSILE_END = 0x1000
};

enum AnnihilationLaserStep {
    ANNIHILATION_LASER_WAIT_ARC = 0,        /* until the arc has reached the ground point */
    ANNIHILATION_LASER_WAIT = 0x10,
    ANNIHILATION_LASER_START_EMITTER = 0x11,
    ANNIHILATION_LASER_SWEEP = 0x40,
    ANNIHILATION_LASER_FADE_PARTICLE = 0x41, /* as soon as the arc fades */
    ANNIHILATION_LASER_STOP_EMITTER = 0x42,
    ANNIHILATION_LASER_ADD_SPRITES = 0x43,
    ANNIHILATION_LASER_WAIT_END = 0x44,
    ANNIHILATION_LASER_END = 0x1000
};

/* The lightning arc of a laser. */
enum AnnihilationArcStep {
    ANNIHILATION_ARC_START = 0,
    ANNIHILATION_ARC_RUNS = 0x10,
    ANNIHILATION_ARC_ARRIVED = 0x50,
    ANNIHILATION_ARC_HOLDS = 0x51,
    ANNIHILATION_ARC_FADE = 0x80,
    ANNIHILATION_ARC_FADES = 0x81,
    ANNIHILATION_ARC_END = 0x1000
};

/* The bolt volley and the missile barrage, which start one shot after the other. */
enum AnnihilationSalvoStep {
    ANNIHILATION_SALVO_WAIT = 0,
    ANNIHILATION_SALVO_BEGIN = 10,
    ANNIHILATION_SALVO_FIRES = 11,
    ANNIHILATION_SALVO_END = 10000          /* waits until all shots have finished */
};

enum AnnihilationBoltStep {
    ANNIHILATION_BOLT_START = 0,
    ANNIHILATION_BOLT_FLIES = 0x10,
    ANNIHILATION_BOLT_HITS = 0x1000         /* until both particles have ended */
};

/* The trail of a missile. */
enum AnnihilationTrailStep {
    ANNIHILATION_TRAIL_START = 0,
    ANNIHILATION_TRAIL_RUNS = 1,
    ANNIHILATION_TRAIL_END = 0x1000         /* set by the missile */
};

/* The three bursts of the two lasers. */
enum AnnihilationBurstsStep {
    ANNIHILATION_BURSTS_WAIT_LASERS = 0,
    ANNIHILATION_BURSTS_BEGIN = 0x10,
    ANNIHILATION_BURSTS_START = 0x11,
    ANNIHILATION_BURSTS_DAMAGE = 0x12,
    ANNIHILATION_BURSTS_END = 0x1000        /* waits until both lasers have finished */
};

/* The damage that is dealt while the missiles fly. */
enum AnnihilationDamageStep {
    ANNIHILATION_DAMAGE_SET_DELAY = 0,
    ANNIHILATION_DAMAGE_WAITS = 1,
    ANNIHILATION_DAMAGE_BEGIN = 10,
    ANNIHILATION_DAMAGE_DEALS = 11,
    ANNIHILATION_DAMAGE_END = 10000
};

#endif
