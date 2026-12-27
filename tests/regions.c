/* Unit tests for multi-region detection, SHA-256, SYSTEM.CNF parsing, timing parameters, and address maps. */
#include "region.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int s_Failed;

#define CHECK(cond, ...) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
        fprintf(stderr, __VA_ARGS__); \
        fputc('\n', stderr); \
        s_Failed++; \
    } \
} while (0)

static void hexToBytes(const char *hex, u8 *out, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        unsigned int v = 0;

        sscanf(hex + i * 2, "%2x", &v);
        out[i] = (u8)v;
    }
}

static void testSha256(void)
{
    u8 out[32], want[32];

    ffxSha256("", 0, out);
    hexToBytes("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", want, 32);
    CHECK(memcmp(out, want, 32) == 0, "SHA-256 of empty string mismatch");

    ffxSha256("abc", 3, out);
    hexToBytes("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", want, 32);
    CHECK(memcmp(out, want, 32) == 0, "SHA-256 of \"abc\" mismatch");
}

static void testTimingAndFlags(void)
{
    const FfxRegion *pal = ffxRegionByKey("pal");
    const FfxRegion *intl = ffxRegionByKey("intl");
    const FfxRegion *jpIntl = ffxRegionByKey("jp-intl");
    const FfxRegion *usa = ffxRegionByKey("usa");
    const FfxRegion *jp = ffxRegionByKey("jp");

    CHECK(pal && intl && jpIntl && usa && jp, "all 5 regions must be registered");
    CHECK(ffxRegion == pal, "default active region must be PAL");

    /* PAL: 50 Hz, 960 audio frames/field, 20.0 ms */
    CHECK(pal->vsyncHz == 50 && pal->audioFramesPerVsync == 960 && pal->fieldNs == 20000000 && pal->isPal == 1,
          "PAL timing mismatch");
    CHECK(pal->layout == 0, "PAL uses native layout (NULL)");

    /* NTSC regions: 60 Hz, 800 audio frames/field, 16.667 ms */
    const FfxRegion *ntsc[] = { intl, jpIntl, usa, jp };
    for (int i = 0; i < 4; i++) {
        CHECK(ntsc[i]->vsyncHz == 60 && ntsc[i]->audioFramesPerVsync == 800 &&
              ntsc[i]->fieldNs == 16666667 && ntsc[i]->isPal == 0,
              "%s NTSC timing mismatch", ntsc[i]->key);
        CHECK(ntsc[i]->layout != 0 && ntsc[i]->layout->dataRunCount > 0 && ntsc[i]->layout->funcCount > 2500,
              "%s layout tables missing or too small (runs=%u funcs=%u)",
              ntsc[i]->key, ntsc[i]->layout ? ntsc[i]->layout->dataRunCount : 0,
              ntsc[i]->layout ? ntsc[i]->layout->funcCount : 0);
    }

    /* Region-specific flags from TARGETS.md */
    CHECK((jp->flags & FFX_RFLAG_SQS_JP_CMD_IDS) != 0, "jp must set FFX_RFLAG_SQS_JP_CMD_IDS");
    CHECK((jp->flags & FFX_RFLAG_BTL_EARLY) != 0 && (jp->flags & FFX_RFLAG_MSG_EARLY) != 0, "jp early layout flags");
    CHECK((usa->flags & FFX_RFLAG_BTL_US) != 0 && (usa->flags & FFX_RFLAG_MSG_US) != 0, "usa layout flags");
    CHECK((usa->flags & FFX_RFLAG_ABM_FOUR_LINKS) != 0 && (jp->flags & FFX_RFLAG_ABM_123_ICONS) != 0, "abm flags");
    CHECK((pal->flags & FFX_RFLAG_SQS_JP_CMD_IDS) == 0 && (usa->flags & FFX_RFLAG_SQS_JP_CMD_IDS) == 0,
          "non-jp regions must not set JP sound command IDs");
}

