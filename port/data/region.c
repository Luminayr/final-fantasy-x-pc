/* Multi-region descriptors, SHA-256 verification, SYSTEM.CNF detection, and address mapping. */
#include "region.h"
#include <ctype.h>
#include <string.h>

const FfxRegion ffxRegions[FFX_REGION_COUNT] = {
    {
        .id = FFX_REGION_PAL,
        .key = "pal",
        .title = "Europe / Australia",
        .elf = "SCES_504.90",
        .bootPath = "cdrom0:\\SCES_504.90;1",
        .sha256 = {
            0xea, 0x9e, 0x50, 0x39, 0x40, 0x3d, 0x98, 0xae,
            0xf2, 0x1f, 0xb9, 0x15, 0x81, 0x96, 0xb8, 0x4e,
            0x39, 0xa2, 0x86, 0xb4, 0x54, 0x00, 0x69, 0x30,
            0x14, 0xf5, 0xe3, 0xbc, 0xef, 0xf9, 0x40, 0x89,
        },
        .vsyncHz = 50,
        .audioFramesPerVsync = 960,
        .fieldNs = 20000000,
        .isPal = 1,
        .fileBase = 0xFF000,
        .textEnd = 0x30049C,
        .dataStart = 0x300500,
        .dataEnd = 0x57CB0C,
        .bssEnd = 0x7953E8,
        .flags = 0,
        .layout = 0,
    },
    {
        .id = FFX_REGION_INTL,
        .key = "intl",
        .title = "International (Korea)",
        .elf = "SLPM_675.13",
        .bootPath = "cdrom0:\\SLPM_675.13;1",
        .sha256 = {
            0xaf, 0x5a, 0xb6, 0xf3, 0x9e, 0x84, 0x8b, 0x57,
            0x50, 0x00, 0xf1, 0xe9, 0xf1, 0x67, 0xde, 0xf9,
            0x3e, 0x23, 0xbf, 0x22, 0x2c, 0x7e, 0xf5, 0x04,
            0xdd, 0xd8, 0x87, 0x43, 0x26, 0xd2, 0x3f, 0x1c,
        },
        .vsyncHz = 60,
        .audioFramesPerVsync = 800,
        .fieldNs = 16666667,
        .isPal = 0,
        .fileBase = 0xFF000,
        .textEnd = 0x30235C,
        .dataStart = 0x302380,
        .dataEnd = 0x57E98C,
        .bssEnd = 0x797428,
        .flags = 0,
        .layout = &ffxRegionLayoutIntl,
    },
    {
        .id = FFX_REGION_JP_INTL,
        .key = "jp-intl",
        .title = "Japan International",
        .elf = "SLPS_250.88",
        .bootPath = "cdrom0:\\SLPS_250.88;1",
        .sha256 = {
            0x1d, 0xb6, 0x3a, 0x57, 0x5b, 0x09, 0x87, 0xd7,
            0xf3, 0x5f, 0xa7, 0x65, 0xa6, 0xcb, 0xbd, 0x7a,
            0xef, 0xb1, 0x15, 0xd9, 0x27, 0x1d, 0x1b, 0x54,
            0xff, 0x8b, 0xdd, 0x2a, 0x12, 0x0e, 0x1f, 0x92,
        },
        .vsyncHz = 60,
        .audioFramesPerVsync = 800,
        .fieldNs = 16666667,
        .isPal = 0,
        .fileBase = 0xFF000,
        .textEnd = 0x30015C,
        .dataStart = 0x300180,
        .dataEnd = 0x57C68C,
        .bssEnd = 0x794EE8,
        .flags = FFX_RFLAG_ATEL_FIXED_60 | FFX_RFLAG_RCFX_EARLY,
        .layout = &ffxRegionLayoutJpIntl,
    },
    {
        .id = FFX_REGION_USA,
        .key = "usa",
        .title = "USA / Canada",
        .elf = "SLUS_203.12",
        .bootPath = "cdrom0:\\SLUS_203.12;1",
        .sha256 = {
            0x0f, 0xb2, 0x55, 0x40, 0xf9, 0x18, 0xe2, 0xea,
            0x03, 0x51, 0xa9, 0x69, 0xb8, 0xa6, 0x26, 0x7e,
            0xb1, 0x0e, 0xd5, 0x05, 0x5b, 0x70, 0x57, 0xd3,
            0x0f, 0x3c, 0x84, 0x5d, 0xb8, 0x62, 0xeb, 0x68,
        },
        .vsyncHz = 60,
        .audioFramesPerVsync = 800,
        .fieldNs = 16666667,
        .isPal = 0,
        .fileBase = 0xFF000,
        .textEnd = 0x2FD55C,
        .dataStart = 0x2FD580,
        .dataEnd = 0x56090C,
        .bssEnd = 0x7790A8,
        .flags = FFX_RFLAG_NO_ASIA_MODE | FFX_RFLAG_ABM_FOUR_LINKS | FFX_RFLAG_BTL_US |
                 FFX_RFLAG_MSG_US | FFX_RFLAG_ATEL_FIXED_60 | FFX_RFLAG_RCFX_EARLY |
                 FFX_RFLAG_CAMERA_SMALL,
        .layout = &ffxRegionLayoutUsa,
    },
    {
        .id = FFX_REGION_JP,
        .key = "jp",
        .title = "Japan",
        .elf = "SLPS_250.50",
        .bootPath = "cdrom0:\\SLPS_250.50;1",
        .sha256 = {
            0x62, 0x22, 0x16, 0x08, 0x96, 0xe4, 0x09, 0x46,
            0xd5, 0x26, 0xaf, 0x5c, 0x33, 0x60, 0x82, 0x69,
            0x75, 0x8f, 0xe6, 0xf1, 0x34, 0xf8, 0xc3, 0x6f,
            0x99, 0xd2, 0xbd, 0x34, 0x58, 0x32, 0x7e, 0xb7,
        },
        .vsyncHz = 60,
        .audioFramesPerVsync = 800,
        .fieldNs = 16666667,
        .isPal = 0,
        .fileBase = 0xFF000,
        .textEnd = 0x2F3B1C,
        .dataStart = 0x2F3B80,
        .dataEnd = 0x54C98C,
        .bssEnd = 0x7572C0,
        .flags = FFX_RFLAG_SQS_JP_CMD_IDS | FFX_RFLAG_ABM_FOUR_LINKS | FFX_RFLAG_ABM_123_ICONS |
                 FFX_RFLAG_BTL_EARLY | FFX_RFLAG_MSG_EARLY | FFX_RFLAG_ATEL_SHORT_WIN |
                 FFX_RFLAG_ATEL_FIXED_60 | FFX_RFLAG_RCFX_EARLY | FFX_RFLAG_CAMERA_SMALL |
                 FFX_RFLAG_PAD_EARLY,
        .layout = &ffxRegionLayoutJp,
    },
};

