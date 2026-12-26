/* Effect 09745 (Extract Mana): the whole scene. When the motion of the caster gives its signal, it applies the
 * result of the command, plays a sound, runs one particle part at the first target and makes the colours of the target
 * paler and brighter for 45 frames. The effect ends with the particle. Extract Power (09744) has another particle part
 * and starts the sound before the result of the command; in Extract Speed (09746) and Ability (09747) the particle does
 * not wait for the signal. */
#define EXTRACT_INIT extract_mana_init
#define EXTRACT_UPDATE extract_effect_update
#define EXTRACT_DRAW extract_effect_draw
#define EXTRACT_PART 2
#define EXTRACT_DRAW_WAITS
#include "../../extract_effect.inc.c"
