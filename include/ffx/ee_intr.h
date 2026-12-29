#ifndef FFX_EE_INTR_H
#define FFX_EE_INTR_H

#include "common.h"

#ifdef FFX_TARGET_JP
/* The original Japanese SDK waits for the EE Status.EIE bit to clear
 * before entering the critical section. Later SDKs call the kernel. */
static inline void jp_disable_interrupts(void)
{
    DI();
    SYNC_P();
}

#define SDK_DISABLE_INTERRUPTS() jp_disable_interrupts()
#define SDK_ENABLE_INTERRUPTS() EI()
#else
#define SDK_DISABLE_INTERRUPTS() DIntr()
#define SDK_ENABLE_INTERRUPTS() EIntr()
#endif

#endif
