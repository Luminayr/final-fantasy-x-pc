/* Effect 09558 (Passado): starts the glowing copy of Mindy, with a light where the needles come from. */
#include "ffx/oef2.h"
#include "scene.h"
#include "passado_steps.h"
#include "ovl_resident.h"
#include "externs.h"

void passado_chr_glow_start(CharacterEffect *glow, EgoChr *source, EgoStdMat *transform, MdcHdr *buffer, s32 size)
{
    ego_task_init(&glow->task, passado_chr_glow_task, glow);
    ego_task_push_back(&g_task_tag, &glow->task);

    ego_rt_pos2_init(&glow->light, &g_scene_root, transform);
    glow->light.translation[0] = (1.0f / transform->n2->v.w) * 0.0f;
    glow->light.translation[1] = (1.0f / transform->n2->v.w) * -4.5f;
    glow->light.translation[2] = (1.0f / transform->n2->v.w) * -3.2f;
    ego_chr_ovr_init(&glow->draw, &g_scene_root, source, transform, &glow->light.node,
                     op_oef2_a_get(g_effect_oef2, OEF2_TABLE_TEXTURES, PASSADO_TEXTURE_GLOW));
    ego_chr_ovr_build_mdc(&glow->draw, buffer, size, 0xF0000, 0xBB800, 2, g_SgPacketPtr, 1);
    glow->source = source;
    glow->state = PASSADO_GLOW_DIM;
}