const FfxRegion *ffxRegion = &ffxRegions[FFX_REGION_PAL];

/* ---- SHA-256 ---- */

static u32 rotr(u32 x, int n)
{
    return (x >> n) | (x << (32 - n));
}

static void sha256Block(u32 h[8], const u8 *p)
{
    static const u32 k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
    };
    u32 w[64], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((u32)p[i * 4] << 24) | ((u32)p[i * 4 + 1] << 16) | ((u32)p[i * 4 + 2] << 8) | p[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        u32 s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        u32 s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);

        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    for (i = 0; i < 64; i++) {
        u32 s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        u32 ch = (e & f) ^ (~e & g);
        u32 t1 = hh + s1 + ch + k[i] + w[i];
        u32 s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        u32 maj = (a & b) ^ (a & c) ^ (b & c);
        u32 t2 = s0 + maj;

        hh = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += hh;
}

void ffxSha256(const void *data, unsigned long long size, u8 out[32])
{
    u32 h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u,
    };
    const u8 *bytes = data;
    u8 tail[128] = { 0 };
    unsigned long long whole = size & ~63ull, bits = size * 8ull, i;
    u32 rest = (u32)(size - whole), end = rest < 56 ? 64 : 128;

    for (i = 0; i < whole; i += 64) {
        sha256Block(h, bytes + i);
    }
    memcpy(tail, bytes + whole, rest);
    tail[rest] = 0x80;
    for (i = 0; i < 8; i++) {
        tail[end - 1 - i] = (u8)(bits >> (i * 8));
    }
    for (i = 0; i < end; i += 64) {
        sha256Block(h, tail + i);
    }
    for (i = 0; i < 32; i++) {
        out[i] = (u8)(h[i / 4] >> (24 - (i % 4) * 8));
    }
}

/* ---- region lookup & SYSTEM.CNF ---- */

const FfxRegion *ffxRegionById(FfxRegionId id)
{
    return (unsigned)id < FFX_REGION_COUNT ? &ffxRegions[id] : 0;
}

const FfxRegion *ffxRegionByKey(const char *key)
{
    int i;

    if (!key) {
        return 0;
    }
    for (i = 0; i < FFX_REGION_COUNT; i++) {
        if (strcmp(ffxRegions[i].key, key) == 0) {
            return &ffxRegions[i];
        }
    }
    return 0;
}

static int equalNoCase(const char *a, const char *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        if (toupper((u8)a[i]) != toupper((u8)b[i])) {
            return 0;
        }
    }
    return 1;
}

