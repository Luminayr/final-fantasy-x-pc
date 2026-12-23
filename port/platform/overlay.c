/* Battle and event effects are programs of their own: the game reads one from the disc to 0x01B00000 and calls it through
 * the table at its start. The C files in overlays/ are those programs. This file puts one together: it converts the data that
 * the game has read, and points the C files to it and to each other. See docs/OVERLAYS.md.
 *
 * An overlay that is not available gets a stand-in, which shows nothing and ends at once. */
#include "platform.h"
#include "ffx/effect_overlay.h"
#include "overlay_tables.h"
#include <stdlib.h>
#include <string.h>

void MsEffectReady(int key, int endMotion);
void MsEffectTerminate(int key);

enum { IDLE, STARTED, READY };
enum { BASE = 0x01B00000 };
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

    overlay = (BattleEffectOverlay){ start, release, { 0 }, beforeCamera, drawPass };
    overlay.callback08.withoutResult = nothing;
    for (i = 0; i < 2; i++) {
        overlay.callbacks14[i].withoutResult = nothing;
    }
    for (i = 0; i < 8; i++) {
        overlay.callbacks20[i].withoutResult = nothing;
    }
    s_File = file;
    s_State = IDLE;
    return &overlay;
}

#ifdef FFX_OVERLAYS
static const OvlOverlay *s_Next;                 /* the game is reading this one */
static FfxFunction s_Functions[0x1000];          /* of the overlay in memory; [0] is not used */
static u32 s_FunctionCount;
unsigned short ffxOverlayFunctionAt[FFX_OVERLAY_SPACE / 4];
static BattleEffectOverlay s_Table;              /* the table at the start of the overlay, for the game */

/* Host memory that an overlay knows by address although the PS2 has no address for it: the stack, above all. A piece of 16 MB
 * gets a place above 0x40000000. */
enum { WINDOW_BITS = 24, WINDOWS = 32 };
#define WINDOW_START 0x40000000u
static uptr s_Windows[WINDOWS];
static u32 s_WindowCount;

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

static const FfxFunction *residentFunction(u32 address)
{
    u32 low = 0, high = ovlResidentCount;

    while (low < high) {
        u32 middle = (low + high) / 2;

        if (ovlResident[middle].ee < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < ovlResidentCount && ovlResident[low].ee == address ? &ovlResident[low] : 0;
}

/* The pointer for a word that is no plain address in the heaps or the overlay's data */
void *ffxOverlayPointer(EePtr word)
{
    const FfxFunction *f;
    u32 window = (word - WINDOW_START) >> WINDOW_BITS;

    if (word < 0x100000) {
        return (void *)(uptr)word;
    }
    if (word >= (u32)-0x10000) {
        return (void *)(sptr)(s32)word;      /* -1 as a mark */
    }
    if (word - FFX_OVERLAY_START < FFX_OVERLAY_SPACE) {
        u32 i = word & 3 ? 0 : ffxOverlayFunctionAt[(word - FFX_OVERLAY_START) >> 2];

        return i ? (void *)(uptr)s_Functions[i].host : ffxImage + word;
    }
    if (window < s_WindowCount) {
        return (void *)(s_Windows[window] + (word & ((1u << WINDOW_BITS) - 1)));
    }
    if ((f = residentFunction(word)) != 0) {
        return (void *)(uptr)f->host;
    }
    return ffxHostAddress(word);
}

/* The word for a pointer that does not lead into the PS2 memory */
EePtr ffxOverlayWord(const void *pointer)
{
    uptr p = (uptr)pointer, start = p >> WINDOW_BITS << WINDOW_BITS;
    u32 i, word;

    if (p >> 32 == 0 || p >= (uptr)-0x10000) {
        return (EePtr)p;
    }
    for (i = 1; i <= s_FunctionCount; i++) {
        if ((uptr)s_Functions[i].host == p) {
            return s_Functions[i].ee;
        }
    }
    if (ffxFindEeAddress(pointer, &word)) {
        return word;
    }
    for (i = 0; i < ovlResidentCount; i++) {
        if ((uptr)ovlResident[i].host == p) {
            return ovlResident[i].ee;
        }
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

/* The table of the overlay in memory, which the game reaches through pointers of the host. The first functions can change it. */
static u32 tableWord(u32 offset)
{
    u32 word;

    memcpy(&word, ffxImage + FFX_OVERLAY_START + offset, 4);
    return word;
}

static void *tablePointer(u32 offset)
{
    return ffxGetPointer(tableWord(offset));
}

static void readTable(void);

static int startOverlay(int effect)
{
    int result = ((int (*)(int))tablePointer(0))(effect);

    readTable();
    return result;
}

static int releaseOverlay(int unused)
{
    int result = ((int (*)(int))tablePointer(4))(unused);

    readTable();
    return result;
}

static void beforeCameraOverlay(int unused)
{
    ((void (*)(int))tablePointer(0xC))(unused);
    readTable();
}

static void drawPassOverlay(int unused)
{
    ((void (*)(int))tablePointer(0x10))(unused);
    readTable();
}

static void readTable(void)
{
    unsigned i;

    s_Table = (BattleEffectOverlay){ startOverlay, releaseOverlay, { tablePointer(8) }, beforeCameraOverlay, drawPassOverlay };
    s_Table.script = tablePointer(0x1C);
    for (i = 0; i < 2; i++) {
        s_Table.callbacks14[i].withResult = tablePointer(0x14 + 4 * i);
    }
    for (i = 0; i < 8; i++) {
        s_Table.callbacks20[i].withResult = tablePointer(0x20 + 4 * i);
    }
}

static void load(const OvlOverlay *o)
{
    u32 i, j;

    for (i = 1; i <= s_FunctionCount; i++) {
        ffxOverlayFunctionAt[(s_Functions[i].ee - FFX_OVERLAY_START) >> 2] = 0;
    }
    s_FunctionCount = 0;
    for (i = o->place; i < o->place + o->places; i++) {
        const OvlUnit *unit = &ovlUnits[ovlPlaces[i].unit];

        for (j = 0; j < unit->functions; j++) {
            FfxFunction f = ovlFunctions[unit->function + j];

            f.ee += ovlPlaces[i].start;
            if (s_FunctionCount + 1 == sizeof(s_Functions) / sizeof(*s_Functions)) {
                ffxFatal("effect overlay %d has too many functions", o->file);
            }
            s_Functions[++s_FunctionCount] = f;
            ffxOverlayFunctionAt[(f.ee - FFX_OVERLAY_START) >> 2] = (unsigned short)s_FunctionCount;
        }
    }
    for (i = o->place; i < o->place + o->places; i++) {      /* now that all functions are known */
        const OvlUnit *unit = &ovlUnits[ovlPlaces[i].unit];

        for (j = 0; j < unit->slots; j++) {
            *ovlSlots[unit->slot + j] = ffxGetPointer(ovlAddresses[ovlPlaces[i].addresses + j]);
        }
    }
    readTable();
}

BattleEffectOverlay *ffxEffectOverlay(int file)
{
    s_Next = find(file);
    if (!s_Next) {
        return standIn(file);
    }
    ffxLog("effect overlay %d", file);
    return &s_Table;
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
