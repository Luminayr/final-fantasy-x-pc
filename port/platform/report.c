/* What the game is doing, for the log and the smoke test. */
#include "platform.h"

void ffxReport(void)
{
    ffxLog("frames %u, vertical blanks %u", ffxFrameCount, ffxVsyncCount);
    ffxKernelDump();
}
