/* A low address may name a Windows fiber's stack or an EE object. The stored
 * word must still be unambiguous after switching to a different fiber. */
#include "platform.h"
#include "host.h"

_Alignas(16) unsigned char ffxImage[FFX_IMAGE_SIZE];
static int current = 1;

int hostOnStack(const void *p)
{
    return current && (uptr)p - 0x01230000 < 0x10000;
}

int ffxFindEeAddress(const void *p, u32 *word)
{
    /* The fallback for a small number in ee_data.c. */
    *word = (u32)(uptr)p;
    return (uptr)p >> 32 == 0;
}

void *ffxHostAddress(u32 address)
{
    return ffxImage + address;
}

void ffxFatal(const char *format, ...)
{
    __builtin_trap();
}

int main(void)
{
    const EePtr address = 0x01234560;
    void *stack = (void *)(uptr)address;
    void *arg = stack;
    EePtr word = EE_PUT(stack);

    EE_ARGUMENT(arg);
    if (arg != stack || word == address || EE_GET(void *, word) != stack)
        return 1;
    current = 0;
    EE_ARGUMENT(arg);
    if (arg != ffxImage + address || EE_PUT(arg) != address || EE_PUT(stack) != address)
        return 2;
    if (EE_GET(void *, word) != stack || EE_GET(void *, word + 16) != (void *)(uptr)(address + 16))
        return 3;
    return 0;
}
