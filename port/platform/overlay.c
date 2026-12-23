/* Battle and event effects are programs of their own: the game reads one from the disc to 0x01B00000 and calls it through
 * the table at its start. The C files in overlays/ are those programs. This file puts one together: it
 * points the C files to the data that the game has read and to each other. See docs/OVERLAYS.md.
 *
 * An overlay that is not available gets a stand-in, which shows nothing and ends at once. */
#include "platform.h"
#include "ffx/effect_overlay.h"
#include "overlay_functions.h"
#ifdef FFX_OVERLAYS
#include "overlay_tables.h"
#endif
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
static BattleEffectOverlay s_Table;              /* the table at the start of the overlay, for the game */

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
