/* Effect 09734 (Candle of Life): one frame of the particle under the Reaper (ovl_09734_1aa0.c). Returns 0 when it has
 * ended. */
#include "looping_particle.h"
#include "timed_effect.h"


int particle_step_pobject_alive(Slot80 *part)
{
    return RunPart(part);
}
