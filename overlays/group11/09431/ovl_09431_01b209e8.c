#include "ffx/types.h"
#include "ego_init.h"
#include "p6_short_visit.h"
#include "ffx/model_draw.h"
#include "ovl_resident.h"

/* OpMdDrawReq with plain members: its unions keep the loads behind them in order, retail moves them. */
typedef struct {
    s32 flags;
    void *workBuffer;
    u16 drawId;
    u16 x0A;
    s32 textureOffsets;
    u64 uv;
    u32 color;
    s32 specular;
    void *matrix;
    void *lightColors;
    void *lightPositions;
    void *localMatrix;
    void *viewMatrix;
    void *packet;
    void *points;
    void *normals;
    s32 x40;
    void *secondMatrix;
    u8 pad48[0x20];
} MeshDrawRequest;

extern u8 *g_ego_packet_ptr;
extern float g_ego_world_screen_mtx[4][4];
extern void *g_SgPacketPtr;

void EgoOmd_free(void *msg)
{
}

/* Draws the mesh of an EgoOmd. */
void EgoOmd_visit(EgoShortVisit *visit)
{
    float mtx[4][4];
    MeshDrawRequest request;

    EgoVisitShortChildren(visit);
    if (visit->done & 1) {
        EgoOmd *omd = (EgoOmd *)visit->cur;
        OmdH *mesh = omd->mesh;

        request.flags = 28;
        request.specular = 0;
        request.points = (u8 *)mesh + mesh->va;
        request.drawId = *(u16 *)&mesh->blend;
        request.normals = (u8 *)mesh + mesh->na;
        request.textureOffsets = 0;
        request.workBuffer = g_SgPacketPtr;
        request.color = *(u32 *)&omd->red;
        request.uv = 0;
        request.x40 = 0;
        sceVu0MulMatrix(mtx, g_ego_world_screen_mtx, omd->transform->mA0);

        request.matrix = mtx;
        request.packet = g_ego_packet_ptr;
        request.secondMatrix = 0;
        request.lightColors = mtx;
        request.lightPositions = mtx;
        request.localMatrix = mtx;
        g_ego_packet_ptr = op1_md_draw(mesh, (OpMdDrawReq *)&request);
    }
}
