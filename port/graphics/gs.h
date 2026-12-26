#ifndef FFX_GS_H
#define FFX_GS_H

/* Internal interface of the emulated graphics path (docs/RENDERER.md):
 * vif.c (DMA chains, VIF0/1) -> vu1.c -> gif.c (GIF, GS registers, vertices) -> gs_setup.c -> the renderer module. */
#include "common.h"
#include "ffx/types.h"
#include "backend.h"
#include "renderer.h"
#include <stdio.h>

enum { GS_WORDS = 0x100000, GS_PAGES = 512, GS_BLOCKS = 0x4000 };
typedef struct GsPages {
    u64 bits[GS_PAGES / 64];
} GsPages;

int gsMovieField(const FfxDisplayState *display, unsigned int csr);

/* ---- vif.c, vu1.c ---- */
void vifReset(void);
void vifDma(const FfxDma *transfer);                       /* a transfer on channel VIF0, VIF1 or GIF */
void vifFifo(const void *data, u32 quadwords);             /* more of the chain in the MFIFO */
typedef struct VuStats {
    unsigned long long instructions, programs, different;      /* different: found by VU1_CHECK */
    unsigned long long mapGroups, characterGroups;
    unsigned long long triangles, clipped, characters, shadows, specular;
} VuStats;
extern VuStats vu1Stats;
extern _Alignas(16) u8 vu1Memory[0x4000];
extern int vu1Mode;
void vu1Reset(void);
void vu1Load(u32 address, const void *code, u32 bytes);    /* MPG; address in bytes */
void vu1Start(u32 address, u32 top, u32 itop);             /* in instructions; runs until the E bit */
void vu1Continue(u32 top, u32 itop);
extern u32 vu1Vi[16];                                      /* for tests */
extern float vu1Vf[32][4];

/* ---- gif.c ---- */
extern FILE *gsTrace;
enum { GIF_PATH1, GIF_PATH2, GIF_PATH3 };
void gifReset(void);
u32 gifWrite(int path, const void *data, u32 quadwords);   /* returns how many were used: PATH1 stops after a tag with EOP */
int gifIdle(int path);                                     /* no packet is unfinished */
void frontMarkSolid(void);
void gsDrawSurface(u32 primitive, const void *vertices, u32 count, int perspective);
void gsDrawShadow(u32 primitive, const void *vertices, u32 count, const u32 *colour, int semi);
void gsWriteRegister(u32 reg, u64 value);
void gsStoreImage(u64 bitbltbuf, u64 trxpos, u64 trxreg, void *out, u32 size);
void gsStoreCurrent(void *out, u32 size);                  /* the rectangle of the registers */
void gsTexturePages(const GsState *state, GsPages *pages);  /* adds the pages that a state can read as a texture */
void gsFlush(void);                                        /* hands everything that waits to the module */

/* ---- frontend.c ---- */
extern int gsScale;                                        /* the internal resolution of the module that draws: 1 to FFX_SCALES */
const FfxRenderer *frontModule(void);                      /* 0 while nobody draws */
void frontCount(u32 primitives);
void gsSqueeze(float width);        /* windows on a wide screen, FfxGraphics.squeeze */
int pngWrite(const char *path, const FfxPicture *picture); /* 0 on success */
int pngWritePixels(const char *path, const u32 *pixels, int width, int height, int stride);

/* ---- gs_memory.c ---- */
extern u32 *gsMemory;                                      /* 4 MB: what the program sent, and what was drawn if the pages are read */
u32 gsPixelAddress(u32 psm, u32 bp, u32 bw, u32 x, u32 y);  /* in units of 4 bits */
void gsPagesOf(GsPages *pages, u32 psm, u32 bp, u32 bw, u32 x, u32 y, u32 w, u32 h);      /* adds the pages of a rectangle */
int gsPagesMeet(const GsPages *a, const GsPages *b);
u32 gsReadPixel(u32 psm, u32 bp, u32 bw, u32 x, u32 y);
void gsWritePixel(u32 psm, u32 bp, u32 bw, u32 x, u32 y, u32 value);
int gsBitsPerPixel(u32 psm);                               /* in a transfer; 0 if there is no such format */
int gsKnownFormat(u32 psm);
/* What the display controller does with the registers; uniforms as in shaders/display.comp */
typedef struct GsDisplay {
    int width, height;
    s32 uniforms[32];
} GsDisplay;
void gsDescribeDisplay(GsDisplay *out, const FfxDisplayState *display);
/* A picture for the display from local memory, 0xAABBGGRR. */
void gsReadDisplay(const FfxDisplayState *display, FfxPicture *picture);

/* ---- gs_setup.c ---- */
typedef struct GsVertex {
    s32 x, y;                  /* 12.4, without the offset of the window */
    u32 z;
    u8 rgba[4];
    float s, t, q;
    u16 u, v;
    u8 fog;
} GsVertex;
enum { GS_POINT, GS_LINE, GS_TRIANGLE, GS_SPRITE };
typedef struct GsWindow {
    s32 ofx, ofy;              /* 12.4 */
    int x0, y0, x1, y1;        /* scissor, x1 and y1 excluded */
    int scale;                 /* samples in a row of a pixel, 0 is 1 */
    int snap;                  /* a sprite made narrower: its sides go to whole samples */
} GsWindow;
/* 0 if nothing is left of the primitive */
int gsSetup(GsPrim *out, int kind, const GsVertex *v, int gouraud, const GsState *state, const GsWindow *window);

/* ---- ipu.c ---- */
void ipuReset(void);
u32 ipuCommand(u32 command, u32 *control);
void ipuInput(const void *data, u32 quadwords);
void ipuOutput(void *data, u32 quadwords);

#endif
