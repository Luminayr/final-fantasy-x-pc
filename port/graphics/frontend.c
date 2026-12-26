/* The front end: what the platform layer calls. It keeps the state of the PS2's graphics path, whatever draws, and hands
 * primitives to the renderer module that is switched on. See docs/RENDERER.md. */
#include "gs.h"
#include "vu1.h"
#include "../platform/platform.h"
#ifdef FFX_SDL
#include "sdl_host.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const FfxRenderer *const s_Modules[] = {
#ifdef FFX_SDL
    &ffxRendererGpu,
#endif
    &ffxRendererSoft,
};
enum { MODULES = sizeof(s_Modules) / sizeof(*s_Modules) };

static const FfxRenderer *s_Module, *s_Wanted;
static unsigned long long s_Primitives;
static int s_Aspect;                    /* of the frame on the screen */
static u32 s_Pixels[FFX_PICTURE_WIDTH * FFX_PICTURE_HEIGHT];

#define GS_REGISTER(address) (*(u64 *)ffxRegister(address))
enum { PMODE = 0x12000000, SMODE2 = 0x12000020, DISPFB1 = 0x12000070, DISPLAY1 = 0x12000080, DISPFB2 = 0x12000090,
       DISPLAY2 = 0x120000A0, BGCOLOR = 0x120000E0 };

const FfxRenderer *frontModule(void)
{
    return s_Module;
}

void frontCount(u32 primitives)
{
    s_Primitives += primitives;
}

/* The software renderer draws the original resolution only */
static int scaleOf(const FfxRenderer *module)
{
#ifdef FFX_SDL
    if (module == &ffxRendererGpu && ffxOptions.scale > 1) {
        return ffxOptions.scale;
    }
#endif
    (void)module;
    return 1;
}

static void change(const FfxRenderer *module)
{
    static const GsPages all = { { ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull } };
    const char *error;

    gsFlush();
    if (s_Module) {
        s_Module->read(all.bits);
        s_Module->close();
    }
    s_Module = module;
    gsScale = scaleOf(module);
    error = module ? module->open() : 0;
#ifdef FFX_SDL
    /* A device may present a window even when its compute shaders do not compile. */
    if (error && module == &ffxRendererGpu && sdlWindowIsOpen()) {
        ffxLog("renderer %s: %s, trying soft", module->name, error);
        s_Module = s_Wanted = module = &ffxRendererSoft;
        gsScale = 1;
        error = module->open();
    }
#endif
    if (error) {
        ffxLog("renderer %s: %s", module->name, error);
        s_Module = s_Wanted = 0;
    }
    if (!ffxOptions.sparse) {
        ffxLog("renderer: %s", s_Module ? s_Module->name : "null");
    }
}

static void frontReset(void)
{
    vifReset();
    gifReset();
}

static void frontDma(const FfxDma *transfer)
{
    switch (transfer->channel) {
    case FFX_DMA_VIF1:
    case FFX_DMA_GIF:
        if (transfer->toMemory) {
            gsStoreCurrent((void *)transfer->data, transfer->quadwords * 16);
        } else {
            vifDma(transfer);
        }
        break;
    case FFX_DMA_VIF0:
    case FFX_DMA_TO_IPU:
        vifDma(transfer);
        break;
    case FFX_DMA_FROM_IPU:
        ipuOutput((void *)transfer->data, transfer->quadwords);
        break;
    default:
        break;
    }
}

static void frontFifo(int channel, const void *data, u32 quadwords)
{
    (void)channel;
    vifFifo(data, quadwords);
}

/* sceGsPutDispEnv. The game may change the registers afterwards. */
static void frontDisplay(const FfxDisplay *d)
{
    GS_REGISTER(PMODE) = d->pmode;
    GS_REGISTER(SMODE2) = d->smode2;
    GS_REGISTER(DISPFB2) = d->dispfb;
    GS_REGISTER(DISPLAY2) = d->display;
    GS_REGISTER(BGCOLOR) = d->bgcolor;
    s_Aspect = d->aspect;
}

static int s_Solid;

void frontMarkSolid(void)
{
    s_Solid = 1;
}

static int frontSolid(void)
{
    int sent = s_Solid;

    s_Solid = 0;
    return sent;
}

static void frontStore(u64 bitbltbuf, u64 trxpos, u64 trxreg, void *out, u32 size)
{
    gsStoreImage(bitbltbuf, trxpos, trxreg, out, size);
}

static FfxDisplayState displayState(void)
{
    FfxDisplayState d = { GS_REGISTER(PMODE), GS_REGISTER(SMODE2), GS_REGISTER(DISPFB1), GS_REGISTER(DISPLAY1),
                          GS_REGISTER(DISPFB2), GS_REGISTER(DISPLAY2), GS_REGISTER(BGCOLOR), s_Aspect, 0 };

    d.field = gsMovieField(&d, GS_REGISTER(0x12001000));
    return d;
}

static const FfxPicture *picture(void)
{
    static FfxPicture s_Picture;
    FfxDisplayState d = displayState();

    s_Picture.pixels = s_Pixels;
    s_Picture.stride = FFX_PICTURE_WIDTH;
    gsFlush();
    if (s_Module) {
        s_Module->show(&d, &s_Picture);
    } else {
        s_Picture.width = s_Picture.height = 0;
    }
    return &s_Picture;
}

