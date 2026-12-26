/* Effect 09744 (Extract Power): the whole scene. When the motion of the caster gives its signal, it plays a sound,
 * applies the result of the command, runs one particle part at the first target and makes the colours of the target
 * paler and brighter for 45 frames. The effect ends with the particle. Extract Mana (09745) has another particle part
 * and starts the sound after the result of the command; in Extract Speed (09746) and Ability (09747) the particle does
 * not wait for the signal. */
#define EXTRACT_INIT extract_power_init
#define EXTRACT_UPDATE extract_power_update
#define EXTRACT_DRAW extract_power_draw
#define EXTRACT_PART 3
#define EXTRACT_SOUND_FIRST
#define EXTRACT_DRAW_WAITS
#include "../../extract_effect.inc.c"
