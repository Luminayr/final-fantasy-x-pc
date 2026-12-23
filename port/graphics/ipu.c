/* The image processing unit. */
#include "gs.h"
#include "../platform/platform.h"
#include <string.h>

void ipuReset(void)
{
}

u32 ipuCommand(u32 command, u32 *control)
{
    enum { START_CODE = 0x8000, VDEC = 3, END_OF_SLICE = 4 };

    FFX_STUB("IPU command", "every picture of a movie ends at once");
    *control |= START_CODE;
    return command >> 28 == VDEC ? END_OF_SLICE : 0;
}

void ipuInput(const FfxDma *transfer)
{
    (void)transfer;
}

void ipuOutput(void *data, u32 quadwords)
{
    (void)data, (void)quadwords;
}
