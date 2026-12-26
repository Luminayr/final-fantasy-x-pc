/* Overlay 09650: Diamond Dust (short), breaks the model of the ice into shards: one for each triangle, thrown away
 * from a point beside it. The break runs from one side to the other. */
#include "common.h"

#include "ovl_resident.h"
#include "ffx/types.h"
#include "externs.h"
#include "scene.h"
#include "ffx/oef2.h"
#include "p8_api.h"
#include "p8_math.h"

typedef struct {
    s16 x, y, z;
} ShardVertex;

void diamond_dust_ice_shards_init(void)
{
    float rotation[16];
    float aim[16];
    float velocity[4];
    float source[4];
    float direction[4];
    DiamondDustWork *work = g_scene_work;
    OmdH *model;
    ShardVertex *vertices;
    ShardVertex *vertex;
    OmdPrimH *prims;
    OmdG3L *triangle;
    s32 i;
    s32 left;
    float minZ;
    float maxZ;
    float spanZ;
    float yaw;
    IceShard *shard;

    model = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_MODELS, 0);
    minZ = 50000.0f;
    maxZ = -50000.0f;
    prims = (OmdPrimH *)((u8 *)model + model->pa);
    vertices = (ShardVertex *)((u8 *)model + model->va);
    left = model->pc;

    /* how far the model reaches along z, by the first corner of each triangle */
    while (left > 0) {
        triangle = (OmdG3L *)(prims + 1);
        if (prims->ptype == OMD_G3L) {
            for (i = 0; i < prims->pc; i++, triangle++) {
                float z;
                vertex = &vertices[triangle->face.v[0]];
                z = (float)vertex->z;
                if (z < minZ) {
                    minZ = z;
                }
                if (z > maxZ) {
                    maxZ = z;
                }
            }
        }
        left -= prims->pc;
        prims = (OmdPrimH *)triangle;
    }

    spanZ = maxZ - minZ;
    /* the point from which the shards are thrown away: 70 units behind, by the yaw of the caster */
    sceVu0UnitMatrix(rotation);
    shard = work->shards;
    sceVu0RotMatrixY(rotation, rotation, work->yaw);
    source[0] = 0.0f;
    source[1] = 0.0f;
    source[2] = 70.0f;
    source[3] = 0.0f;
    sceVu0ApplyMatrix(source, rotation, source);

    /* from the data of the model to the scene: turned round, a hundredth of the size */
    yaw = work->yaw + PI;
    prims = (OmdPrimH *)((u8 *)model + model->pa);
    left = model->pc;
    yaw = wrapped_angle(yaw);

    sceVu0UnitMatrix(rotation);
    rotation[10] = 0.01f;
    rotation[5] = 0.01f;
    rotation[0] = 0.01f;
    sceVu0RotMatrixY(rotation, rotation, yaw);

    while (left > 0) {
        triangle = (OmdG3L *)(prims + 1);
        if (prims->ptype == OMD_G3L) {
            for (i = 0; i < prims->pc; i++, triangle++, shard++) {
                float speed;
                s32 fade;
                vertex = &vertices[triangle->face.v[0]];

                /* at the first corner of the triangle, on the ground */
                shard->pos[0] = (float)vertex->x;
                shard->pos[1] = 0.0f;
                shard->pos[2] = (float)vertex->z;
                shard->pos[3] = 1.0f;
                /* the break runs along z in 10 frames, up to 2 more by chance */
                shard->delay = (s32)(((shard->pos[2] - minZ) / spanZ) * 10.0f) + (rand() % 3);
                sceVu0ApplyMatrix(shard->pos, rotation, shard->pos);
                /* straight away from that point */
                vec3_dir_to_pitch_yaw(direction, source, shard->pos);
                sceVu0UnitMatrix(aim);
                sceVu0RotMatrixY(aim, aim, direction[1]);
                velocity[0] = 0.0f;
                velocity[1] = 0.0f;
                velocity[2] = -(op_random(1.25f) + 1.25f);
                velocity[3] = 1.0f;
                sceVu0ApplyMatrix(velocity, aim, velocity);

                /* turn, light, place in the texture, color and size, all by chance; shards of material 0 are twice as
                 * large */
                shard->angles[0] = 0.0f;
                shard->angles[1] = yaw + op_random(0.31415927410125732f);
                shard->angles[2] = 0.0f;
                shard->lightAngles[0] = op_random(PI);
                shard->lightAngles[1] = op_random(PI);
                shard->lightAngles[2] = op_random(PI);
                shard->lightStep[0] = op_random(0.031415928155183792f);
                shard->lightStep[1] = op_random(0.031415928155183792f);
                shard->lightStep[2] = 0.0f;
                shard->uv[0] = op_random_p(1.0f) + 1.0f;
                shard->uv[1] = op_random_p(1.0f) + 1.0f;
                shard->uvStep[0] = op_random(0.01f);
                shard->uvStep[1] = op_random(0.01f);
                shard->color1 = (rand() % 17) + 0x40;
                shard->color2 = (rand() % 17) + 0x20;
                shard->material = rand() % 3;
                switch (shard->material) {
                case 0:
                    shard->scale[0] = (op_random(0.5f) + 1.0f) * 0.02f * 1.5f;
                    shard->scale[1] = (op_random(0.5f) + 1.0f) * 0.02f * 1.5f;
                    shard->scale[2] = (op_random(0.5f) + 1.0f) * 0.02f * 1.5f;
                    break;
                case 1:
                    shard->scale[0] = (op_random(0.5f) + 1.0f) * 0.01f * 1.5f;
                    shard->scale[1] = (op_random(0.5f) + 1.0f) * 0.01f * 1.5f;
                    shard->scale[2] = (op_random(0.5f) + 1.0f) * 0.01f * 1.5f;
                    break;
                default:
                    shard->scale[0] = (op_random(0.1f) + 1.0f) * 0.01f * 1.5f;
                    shard->scale[1] = (op_random(0.1f) + 1.0f) * 0.01f * 1.5f;
                    shard->scale[2] = (op_random(0.1f) + 1.0f) * 0.01f * 1.5f;
                    break;
                }
                /* turn and flight; the accelerations are a small part of the speeds and slow them down */
                speed = op_random(0.25f) * 1.5f + 0.75f;
                shard->angularVelocity[0] = op_random_p(0.1f) * 1.5f + 0.01f;
                shard->angularVelocity[1] = op_random_p(0.1f) * 1.5f + 0.01f;
                shard->angularVelocity[2] = 0.0f;
                shard->angularVelocity[3] = 0.0f;
                if ((rand() & 1) == 0) {
                    shard->angularVelocity[0] = -shard->angularVelocity[0];
                }
                if ((rand() & 1) == 0) {
                    shard->angularVelocity[1] = -shard->angularVelocity[1];
                }
                shard->angularAccel[0] = shard->angularVelocity[0] * -0.005f * 1.5f;
                shard->angularAccel[1] = shard->angularVelocity[1] * -0.005f * 1.5f;
                shard->angularAccel[2] = 0.0f;
                shard->angularAccel[3] = 0.0f;
                shard->velocity[0] = velocity[0] * speed;
                shard->velocity[1] = -(op_random_p(4.5f) + 0.5f);
                shard->velocity[2] = velocity[2] * speed;
                shard->velocity[3] = 1.0f;
                shard->acceleration[0] = shard->velocity[0] * -0.006f * 1.5f;
                shard->acceleration[1] = shard->velocity[1] * -0.012f * 1.5f;
                shard->acceleration[2] = shard->velocity[2] * -0.006f * 1.5f;
                shard->acceleration[3] = 1.0f;
                /* opaque for 45 to 65 frames, then it fades out in 20 to 30; all that time it shrinks to half its
                 * size */
                shard->tint = rand() % 17;
                shard->hold = (rand() % 21) + 45;
                fade = (rand() % 11) + 20;
                shard->fadeDuration = fade;
                shard->scaleLeft = shard->hold + fade;
                shard->fadeLeft = fade;
                shard->scaleDuration = shard->hold + fade;
            }
        }
        left -= prims->pc;
        prims = (OmdPrimH *)triangle;
    }
}