const FfxRegion *ffxRegionByElfName(const char *name)
{
    const char *base, *end;
    size_t len;
    int i;

    if (!name) {
        return 0;
    }
    base = name;
    for (end = name; *end; end++) {
        if (*end == '/' || *end == '\\' || *end == ':') {
            base = end + 1;
        }
    }
    end = strchr(base, ';');
    len = end ? (size_t)(end - base) : strlen(base);
    for (i = 0; i < FFX_REGION_COUNT; i++) {
        if (strlen(ffxRegions[i].elf) == len && equalNoCase(base, ffxRegions[i].elf, len)) {
            return &ffxRegions[i];
        }
    }
    return 0;
}

const FfxRegion *ffxRegionBySha256(const u8 sha256[32])
{
    int i;

    if (!sha256) {
        return 0;
    }
    for (i = 0; i < FFX_REGION_COUNT; i++) {
        if (memcmp(ffxRegions[i].sha256, sha256, 32) == 0) {
            return &ffxRegions[i];
        }
    }
    return 0;
}

const FfxRegion *ffxRegionDetectSystemCnf(const char *cnf, size_t size, char *bootPathOut, size_t bootPathCap)
{
    size_t pos = 0;

    if (!cnf) {
        return 0;
    }
    while (pos < size) {
        size_t lineStart = pos, lineEnd, keyStart, keyEnd, valStart, valEnd;

        while (pos < size && cnf[pos] != '\n' && cnf[pos] != '\r') {
            pos++;
        }
        lineEnd = pos;
        while (pos < size && (cnf[pos] == '\n' || cnf[pos] == '\r')) {
            pos++;
        }
        keyStart = lineStart;
        while (keyStart < lineEnd && isspace((u8)cnf[keyStart])) {
            keyStart++;
        }
        keyEnd = keyStart;
        while (keyEnd < lineEnd && cnf[keyEnd] != '=' && !isspace((u8)cnf[keyEnd])) {
            keyEnd++;
        }
        if (keyEnd - keyStart == 5 && equalNoCase(cnf + keyStart, "BOOT2", 5)) {
            valStart = keyEnd;
            while (valStart < lineEnd && (isspace((u8)cnf[valStart]) || cnf[valStart] == '=')) {
                valStart++;
            }
            valEnd = lineEnd;
            while (valEnd > valStart && isspace((u8)cnf[valEnd - 1])) {
                valEnd--;
            }
            if (valEnd > valStart) {
                char buf[256];
                size_t len = valEnd - valStart;

                if (len >= sizeof(buf)) {
                    len = sizeof(buf) - 1;
                }
                memcpy(buf, cnf + valStart, len);
                buf[len] = 0;
                if (bootPathOut && bootPathCap > 0) {
                    size_t copy = len < bootPathCap - 1 ? len : bootPathCap - 1;

                    memcpy(bootPathOut, buf, copy);
                    bootPathOut[copy] = 0;
                }
                return ffxRegionByElfName(buf);
            }
        }
    }
    return 0;
}

void ffxRegionSet(const FfxRegion *region)
{
    ffxRegion = region ? region : &ffxRegions[FFX_REGION_PAL];
}

/* ---- address translation ---- */

u32 ffxRegionPalToTarget(const FfxRegion *region, u32 palAddr)
{
    const FfxRegionLayout *layout = region ? region->layout : 0;
    u32 low, high;

    if (!layout || !layout->dataRunCount) {
        return palAddr;
    }
    low = 0;
    high = layout->dataRunCount;
    while (low < high) {
        u32 mid = (low + high) / 2;

        if (layout->dataRuns[mid].palEnd <= palAddr) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low < layout->dataRunCount && palAddr >= layout->dataRuns[low].palStart && palAddr < layout->dataRuns[low].palEnd) {
        return (u32)((s32)palAddr + layout->dataRuns[low].delta);
    }
    return palAddr;
}

u32 ffxRegionTargetToPal(const FfxRegion *region, u32 targetAddr)
{
    const FfxRegionLayout *layout = region ? region->layout : 0;
    u32 i;

    if (!layout || !layout->dataRunCount) {
        return targetAddr;
    }
    for (i = 0; i < layout->dataRunCount; i++) {
        const FfxRegionDelta *r = &layout->dataRuns[i];
        u32 tStart = (u32)((s32)r->palStart + r->delta);
        u32 tEnd = (u32)((s32)r->palEnd + r->delta);

        if (targetAddr >= tStart && targetAddr < tEnd) {
            return (u32)((s32)targetAddr - r->delta);
        }
    }
    return targetAddr;
}

u32 ffxRegionTargetFuncToPal(const FfxRegion *region, u32 targetFunc)
{
    const FfxRegionLayout *layout = region ? region->layout : 0;
    u32 low, high;

    if (!layout || !layout->funcCount) {
        return targetFunc;
    }
    low = 0;
    high = layout->funcCount;
    while (low < high) {
        u32 mid = (low + high) / 2;

        if (layout->funcs[mid].targetEe < targetFunc) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    if (low < layout->funcCount && layout->funcs[low].targetEe == targetFunc) {
        return layout->funcs[low].palEe;
    }
    return 0;
}