static void testSystemCnfAndElfNames(void)
{
    static const struct {
        const char *cnf;
        FfxRegionId id;
        const char *boot;
    } cases[] = {
        { "BOOT2 = cdrom0:\\SCES_504.90;1\r\nVER = 1.00\r\nVMODE = PAL\r\n", FFX_REGION_PAL, "cdrom0:\\SCES_504.90;1" },
        { "BOOT2 = cdrom0:\\SLUS_203.12;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n", FFX_REGION_USA, "cdrom0:\\SLUS_203.12;1" },
        { "BOOT2=cdrom0:\\SLPS_250.50;1\nVER=1.00\n", FFX_REGION_JP, "cdrom0:\\SLPS_250.50;1" },
        { "  boot2 = cdrom0:\\slps_250.88;1  \r\n", FFX_REGION_JP_INTL, "cdrom0:\\slps_250.88;1" },
        { "BOOT2 = cdrom0:\\SLPM_675.13;1\r\n", FFX_REGION_INTL, "cdrom0:\\SLPM_675.13;1" },
    };
    char boot[128];

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const FfxRegion *r = ffxRegionDetectSystemCnf(cases[i].cnf, strlen(cases[i].cnf), boot, sizeof(boot));

        CHECK(r && r->id == cases[i].id, "SYSTEM.CNF case %zu failed", i);
        CHECK(strcmp(boot, cases[i].boot) == 0, "bootPath mismatch: got '%s', want '%s'", boot, cases[i].boot);
    }

    CHECK(ffxRegionDetectSystemCnf("BOOT2 = cdrom0:\\SLUS_999.99;1\r\n", 31, boot, sizeof(boot)) == 0,
          "unknown ELF must return NULL");
    CHECK(ffxRegionByElfName("SLUS_203.12") == ffxRegionById(FFX_REGION_USA), "plain ELF name lookup");
    CHECK(ffxRegionByElfName("cdrom0:\\SLPS_250.50;1") == ffxRegionById(FFX_REGION_JP), "cdrom0 path lookup");
}

static void testAddressMaps(void)
{
    for (int i = 1; i < FFX_REGION_COUNT; i++) {
        const FfxRegion *r = &ffxRegions[i];
        const FfxRegionLayout *l = r->layout;

        /* Verify dataRuns are sorted, non-overlapping, and cover [0x300500, 0x7953E8) */
        CHECK(l->dataRuns[0].palStart == 0x300500u, "%s first run must start at 0x300500", r->key);
        CHECK(l->dataRuns[l->dataRunCount - 1].palEnd == 0x7953E8u, "%s last run must end at 0x7953E8", r->key);
        for (u32 j = 1; j < l->dataRunCount; j++) {
            CHECK(l->dataRuns[j].palStart == l->dataRuns[j - 1].palEnd, "%s dataRuns gap/overlap at %u", r->key, j);
        }

        /* Verify funcs are strictly sorted by targetEe and lookup works */
        for (u32 j = 0; j < l->funcCount; j++) {
            if (j > 0) {
                CHECK(l->funcs[j].targetEe > l->funcs[j - 1].targetEe, "%s funcs not sorted at %u", r->key, j);
            }
            CHECK(ffxRegionTargetFuncToPal(r, l->funcs[j].targetEe) == l->funcs[j].palEe,
                  "%s func lookup failed for 0x%x", r->key, l->funcs[j].targetEe);
        }

        /* Check start of .data maps into region .data and round-trips cleanly */
        u32 targetData0 = ffxRegionPalToTarget(r, 0x300500u);
        CHECK(targetData0 >= r->dataStart && targetData0 < r->dataStart + 0x10u,
              "%s .data start out of range: got 0x%x (section 0x%x)", r->key, targetData0, r->dataStart);
        CHECK(ffxRegionTargetToPal(r, targetData0) == 0x300500u,
              "%s .data reverse map mismatch", r->key);
    }
}

int main(void)
{
    testSha256();
    testTimingAndFlags();
    testSystemCnfAndElfNames();
    testAddressMaps();
    if (s_Failed) {
        fprintf(stderr, "%d region checks failed\n", s_Failed);
        return 1;
    }
    puts("regions: all checks passed");
    return 0;
}
