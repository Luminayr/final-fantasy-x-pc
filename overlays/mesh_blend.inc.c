/* The weights of the two passes of draw_two_pass_mesh.inc.c when Shiva appears (09206, 09630): the texture by the
 * normals comes in during 160 frames, stays for 110, and gives way to the lit model in 32. The includer declares what
 * is used here. */
static inline void advance_mesh_blend(MeshSceneWork *work)
{
    switch (work->blend.stage) {
    case MESH_BLEND_FADES_IN:
        {
            s32 fadeInFrames = 160;
            work->blend.remaining--;
            work->blend.overlayWeight = ((fadeInFrames - work->blend.remaining) * 128) / fadeInFrames;
            if (work->blend.remaining == 0) {
                s32 holdFrames = 110;
                s32 fullWeight = 128;
                work->blend.stage = MESH_BLEND_HOLDS;
                work->blend.overlayWeight = fullWeight;
                work->blend.remaining = holdFrames;
                work->blend.finalWeight = 0;
            }
        }
        break;
    case MESH_BLEND_HOLDS:
        work->blend.remaining--;
        if (work->blend.remaining == 0) {
            work->blend.remaining = 32;
            work->blend.stage = MESH_BLEND_CROSSFADES;
        }
        break;
    case MESH_BLEND_CROSSFADES:
        {
            s32 crossfadeFrames = 32;
            s32 fadeOutFrames = 32;
            work->blend.remaining--;
            work->blend.finalWeight = ((crossfadeFrames - work->blend.remaining) * 128) / crossfadeFrames;
            work->blend.overlayWeight = (work->blend.remaining * 128) / fadeOutFrames;
            if (work->blend.remaining == 0) {
                work->blend.stage = MESH_BLEND_DONE;
                work->blend.overlayWeight = 0;
                work->blend.finalWeight = 128;
            }
        }
        break;
    }
}
