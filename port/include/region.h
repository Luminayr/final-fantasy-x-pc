#ifndef FFX_REGION_H
#define FFX_REGION_H

#include "common.h"
#include <stddef.h>

typedef enum FfxRegionId {
    FFX_REGION_PAL = 0,
    FFX_REGION_INTL,      /* International (Korea) - SLPM_675.13 */
    FFX_REGION_JP_INTL,   /* Japan International   - SLPS_250.88 */
    FFX_REGION_USA,       /* USA / Canada          - SLUS_203.12 */
    FFX_REGION_JP,        /* Japan                 - SLPS_250.50 */
    FFX_REGION_COUNT
} FfxRegionId;

/* Region-specific runtime differences documented in decomp docs/TARGETS.md. */
enum {
    FFX_RFLAG_SQS_JP_CMD_IDS = 1u << 0, /* jp: IOPSOUND command IDs shifted (SortSwitch=4, SoundMuteSet=7) */
    FFX_RFLAG_ATEL_FIXED_60  = 1u << 1, /* jp, usa, jp-intl: 60 Hz ATEL timing */
    FFX_RFLAG_RCFX_EARLY     = 1u << 2, /* jp, usa, jp-intl */
    FFX_RFLAG_NO_ASIA_MODE   = 1u << 3, /* usa: lacks Asia mode accessors */
    FFX_RFLAG_BTL_US         = 1u << 4, /* usa: 20/40-byte battle names, BtlChr flags at +0x23c */
    FFX_RFLAG_BTL_EARLY      = 1u << 5, /* jp: 20-byte battle names, BtlChr flags at +0x214, bribe 20*maxHP */
    FFX_RFLAG_MSG_US         = 1u << 6, /* usa: 260-byte menu window */
    FFX_RFLAG_MSG_EARLY      = 1u << 7, /* jp: 228-byte menu window, 16-byte glyph record */
    FFX_RFLAG_ATEL_SHORT_WIN = 1u << 8, /* jp: 40-byte script window, 556-byte AtelCtrl */
    FFX_RFLAG_ABM_FOUR_LINKS = 1u << 9, /* usa, jp: 4 links per Sphere Grid node */
    FFX_RFLAG_ABM_123_ICONS  = 1u << 10,/* jp: 123 Sphere Grid icons + fixed tags */
    FFX_RFLAG_CAMERA_SMALL   = 1u << 11,/* usa, jp: 12-byte camera shake records (8 modes) */
    FFX_RFLAG_PAD_EARLY      = 1u << 12 /* jp: 28-byte controller sample, 168-byte TkControler */
};

/* Piecewise-constant address delta from PAL [palStart, palEnd) to target (palAddr + delta). */
typedef struct FfxRegionDelta {
    u32 palStart;
    u32 palEnd;
    s32 delta;
} FfxRegionDelta;

/* Verified target EE function address -> PAL EE function address (sorted by targetEe). */
typedef struct FfxRegionFunc {
    u32 targetEe;
    u32 palEe;
} FfxRegionFunc;

typedef struct FfxRegionLayout {
    const FfxRegionDelta *dataRuns;
    u32 dataRunCount;
    const FfxRegionFunc *funcs;
    u32 funcCount;
} FfxRegionLayout;

typedef struct FfxRegion {
    FfxRegionId id;
    const char *key;                 /* "pal", "intl", "jp-intl", "usa", "jp" */
    const char *title;               /* human-readable title */
    const char *elf;                 /* executable name on disc, e.g. "SCES_504.90" */
    const char *bootPath;            /* e.g. "cdrom0:\\SCES_504.90;1" */
    u8 sha256[32];                   /* verified executable SHA-256 */
    u32 vsyncHz;                     /* 50 for PAL, 60 for NTSC */
    u32 audioFramesPerVsync;         /* 960 for PAL (48000/50), 800 for NTSC (48000/60) */
    u32 fieldNs;                     /* 20000000 for PAL (20.0 ms), 16666667 for NTSC (16.667 ms) */
    int isPal;                       /* 1 for PAL, 0 for NTSC */
    u32 fileBase;                    /* ELF vaddr - file offset (0xFF000) */
    u32 textEnd;                     /* end of .text */
    u32 dataStart;                   /* start of .data */
    u32 dataEnd;                     /* end of initialized data (.lit4) */
    u32 bssEnd;                      /* end of .bss */
    u32 flags;                       /* FFX_RFLAG_* bitmask */
    const FfxRegionLayout *layout;   /* NULL for PAL (native layout) */
} FfxRegion;

extern const FfxRegion ffxRegions[FFX_REGION_COUNT];
extern const FfxRegion *ffxRegion;

/* Generated in port/data/ee_region_tables.c */
extern const FfxRegionLayout ffxRegionLayoutIntl;
extern const FfxRegionLayout ffxRegionLayoutJpIntl;
extern const FfxRegionLayout ffxRegionLayoutUsa;
extern const FfxRegionLayout ffxRegionLayoutJp;

void ffxSha256(const void *data, unsigned long long size, u8 out[32]);

const FfxRegion *ffxRegionById(FfxRegionId id);
const FfxRegion *ffxRegionByKey(const char *key);
const FfxRegion *ffxRegionByElfName(const char *name);
const FfxRegion *ffxRegionBySha256(const u8 sha256[32]);
const FfxRegion *ffxRegionDetectSystemCnf(const char *cnf, size_t size, char *bootPathOut, size_t bootPathCap);
void ffxRegionSet(const FfxRegion *region);

/* Address translation helpers for non-PAL executables (identity for PAL). */
u32 ffxRegionPalToTarget(const FfxRegion *region, u32 palAddr);
u32 ffxRegionTargetToPal(const FfxRegion *region, u32 targetAddr);
u32 ffxRegionTargetFuncToPal(const FfxRegion *region, u32 targetFunc);

#endif
