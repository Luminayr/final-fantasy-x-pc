/* Pointers that structures keep as 32-bit words, port/include/ee_ptr.h: the cases that the inline functions there leave. */
#include "platform.h"
#include "host.h"
#include "ee_tables.h"
#include "overlay_functions.h"

FfxFunction ffxOverlayFunctions[FFX_OVERLAY_FUNCTIONS];
u32 ffxOverlayFunctionCount;
unsigned short ffxOverlayFunctionAt[FFX_OVERLAY_SPACE / 4];

/* Host memory that an overlay knows by address although the PS2 has no address for it: the stack, above all. A piece of 16 MB
 * gets a place above 0x40000000. */
enum { WINDOW_BITS = 24, WINDOWS = 32 };
#define WINDOW_START 0x40000000u
static uptr s_Windows[WINDOWS];
static u32 s_WindowCount;

/* The pointer for a word that is no plain address in the heaps or the overlay's data */
void *ffxOverlayPointer(EePtr word)
{
    u32 window = (word - WINDOW_START) >> WINDOW_BITS;

    if (word < 0x100000) {
        return (void *)(uptr)word;
    }
    if (word >= (u32)-0x10000) {
        return (void *)(sptr)(s32)word;      /* -1 as a mark */
    }
    if (word - FFX_OVERLAY_START < FFX_OVERLAY_SPACE) {
        u32 i = word & 3 ? 0 : ffxOverlayFunctionAt[(word - FFX_OVERLAY_START) >> 2];

        return i ? (void *)(uptr)ffxOverlayFunctions[i].host : ffxImage + word;
    }
    if (window < s_WindowCount) {
        return (void *)(s_Windows[window] + (word & ((1u << WINDOW_BITS) - 1)));
    }
    return ffxHostAddress(word);
}

#ifdef _WIN32
/* EE_ARGUMENT also sees native pointers. A low address on the current stack is
 * already a pointer. Ordinary EE_GET must still resolve game addresses there. */
void *ffxArgumentPointer(EePtr word)
{
    void *p = (void *)(uptr)word;

    return hostOnStack(p) ? p : ffxGetPointer(word);
}
#endif

/* The word for a pointer that does not lead into the PS2 memory */
EePtr ffxOverlayWord(const void *pointer)
{
    uptr p = (uptr)pointer, start = p >> WINDOW_BITS << WINDOW_BITS;
    u32 i, word;

    if (p >= (uptr)-0x10000) {
        return (EePtr)p;
    }
    if (p >> 32 == 0) {
#ifdef _WIN32
        /* Give low stack pointers the same window as a high stack, even if a
         * different fiber will read the word. Other small numbers are EE words. */
        if (!hostOnStack(pointer))
#endif
            return (EePtr)p;
    } else if (ffxFindEeAddress(pointer, &word)) {
        return word;
    }
    for (i = 0; i < s_WindowCount && s_Windows[i] != start; i++) {
    }
    if (i == s_WindowCount) {
        if (i == WINDOWS) {
            ffxFatal("an effect overlay uses too many pieces of host memory (%p)", pointer);
        }
        s_Windows[s_WindowCount++] = start;
    }
    return WINDOW_START + (i << WINDOW_BITS) + (u32)(p - start);
}
