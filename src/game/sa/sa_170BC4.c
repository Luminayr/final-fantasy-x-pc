/* tu_120 0x170bc4-0x171530: high; unk_170BC4 (config/tu_map.tsv) */
/* Low-level code, mostly in assembly, for the movie player and the task switcher. The movie functions work on one
 * macroblock: add the motion prediction, pack the result to 8 bits, clear it, or fill it with black; movie_str.c
 * calls them. Two C functions without a caller interleave the rows of two picture fields. The task functions create,
 * run and suspend the tasks of sa_task.c. Other compilers use the C versions in sa_movie_c.h and sa_task_c.h. */
#include "common.h"
#include "vu0.h"
#include "ffx/atel_movie.h"
#include "ffx/tex_anim.h"

#include "sa_movie_c.h"

#include "sa_task_c.h"

void task_slot_free(void *task)
{
    MMI_SQ_ZERO(0xB0, task);
}

