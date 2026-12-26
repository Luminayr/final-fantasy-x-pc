#ifndef OVL_09470_CHR_OVR_H
#define OVL_09470_CHR_OVR_H

#include "ego_init.h"
#include "ffx/mdc_model.h"

/* Second drawing of a character: the model again, with a texture that covers it below a height. */
typedef struct EgoChrOvr {
    EgoNode node;
    u8 pad1C[0x64];
    u32 tex0[2];                /* 0x80 GS TEX0 of the texture */
    EgoChr *source;             /* 0x88 */
    EgoStdMat *transform;       /* 0x8C */
    MdcHdr *model;              /* 0x90 */
    float height;               /* 0x94 where the texture starts, in units of the model; y points down */
    float blend;                /* 0x98 it fades in from there to this much lower */
    u8 pad9C[0x18];
    u16 flags;                  /* 0xB4 */
    u16 mode;                   /* 0xB6 */
    u16 rampWidth;
    s16 delay;                  /* 0xBA frames before it is drawn */
    u8 padBC[4];
} EgoChrOvr;

enum {
    CHR_OVR_ENABLED = 1,
    CHR_OVR_LOAD_TEXTURE = 2,   /* the texture of the character goes to video memory first */
    CHR_OVR_DONE = 0x10         /* detach and free after the next drawing */
};

/* Matrix with the scale of the character. */
typedef struct EgoChrMat {
    EgoStdMat base;
} EgoChrMat;

typedef struct {
    EgoChrOvr *ovr;
    EgoNode *parent;
    EgoChr *source;
    EgoStdMat *transform;
} EgoChrOvrInit;

typedef struct {
    EgoChrOvr *ovr;
    MdcHdr *buffer;
    s32 size;                   /* of the buffer; receives the size of the model */
    u32 imageBase, clutBase;    /* in video memory, in words of 32 bits */
    s32 mode;
    s32 i18;                    /* EgoChrOvr_build_mdc does not read it */
    s32 deleteHidden;
} EgoChrOvrBuild;

extern void EgoChr_set_draw_en_effect(void *);
extern void EgoChrOvr_init(EgoChrOvrInit *);
extern void EgoChrOvr_build_mdc(EgoChrOvrBuild *);
extern void EgoChrOvr_enable(EgoChrOvr **);
extern void EgoChrOvr_restore_chr(EgoChrOvr **);
extern int EgoChrOvr_cleanup(EgoChrOvr **);
extern void EgoChrMat_init(void *);

/* The model itself stays hidden while the effect draws it. */
static __inline__ void ego_chr_set_draw_en_effect(EgoChr *chr, int enable)
{
    struct { void *chr; int enable; } args; /* as EgoChr * EgoChrOvr_init differs in 9 instructions */
    args.chr = chr;
    args.enable = enable;
    EgoChr_set_draw_en_effect(&args);
}

static __inline__ void ego_chr_ovr_init(EgoChrOvr *ovr, EgoNode *parent, EgoChr *source, EgoStdMat *transform)
{
    EgoChrOvrInit args;
    args.ovr = ovr;
    args.parent = parent;
    args.source = source;
    args.transform = transform;
    EgoChrOvr_init(&args);
}

static __inline__ void ego_chr_ovr_build_mdc(EgoChrOvr *ovr, MdcHdr *buffer, s32 size, u32 imageBase, u32 clutBase,
                                             s32 mode, s32 i18, s32 deleteHidden)
{
    EgoChrOvrBuild args;
    args.ovr = ovr;
    args.buffer = buffer;
    args.size = size;
    args.imageBase = imageBase;
    args.clutBase = clutBase;
    args.mode = mode;
    args.i18 = i18;
    args.deleteHidden = deleteHidden;
    EgoChrOvr_build_mdc(&args);
}

static __inline__ void ego_chr_ovr_enable(EgoChrOvr *ovr)
{
    EgoChrOvr *arg = ovr;
    EgoChrOvr_enable(&arg);
}

static __inline__ void ego_chr_ovr_restore_chr(EgoChrOvr *ovr)
{
    EgoChrOvr *arg = ovr;
    EgoChrOvr_restore_chr(&arg);
}

static __inline__ void ego_chr_ovr_cleanup(EgoChrOvr *ovr)
{
    EgoChrOvr *arg = ovr;
    EgoChrOvr_cleanup(&arg);
}

static __inline__ void ego_chr_mat_init(EgoChrMat *mat, EgoNode *parent, EgoStdMat *parentMat, EgoVec *position,
                                        EgoIVec *rotation, EgoVec *scale)
{
    struct {
        EgoChrMat *mat;
        EgoNode *parent;
        EgoStdMat *parentMat;
        EgoVec *position;
        EgoIVec *rotation;
        EgoVec *scale;
    } args;
    args.mat = mat;
    args.parent = parent;
    args.parentMat = parentMat;
    args.position = position;
    args.rotation = rotation;
    args.scale = scale;
    EgoChrMat_init(&args);
}

#endif
