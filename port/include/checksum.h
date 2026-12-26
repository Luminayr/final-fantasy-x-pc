#ifndef FFX_CHECKSUM_H
#define FFX_CHECKSUM_H

#include "common.h"
#include <string.h>

/* Diagnostic checksum for replay comparisons. Independent lanes let the
 * compiler vectorize the scan of the entire EE image. */
static inline u32 ffxChecksum(const void *data, unsigned size)
{
    const u8 *p = data;
    u32 lane[8] = {0}, words[8], sum = size;

    while (size >= sizeof(words)) {
        memcpy(words, p, sizeof(words));
        for (int i = 0; i < 8; i++)
            lane[i] = (lane[i] ^ words[i]) * 16777619u;
        p += sizeof(words);
        size -= sizeof(words);
    }
    for (int i = 0; i < 8; i++)
        sum = (sum ^ lane[i]) * 16777619u;
    while (size--)
        sum = (sum ^ *p++) * 16777619u;
    return sum;
}

#endif
