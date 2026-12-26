/* Character model functions that the original has in assembly only (0x100108 to 0x1002F0, Ch_Model*Packet). Read from the
 * instructions; see "Functions written from the assembly" in docs/PLATFORM.md. */
#include "platform.h"
#include "game_libc.h"
#include "ffx/chr_cmd.h"
#include "ffx/funcs_chr.h"
#include "ffx/funcs_battle.h"
#include "ffx/funcs_misc.h"
#include "ffx/funcs_op.h"
#include "ffx/funcs_yi.h"
#include "ffx/yi_snd_req.h"
#include "game_libc_end.h"
#include <string.h>

enum { MODEL_HEAP = 6 };
#define FLAG_PURGED (1LL << 37)
#define FLAG_CREATED (1LL << 43)

/* ChrSlotData as the file has it from version 0x1314 on, and before 0x831 */
typedef struct ModelFile {
    u16 boneIndex, h2, vertexCount, partCount;
    u32 positions, normals, parts;      /* s16[3] each */
    u8 pad14[2];
    u16 normalCount, meshCount;
    u8 pad1A[2];
    u32 meshes;                         /* MeshFile[meshCount] */
    u8 pad20[8];
} ModelFile;

typedef struct MeshFile {
    u8 pad00[8];
    u32 w08, w0C;
    u8 pad10[3];
    s8 extra;
    u32 w14;
    u8 pad18[4];
    s16 count;
    u8 pad1E[2];
    u32 w20;
} MeshFile;

_Static_assert(sizeof(ModelFile) == 0x28 && sizeof(MeshFile) == 0x24, "file layout");

void SG_InitBoneIdentity(ChrSlot *slot)
{
    slot->parent = 0;
    sceVu0UnitMatrix(slot->baseMatrix);
    sceVu0UnitMatrix(slot->matrix10);
    memset(slot->rotation, 0, (u8 *)slot->scale - (u8 *)slot->rotation);
    slot->scale[0] = slot->scale[1] = slot->scale[2] = slot->f11C = 1.0f;
}

ChrSlotData *Ch_ModelGetData(int i, int base, int version)
{
    return DISC_PTR(ChrSlotData, (u32)base + i * (version >= 0x831 && version < 0x1314 ? 0x18 : 0x28));
}

static void move(u32 *address, u32 diff)
{
    if (*address != 0) {
        *address += diff;
    }
}

/* Turns the addresses of a model file into addresses of where it lies now. */
void Ch_ModelDataMapping(ChrHdr *hdr)
{
    u32 *base = (u32 *)hdr, diff = DISC_ADDR(hdr) - *base, *materials;
    int i, k;

    if (diff == 0) {
        return;
    }
    hdr->models += diff;
    hdr->boneInit += diff;
    move(&hdr->positionEnvelopes, diff);
    move(&hdr->normalEnvelopes, diff);
    hdr->materials += diff;
    move((u32 *)((u8 *)hdr + 0x30), diff);
    *base = DISC_ADDR(hdr);
    for (i = 0; i < hdr->modelCount; i++) {
        ModelFile *model = (ModelFile *)Ch_ModelGetData(i, hdr->models, hdr->version);
        ChrModelPart *part;
        MeshFile *mesh;

        model->positions += diff;
        model->normals += diff;
        model->parts += diff;
        part = DISC_PTR(ChrModelPart, model->parts);
        for (k = 0; k < model->partCount; k++) {
            part[k].data += diff;
        }
        model->meshes += diff;
        mesh = DISC_PTR(MeshFile, model->meshes);
        for (k = 0; k < model->meshCount; k++) {
            mesh[k].w0C += diff;
            mesh[k].w08 += diff;
            move(&mesh[k].w14, diff);
            move(&mesh[k].w20, diff);
        }
    }
    materials = DISC_PTR(u32, hdr->materials);
    for (i = 0; i < *(u16 *)hdr->pad0C; i++) {
        materials[i] += diff;
    }
    if (hdr->positionEnvelopes != 0) {
        for (i = 0; i < hdr->envelopeCount; i++) {
            DISC_PTR(ChrNormEntry, hdr->positionEnvelopes)[i].records += diff;
        }
    }
    if (hdr->normalEnvelopes != 0) {
        for (i = 0; i < *(u16 *)hdr->pad20; i++) {
            move(&DISC_PTR(ChrNormEntry, hdr->normalEnvelopes)[i].records, diff);
        }
    }
}

static int release(void **block)
{
    int size = *block ? Sg_MemGetSize(*block) : 0;

    if (*block) {
        user_free(*block, MODEL_HEAP);
        *block = 0;
    }
    return size;
}

/* Frees the unpacked vertices of a model that is not shown. Returns the bytes gained. */
int Ch_ModelPurgePacket(Chr *chr, int all)
{
    int i, size = 0;

    if (chr->flags.raw & FLAG_PURGED) {
        return 0;
    }
    chr->flags.raw |= FLAG_PURGED;
    for (i = 0; i < chr->hdr->modelCount; i++) {
        size += release((void **)&chr->ents[i].positions);
        size += release((void **)&chr->ents[i].normals);
        if (all > 0) {
            size += release(&chr->ents[i].work0C);
        }
    }
    Ch_MemMoveSetTrigger();
    return size;
}

static void *allocate(int size, int line, const char *format, const Chr *chr, int index)
{
    void *block = user_malloc(size, MODEL_HEAP, (const char *)g_ChrEmptyString, line);
    char name[64];

    ffx_sprintf(name, format, chr->name);
    Sg_MemSetStr(block, (u8 *)name, index);
    Sg_MemSetType(block, 1);
    return block;
}

static void unpack(Vec4 *to, u32 address, int count)
{
    const s16 *from = DISC_PTR(s16, address);
    float *f = (float *)to;
    int i;

    for (i = 0; i < count; i++, f += 4, from += 3) {
        f[0] = from[0];
        f[1] = from[1];
        f[2] = from[2];
        f[3] = 1.0f;
    }
}

/* Unpacks the vertices and normals of a model and allocates the work areas of its cloth. */
void Ch_ModelCreatePacket(Chr *chr)
{
    int i, k, created = 0;

    chr->flags.raw |= FLAG_CREATED;
    for (i = 0; i < chr->hdr->modelCount; i++) {
        ChrEnt *ent = &chr->ents[i];
        const ModelFile *model = (const ModelFile *)ent->data;

        if (!ent->positions) {
            ent->positions = allocate(model->vertexCount * 16, 0xA5, EE_ADDR(0x568F08), chr, i);
            unpack(ent->positions, model->positions, model->vertexCount);
        }
        if (!ent->normals) {
            ent->normals = allocate(model->normalCount * 16, 0xB3, EE_ADDR(0x568F10), chr, i);
            unpack(ent->normals, model->normals, model->normalCount);
            for (k = 0; k < model->normalCount; k++) {
                sceVu0Normalize(&ent->normals[k], &ent->normals[k]);
            }
        }
        if (!ent->work0C && model->meshCount) {
            const MeshFile *mesh = DISC_PTR(MeshFile, model->meshes);
            int total = 0;

            for (k = 0; k < model->meshCount; k++) {
                total += mesh[k].count + mesh[k].extra;
            }
            *(s32 *)ent->pad10 = total;
            ent->work0C = allocate(total * 0x30, 0xC8, EE_ADDR(0x568F18), chr, i);
            created = 1;
        }
    }
    if ((chr->flags.raw & FLAG_PURGED) && created) {
        Ch_ClothReset(chr);
    }
    chr->flags.raw &= ~(FLAG_CREATED | FLAG_PURGED);
}
