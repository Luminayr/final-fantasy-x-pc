#ifndef FFX_09558_MODEL_NODE_H
#define FFX_09558_MODEL_NODE_H

#include "ffx/model_draw_types.h"
#include "ffx/mdc_model.h"
#include "ffx/oef2.h"
#include "p6_overlay.h"
#include "ego_init.h"
#include "scene_translation.h"
#include "p6_attach.h"
#include "p6_visit.h"

typedef struct {
    EgoNode node;
    u8 pad1C[4];
    float matrix[4][4];
    u32 tex0[2];                /* GS TEX0 of the texture, see EgoChrOvr_set_mode */
    EgoChr *source;
    EgoStdMat *transform;
    EgoVec *light;
    Oef2Texture *texture;
    MdcHdr *model;
    u32 color;
    u8 baseLevel, lightLevel;
    u8 pad82[2];
    float fogEdgeY, fogBlendHeight, fogEdgeYGoal, fogEdgeYStep; /* no reader here, see the EgoChrOvr of 09341 */
    float progress, step;
    u32 clutData;
    u16 clutAddress, clutSize16;
    u16 flags, mode, rampWidth;
    s16 delay;
    u8 clutFormat;
    u8 padAD[3];
} CharacterDraw;

enum { RESTORE_CHARACTER = 0x10 };

typedef struct {
    CharacterDraw *draw;
    EgoNode *parent;
    EgoChr *source;
    EgoStdMat *transform;
    EgoVec *light;
    Oef2Texture *texture;
} CharacterInit;

typedef struct {
    CharacterDraw *draw;
    MdcHdr *buffer;
    s32 size;
    s32 imageAddress, clutAddress; /* in words, 64 times the base; not read here */
    s32 mode;
    void *work;
    s32 hide;                   /* leave out the hidden parts */
} ModelBuild;

/* Glowing copy of the character. It takes his place: he himself is not drawn meanwhile. */
typedef struct {
    EgoTask task;
    u32 state;
    s32 timer, pulses;
    EgoChr *source;
    u8 pad28[8];
    CharacterDraw draw;
    SceneTranslation light;
} CharacterEffect;

/* Mesh of the effect file, see OmdH. */
typedef struct {
    u8 pad00[8];
    s32 positions, normals;     /* offsets from the start of the mesh */
    u8 pad10[6];
    u16 drawId;
} MeshData;

/* EgoOmd as the runtime sees it, with the color as one word. */
typedef struct {
    EgoNode node;
    EgoStdMat *transform;
    MeshData *mesh;
    u32 color;
} MeshDraw;

typedef struct {
    MeshDraw *draw;
    EgoNode *parent;
    EgoStdMat *transform;
    MeshData *mesh;
} MeshInit;

/* The model of one needle in front of Mindy. Its place is set once at the start; the task only fades it out. */
typedef struct {
    EgoTask task;
    u32 state;
    s32 timer;
    EgoStdMat transform;
    EgoVec position;
    EgoVec scale;
    EgoOmd draw;
} MeshEffect;

void passado_needle_mesh_task(EgoTaskCall *);
void passado_needle_mesh_start(MeshEffect *, EgoStdMat *, EgoVec *);
void EgoChr_set_draw_en_effect(void *);
void passado_chr_glow_task(EgoTaskCall *);
void EgoChrOvr_restore_chr(CharacterDraw **);
void EgoChrOvr_build_mdc(ModelBuild *);
void EgoChrOvr_init(CharacterInit *);
s32 EgoChrOvr_cleanup_norm(CharacterDraw **);
s32 Ch_TextureSetImageBase(struct Chr *, s32, s32);
s32 Ch_TextureSetClutBase(struct Chr *, s32, s32);
s32 Ch_SetCalcNorm(struct Chr *, s32);

/* 0 sets the flag of Ch_DrawEnEffect for the character, 1 clears it. */
static __inline__ void ego_chr_set_draw_en_effect(EgoChr *chr, s32 off)
{
    struct {
        void *chr; /* as EgoChr * EgoChrOvr_init differs in 19 instructions */
        s32 off;
    } args;
    args.chr = chr;
    args.off = off;
    EgoChr_set_draw_en_effect(&args);
}

/* Draws the character a second time with `texture`; `light` is the position of the light. */
static __inline__ void ego_chr_ovr_init(CharacterDraw *draw, EgoNode *parent, EgoChr *source, EgoStdMat *transform,
                                        EgoVec *light, Oef2Texture *texture)
{
    CharacterInit args;
    args.draw = draw;
    args.parent = parent;
    args.source = source;
    args.transform = transform;
    args.light = light;
    args.texture = texture;
    EgoChrOvr_init(&args);
}

/* Builds the packets of the model in `buffer`; `work` is scratch memory. */
static __inline__ void ego_chr_ovr_build_mdc(CharacterDraw *draw, MdcHdr *buffer, s32 size, s32 imageAddress,
                                             s32 clutAddress, s32 mode, void *work, s32 hide)
{
    ModelBuild args;
    args.draw = draw;
    args.buffer = buffer;
    args.size = size;
    args.imageAddress = imageAddress;
    args.clutAddress = clutAddress;
    args.mode = mode;
    args.work = work;
    args.hide = hide;
    EgoChrOvr_build_mdc(&args);
}

static __inline__ void ego_chr_ovr_cleanup_norm(CharacterDraw *draw)
{
    CharacterDraw *arg = draw;
    EgoChrOvr_cleanup_norm(&arg);
}

static __inline__ void ego_chr_ovr_restore_chr(CharacterDraw *draw)
{
    CharacterDraw *arg = draw;
    EgoChrOvr_restore_chr(&arg);
}

#endif