static void screenshots(unsigned int count)
{
    u32 i;

    for (i = 0; i < ffxOptions.shotCount; i++) {
        const FfxShot *shot = &ffxOptions.shots[i];

        if (count == shot->vsync || (shot->every && count > shot->vsync && (count - shot->vsync) % shot->every == 0)) {
            char path[1024];

            if (shot->every) {
                snprintf(path, sizeof(path), "%s/%06u.png", shot->path, count);
            } else {
                snprintf(path, sizeof(path), "%s", shot->path);
            }
            if (pngWrite(path, picture()) != 0) {
                fprintf(stderr, "ffx: no picture at vertical blank %u for %s\n", count, path);
            }
        }
    }
}

/* With --sparse, only what is needed for the pictures is drawn. Eight vertical blanks fill both frame buffers. */
static int needed(unsigned int count)
{
    u32 i;

    if (count < ffxOptions.renderFrom) {
        return 0;
    }
    if (!ffxOptions.sparse) {
        return 1;
    }
    for (i = 0; i < ffxOptions.shotCount; i++) {
        const FfxShot *shot = &ffxOptions.shots[i];
        u32 next = shot->vsync;

        if (shot->every && count > next) {
            next += (count - next + shot->every - 1) / shot->every * shot->every;
        }
        if (count <= next && next - count <= ffxOptions.sparse) {
            return 1;
        }
    }
    return 0;
}

static void frontVsync(unsigned int count)
{
    const FfxRenderer *module = needed(count) ? s_Wanted : 0;

    if (ffxOptions.tracePath) {      /* from one vertical blank to the second next: a whole frame */
        if (count == ffxOptions.trace) {
            gsFlush();
            gsTrace = fopen(ffxOptions.tracePath, "w");
        } else if (gsTrace && count == ffxOptions.trace + 2) {
            gsFlush();
            fclose(gsTrace);
            gsTrace = 0;
        }
    }
    if (module != s_Module || gsScale != scaleOf(module)) {
        change(module);
    }
    screenshots(count);
    if (s_Module) {
        gsFlush();
        s_Module->vsync();
    }
#ifdef FFX_SDL
    if (sdlWindowIsOpen()) {
        FfxDisplayState d = displayState();

        sdlWindowVsync(&d, picture, s_Module ? s_Module->name : "null");
    }
#endif
}

static const FfxGraphics s_Graphics = {
    frontReset, frontDma, frontFifo, frontDisplay, frontSolid, gsSqueeze, frontStore, ipuCommand, frontVsync,
};

int ffxRendererSelect(const char *name)
{
    int i;

    if (!strcmp(name, "null")) {
        return 0;
    }
    for (i = 0; i < MODULES; i++) {
        if (!strcmp(name, s_Modules[i]->name)) {
            s_Wanted = s_Modules[i];
            vu1Mode = ffxOptions.vu1;
            vu1Reset();
            ipuReset();
            ffxGraphics = &s_Graphics;
            return 0;
        }
    }
    return -1;
}

/* gs, soft, null, gs ... */
void ffxRendererNext(void)
{
    int i;

    for (i = 0; i < MODULES && s_Modules[i] != s_Wanted; i++) {
    }
    s_Wanted = i == MODULES ? s_Modules[0] : i + 1 < MODULES ? s_Modules[i + 1] : 0;
}

void ffxRendererWant(const char *name)
{
    int i;

    for (i = 0; i < MODULES; i++) {
        if (!strcmp(name, s_Modules[i]->name)) {
            s_Wanted = s_Modules[i];
        }
    }
}

const char *ffxRendererName(void)
{
    return s_Module ? s_Module->name : "null";
}

void ffxRendererReport(void)
{
    int i;

    if (ffxGraphics == &s_Graphics) {
        fprintf(stderr, "ffx: %llu primitives, %llu VU1 programs with %llu instructions\n", s_Primitives, vu1Stats.programs,
                vu1Stats.instructions);
        for (i = 0; i < MODULES; i++) {
            if (s_Modules[i]->report) {
                s_Modules[i]->report();
            }
        }
        if (ffxOptions.vu1 == VU1_CHECK || ffxOptions.vu1 == VU1_NATIVE) {
            if (ffxOptions.vu1 == VU1_NATIVE) {
                fprintf(stderr, "ffx: unpacked %llu map groups, %llu character groups through VIF\n",
                        vu1Stats.mapGroups, vu1Stats.characterGroups);
            }
            fprintf(stderr, "ffx: %s %llu map triangles and %llu clipped polygons\n",
                    ffxOptions.vu1 == VU1_CHECK ? "checked" : "native", vu1Stats.triangles, vu1Stats.clipped);
            fprintf(stderr, "ffx: %s %llu character vertices, %llu shadow, %llu specular\n",
                    ffxOptions.vu1 == VU1_CHECK ? "checked" : "native", vu1Stats.characters, vu1Stats.shadows, vu1Stats.specular);
        }
        if (ffxOptions.vu1 == VU1_CHECK) {
            fprintf(stderr, "ffx: %llu VU1 programs differ between blocks and steps\n", vu1Stats.different);
        }
    }
}
