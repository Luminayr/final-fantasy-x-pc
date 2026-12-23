#include "common.h"

extern void *D_01B006A8;
extern void Ch_Dispose(void *);
extern void ChN_DisposeSystemMGRP(int, int);

int reaper_chr_dispose(void)
{
    Ch_Dispose(D_01B006A8);
    ChN_DisposeSystemMGRP(0x3015, 1);
    return 1;
}
