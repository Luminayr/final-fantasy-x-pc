/* Battle and event effects are programs of their own: the game reads one from the disc to 0x01B00000 and calls it through
 * the table at its start. The C files in overlays/ are those programs. This file puts one together: it
 * points the C files to the data that the game has read and to each other. See docs/OVERLAYS.md.
 *
 * An overlay that is not available gets a stand-in, which shows nothing and ends at once. */
#include "platform.h"
#include "crash_report.h"
#include "region.h"
#include "ffx/effect_overlay.h"
#include "overlay_functions.h"
#include <string.h>
#ifdef FFX_OVERLAYS
#include "overlay_tables.h"
#endif

void MsEffectReady(int key, int endMotion);
void MsEffectTerminate(int key);

enum { IDLE, STARTED, READY };
static int s_File, s_Key, s_State;

static int start(int key)
{
    ffxLog("effect overlay %d is not part of this program: effect %08X ends at once", s_File, key);
    FFX_STUB("effect overlay", "the effect is not shown and does nothing");
    s_Key = key;
    s_State = STARTED;
    return 0;
}

static int release(int unused)
{
    (void)unused;
    s_State = IDLE;
    return 0;
}

static void beforeCamera(int unused)
{
    (void)unused;
}

/* The game expects both reports, in this order. Event scripts look at the state between them once per frame. */
static void drawPass(int unused)
{
    (void)unused;
    if (s_State == STARTED) {
        s_State = READY;
        MsEffectReady(s_Key, 1);
    } else if (s_State == READY) {
        s_State = IDLE;
        MsEffectTerminate(s_Key);
    }
}

static void nothing(void)
{
}

static BattleEffectOverlay *standIn(int file)
{
    static BattleEffectOverlay overlay;
    unsigned i;

    overlay = (BattleEffectOverlay){ .start = EE_PUT(start), .release = EE_PUT(release), .beforeCamera = EE_PUT(beforeCamera),
                                     .drawPass = EE_PUT(drawPass) };
    overlay.callback08.withoutResult = EE_PUT(nothing);
    for (i = 0; i < 2; i++) {
        overlay.callbacks14[i].withoutResult = EE_PUT(nothing);
    }
    for (i = 0; i < 8; i++) {
        overlay.callbacks20[i].withoutResult = EE_PUT(nothing);
    }
    s_File = file;
    s_State = IDLE;
    return &overlay;
}

static u8 s_RelocOps[(FFX_OVERLAY_SPACE / 4 + 7) / 8];

#ifdef FFX_OVERLAYS
static const OvlOverlay *s_Next;                 /* the game is reading this one */

static const OvlOverlay *find(int file)
{
    u32 i;

    for (i = 0; i < ovlOverlayCount; i++) {
        if (ovlOverlays[i].file == file) {
            return &ovlOverlays[i];
        }
    }
    return 0;
}

