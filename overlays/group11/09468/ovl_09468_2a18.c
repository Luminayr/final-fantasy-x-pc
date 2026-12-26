#include "ovl_09468_node.h"
#include "ovl_resident.h"


void EgoWotPart_start_scale_lerp(EgoWotPartFade *args) {
    EgoWotPart *part = args->part;
    u16 duration;
    part->startColor.x = (float)part->particle.scale[0] * (1.0f / 4096.0f);
    part->startColor.y = (float)part->particle.scale[1] * (1.0f / 4096.0f);
    part->startColor.z = (float)part->particle.scale[2] * (1.0f / 4096.0f);
    part->startColor.w = (float)part->particle.scale[3] * (1.0f / 4096.0f);
    sceVu0CopyVector(&part->targetColor, args->target);
    duration = args->frames;
    part->duration = duration;
    part->remaining = duration;
    part->flags |= 1U;
}
