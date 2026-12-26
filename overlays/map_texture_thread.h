#ifndef FFX_MAP_TEXTURE_THREAD_H
#define FFX_MAP_TEXTURE_THREAD_H

#include "ffx/op_trail.h"

/* The map command reads a TEX0 value from four halfwords at the start
 * of the command result, before building the rest of the draw request. */
typedef union {
    ScriptThread thread;
    u16 half[4];
    u64 tex0;
} MapTextureThread;


#endif