static void load(const OvlOverlay *o)
{
    u32 i, j;

    s_File = o->file;
    ffxCrashOverlayId = o->file;
    memset(s_RelocOps, 0, sizeof(s_RelocOps));
    if (ffxRegion && ffxRegion->id != FFX_REGION_PAL) {
        /* Translate resident EE function pointers embedded in the overlay header (0x01B00000..0x01B00080). */
        u32 *hdr = (u32 *)(ffxImage + FFX_OVERLAY_START);
        for (i = 0; i < 32; i++) {
            u32 w = hdr[i];
            if (w >= 0x100000u && w < ffxRegion->textEnd) {
                u32 palFn = ffxRegionTargetFuncToPal(ffxRegion, w);
                if (palFn) {
                    hdr[i] = palFn;
                }
            }
        }
    }
    if (o->file == 44) {
        /* This unused overlay has 25 old particle records of 15 words each. Convert to the ten words
         * read by _pppInitPdt. The old second word is onFrame. Only pppDrawShape runs a whole class. */
        u32 *ops = (u32 *)(ffxImage + FFX_OVERLAY_START + 0x40);

        for (i = 0; i < 25; i++) {
            u32 *entry = ops + i * 10;

            memmove(entry, ops + i * 15, 10 * sizeof(u32));
            entry[2] = entry[1];
            entry[1] = 0;
            if (i == 21) {
                entry[1] = entry[3];
                entry[3] = 0;
            }
        }
    }
    for (i = 1; i <= ffxOverlayFunctionCount; i++) {
        ffxOverlayFunctionAt[(ffxOverlayFunctions[i].ee - FFX_OVERLAY_START) >> 2] = 0;
    }
    ffxOverlayFunctionCount = 0;
    for (i = o->place; i < o->place + o->places; i++) {
        const OvlUnit *unit = &ovlUnits[ovlPlaces[i].unit];

        for (j = 0; j < unit->functions; j++) {
            FfxFunction f = ovlFunctions[unit->function + j];

            f.ee += ovlPlaces[i].start;
            if (ffxOverlayFunctionCount + 1 == FFX_OVERLAY_FUNCTIONS) {
                ffxFatal("effect overlay %d has too many functions", o->file);
            }
            ffxOverlayFunctions[++ffxOverlayFunctionCount] = f;
            ffxOverlayFunctionAt[(f.ee - FFX_OVERLAY_START) >> 2] = (unsigned short)ffxOverlayFunctionCount;
        }
    }
    ffxResetFunctions();
    ffxAddFunctions(ovlResident, ovlResidentCount);
    ffxAddFunctions(ffxOverlayFunctions + 1, ffxOverlayFunctionCount);
    for (i = o->place; i < o->place + o->places; i++) {      /* now that all functions are known */
        const OvlUnit *unit = &ovlUnits[ovlPlaces[i].unit];

        for (j = 0; j < unit->slots; j++) {
            u32 address = ovlAddresses[ovlPlaces[i].addresses + j];

            /* The old particle manager no longer fits before g_target_particle. Use the
             * tail freed by packing the operation table, including in the shared poller. */
            if (o->file == 44 && address == 0x01B02C48) {
                address = FFX_OVERLAY_START + 0x440;
                memset(ffxImage + address, 0, 0x40);
            }
            *ovlSlots[unit->slot + j] = ffxGetPointer(address);
        }
    }
    if (ffxRegion && ffxRegion->id != FFX_REGION_PAL) {
        /* Verify the loaded non-PAL overlay header callbacks resolve to registered C functions.
         * If the non-PAL disc built this overlay at shifted offsets, fall back cleanly to standIn
         * instead of jumping into raw MIPS bytes in ffxImage. */
        BattleEffectOverlay *cb = (BattleEffectOverlay *)(ffxImage + FFX_OVERLAY_START);
        u32 vecs[4] = { cb->start, cb->release, cb->beforeCamera, cb->drawPass };
        int mismatch = 0;

        for (i = 0; i < 4; i++) {
            u32 w = vecs[i];
            if (w >= FFX_OVERLAY_START && w < FFX_OVERLAY_START + FFX_OVERLAY_SPACE &&
                ((w & 3u) != 0 || ffxOverlayFunctionAt[(w - FFX_OVERLAY_START) >> 2] == 0)) {
                mismatch = 1;
                break;
            }
        }
        if (mismatch) {
            ffxLog("effect overlay %d header mismatch on %s (start=0x%08X), using stand-in",
                   o->file, ffxRegion->key, cb->start);
            *cb = *standIn(o->file);
        }
    }
}

BattleEffectOverlay *ffxEffectOverlay(int file)
{
    s_Next = find(file);
    if (!s_Next) {
        return standIn(file);
    }
    ffxLog("effect overlay %d", file);
    return (BattleEffectOverlay *)(ffxImage + FFX_OVERLAY_START);
}

void ffxEffectOverlayRead(void)
{
    if (s_Next) {
        load(s_Next);
        s_Next = 0;
    }
}
#else
BattleEffectOverlay *ffxEffectOverlay(int file)
{
    return standIn(file);
}

void ffxEffectOverlayRead(void)
{
}
#endif

/* Command 254 subdivides every face of its actor into six triangles. Larger actors can exceed the
 * script's fixed heap. Keep the packet and model buffers at their original offsets in the overlay. */
u8 *ffxEffectHeap(u8 *base, int *size)
{
    static _Alignas(16) u8 meshHeap[4 << 20];

    if (s_File == 582 && (uptr)base - (uptr)(ffxImage + FFX_OVERLAY_START) < FFX_OVERLAY_SPACE &&
        *size > 0 && *size < (int)sizeof(meshHeap)) {
        *size = sizeof(meshHeap);
        return meshHeap;
    }
    return base;
}


int ffxLegacyParticle(const void *ops)
{
    return s_File == 44 && ops == ffxImage + FFX_OVERLAY_START + 0x40;
}

/* Non-PAL disc effect overlays embed target-region resident ppp* function pointers in their
 * T6_PrOps tables (e.g. g_particle_prop_ops in ovl_09682_0a10). Translate each 10-word entry
 * once per overlay load so EE_GET() resolves them through the PAL function table. */
void ffxRelocateOverlayParticleOps(void *opsEntry)
{
    uptr base = (uptr)(ffxImage + FFX_OVERLAY_START);
    uptr p = (uptr)opsEntry;
    u32 off, idx, i;
    u32 *words;

    if (!ffxRegion || ffxRegion->id == FFX_REGION_PAL) {
        return;
    }
    if (p < base || p + 40 > base + FFX_OVERLAY_SPACE) {
        return;
    }
    off = (u32)(p - base);
    idx = off >> 2;
    if (idx < sizeof(s_RelocOps) * 8) {
        if (s_RelocOps[idx >> 3] & (1u << (idx & 7))) {
            return;
        }
        s_RelocOps[idx >> 3] |= (u8)(1u << (idx & 7));
    }
    words = (u32 *)opsEntry;
    for (i = 0; i < 10; i++) {
        u32 w = words[i];

        if (w >= 0x100000u && w < ffxRegion->textEnd) {
            u32 palFn = ffxRegionTargetFuncToPal(ffxRegion, w);

            if (palFn) {
                words[i] = palFn;
            }
        }
    }
}
