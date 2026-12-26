/* Effect 09747 (Extract Ability): the whole scene. One particle part runs at the first target, whose colours get
 * paler and brighter for 45 frames; the effect ends with the particle. Unlike in Extract Power (09744) and Mana
 * (09745), the particle does not wait for the motion signal of the caster. The sound and the result of the command
 * come only if that signal is there when the scene starts. Extract Speed (09746) differs only in the particle part. */
#define EXTRACT_INIT extract_ability_init
#define EXTRACT_UPDATE extract_effect_update
#define EXTRACT_DRAW extract_effect_draw
#define EXTRACT_PART 0
#include "../../extract_effect.inc.c"
