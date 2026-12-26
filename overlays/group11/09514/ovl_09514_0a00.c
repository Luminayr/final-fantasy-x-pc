/* Effect 09514 (Negation): init of the scene. One particle follows bone 153 of the caster from the start. A second
 * one, turned by 90 degrees, starts after 70 frames, 400 units away on the line along which the caster faces and 200
 * to the side, and 130 frames later the result is applied to all targets. The caster plays no motion, and the effect
 * ends when both particles are done. The layout is that of Gravija (09513); 09598 and 09634 are other effects with
 * the name Negation. */
#define SCENE_INIT boss_negation_scene_init
#define BLAST_OFFSET_Z 200.0f
#include "../../boss_negation_scene.inc.c"
