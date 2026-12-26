/* Effect 09445 (Eccentrick): scene task that treats the targets one after the other. It dims the light of the battle
 * map to half and starts a particle and a sound at each target, with a short wait between two targets. When the last
 * one is started, it waits, brings the light back and ends. It does not set the damage result itself. Also used by
 * 09449 (Quartet of 9, Trio of 9999). */
#define SHARED_FN eccentrick_scene_task
#define BURST_INTERVAL 15
#define BURST_SCALE 0.3f
#define BURST_PART 0
#include "target_burst_scene.inc.c"
