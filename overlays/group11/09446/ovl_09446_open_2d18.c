/* Effect 09446 (NulAll, Mega NulAll, Hyper NulAll, Ultra NulAll, Tetra Elemental): scene task that treats the targets
 * one after the other. It dims the light of the battle map to half, then starts a particle and a sound at each target
 * and sets the damage result of that target shortly after. When the last target is done, the light comes back and the
 * task ends. */
#define SHARED_FN nul_all_scene_task
#define BURST_INTERVAL 25
#define BURST_SCALE 0.17f
#define BURST_PART 0
#define BURST_DAMAGE
#include "target_burst_scene.inc.c"
