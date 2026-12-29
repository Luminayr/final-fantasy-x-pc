#include "shared/battle/effect_types.h"
#include "shared/battle/effect_api.h"

/* Forwarder (family F9, TU rank 973, file09206). */


void effect_camera_update_all_cb(P8Task *task)
{
    /* 09428, 09465 and 09579 have a function here that uses the task */
    ((void (*)(P8Task *))effect_camera_update_all)(task);
}
