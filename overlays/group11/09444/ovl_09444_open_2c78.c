/* Effect 09444 (Hot Spurs): scene task that treats the targets one after the other. It dims the light of the battle
 * map to half and starts a particle and a sound at each target, with a short wait between two targets. When the last
 * one is started, it waits, brings the light back and ends. Unlike 09443 and 09446 it does not set the damage result
 * itself. */
#define SHARED_FN hot_spurs_scene_task
#define BURST_INTERVAL 15
#define BURST_SCALE 0.25f
#define BURST_PART 0
#include "target_burst_scene.inc.c"
