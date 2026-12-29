/* Two PAL reads extend past a heap allocation: the last character name
 * and the trailing data of some wave banks. Keep the requested byte count,
 * but read the original 16-byte header instead of two native pointers. */
#include "platform.h"
#include "ee_ptr.h"
#include "game_libc.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/host_hooks.h"
#include "game_libc_end.h"
#include <string.h>

void ffxCopyHeapBytes(void *dst, const void *src, unsigned size)
{
    const SgMemHeap *heap = &g_SgMemHeaps[0];
    const MemBlk *block = heap->first;
    uptr at = (uptr)src;

    if (sizeof(void *) > 4 && block && at >= (uptr)block && at < (uptr)heap->last) {
        while (block->end && (uptr)block->end <= at)
            block = block->end;
        while (block->end && (uptr)block->end - at < size) {
            const MemBlk *next = block->end;
            unsigned prefix = (uptr)next - at;
            u32 header[4] = { EE_PUT(next->end), EE_PUT(next->next) };

            memcpy(header + 2, (const u8 *)next + 2 * sizeof(MemBlk *), 8);
            memcpy(dst, src, prefix);
            dst = (u8 *)dst + prefix;
            size -= prefix;
            if (size <= sizeof(header)) {
                memcpy(dst, header, size);
                return;
            }
            memcpy(dst, header, sizeof(header));
            dst = (u8 *)dst + sizeof(header);
            size -= sizeof(header);
            block = next;
            src = block + 1;
            at = (uptr)src;
        }
    }
    memcpy(dst, src, size);
}
