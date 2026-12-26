#ifndef FFX_09622_EGO_CHR_OVR_H
#define FFX_09622_EGO_CHR_OVR_H

#include "chr_ovr_tex_modes.h"
#include "ego_init.h"
#include "ffx/oef2.h"

/* The model of a character, drawn a second time over it. */
typedef struct EgoChrOvr {
    EgoNode node;
    u8 pad1C[4];
    EgoFloat4 matrix[4];        /* 0x20 local matrix of the parts for the reflection */
    u32 tex0[2];                /* 0x60 GS TEX0 of the texture, see EgoChrOvr_set_tex_mode */
    EgoChr *source;             /* 0x68 */
    EgoStdMat *transform;       /* 0x6C */
    Oef2Texture *texture;       /* 0x70 */
    void *model;                /* 0x74 parts, see EgoChrOvr_build_mdc */
    u32 color;                  /* 0x78 red, green, blue and alpha as bytes, 0x80 = unchanged */
    float fogEdgeY;             /* 0x7C height where the fog begins; the fields of the fog have no reader here, see 09341 */
    float fogBlendHeight;       /* 0x80 height range to full fog */
    float fogEdgeYGoal, fogEdgeYStep; /* 0x84 */
    float alphaFade, alphaRate; /* 0x8C */
    u32 clutData;               /* 0x94 palette of the fog, see EgoChrOvr_set_blend_params */
    int offsetU, offsetV;       /* 0x98 of the texture, 16.16 */
    u16 clutAddress, clutSize16; /* 0xA0 */
    u16 flags;                  /* 0xA4 2: CHR_OVR_LOAD_TEXTURE, 4: the fog moves, 8: alpha fade,
                                 * 0x10: remove after the next draw */
    u16 texMode;                /* 0xA6 */
    u16 rampWidth;              /* 0xA8 see EgoChrOvr_start_alpha_fade */
    s16 delay;                  /* 0xAA frames until it is drawn */
    u8 clutFormat;              /* 0xAC */
} EgoChrOvr;

/* The texture of the character has to go to video memory first, as in 09470; the drawing here does not test it. */
enum { CHR_OVR_LOAD_TEXTURE = 2 };


#endif
