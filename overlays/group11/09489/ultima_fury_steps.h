#ifndef OVL_09489_ULTIMA_FURY_STEPS_H
#define OVL_09489_ULTIMA_FURY_STEPS_H

/* The steps of Ultima Fury. The scene task starts a blast in a free slot; the blast frees its slot itself. Most steps
 * lead to the next number with `state++`. */

/* The scene, in the order in which it runs. */
enum UltimaFurySceneStep {
    FURY_SCENE_START = 0,
    FURY_SCENE_START_PARTICLE = 70,
    FURY_SCENE_DARKEN = 71,             /* the bystanders become transparent */
    FURY_SCENE_HIDE_BYSTANDERS = 72,
    FURY_SCENE_CENTER_PARTICLE = 80,    /* at the centre of the targets, with its sound */
    FURY_SCENE_WAIT_BLASTS = 81,
    FURY_SCENE_COUNT_BLASTS = 10,       /* one for each hit; frees the slots */
    FURY_SCENE_BLASTS = 11,             /* starts one at a time */
    FURY_SCENE_BLASTS_DONE = 60,
    FURY_SCENE_WAIT_MOTION = 61,        /* of the caster */
    FURY_SCENE_SHOW_BYSTANDERS = 62,
    FURY_SCENE_BRIGHTEN = 63,
    FURY_SCENE_END = 10000
};

/* One blast. */
enum UltimaFuryBlastStep {
    FURY_BLAST_WAIT_DAMAGE = 0,         /* 90 frames, then damages all targets */
    FURY_BLAST_WAIT_PARTICLE = 1,
    FURY_BLAST_FREE = 255               /* the slot is free */
};

/* The particles and sounds in the file of the effect, named after the step that starts them. */
enum UltimaFuryParticle {
    FURY_PARTICLE_BLAST = 0,
    FURY_PARTICLE_CENTER = 1,
    FURY_PARTICLE_START = 2
};

enum UltimaFurySound {
    FURY_SOUND_START = 0,
    FURY_SOUND_CENTER = 1,
    FURY_SOUND_BLAST = 2
};

#endif
