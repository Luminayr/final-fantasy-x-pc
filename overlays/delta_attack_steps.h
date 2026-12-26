#ifndef FFX_DELTA_ATTACK_STEPS_H
#define FFX_DELTA_ATTACK_STEPS_H

/* The steps of Delta Attack (g_scene_state) in 09559, 09711 and their short versions 09655 and 09712, which go from the
 * opening straight to the burst. Update and drawing use the same numbers; the drawing is one frame behind. The three
 * attackers are g_caster_actors. */
enum DeltaAttackStep {
    DELTA_STEP_OPENING = 0,
    DELTA_STEP_OPENING_WAIT = 1,            /* until the first particle on the ground is nearly over */
    DELTA_STEP_GATHER = 3,                  /* attackers around the targets, which get smaller */
    DELTA_STEP_CLIMB = 6,
    DELTA_STEP_ASCENT = 8,
    DELTA_STEP_PROJECTILE = 9,              /* thrown by the second attacker */
    DELTA_STEP_PARTY_RAYS = 13,
    DELTA_STEP_BEAM_TRIANGLE = 16,          /* joins the three attackers */
    DELTA_STEP_BURST = 21,                  /* over the targets */
    DELTA_STEP_SPARKS = 23,                 /* targets back at their places; damage */
    DELTA_STEP_FINALE = 24,                 /* last motions of the attackers */
    DELTA_STEP_END = 100
};

#endif
