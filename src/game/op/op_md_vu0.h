#ifndef FFX_OP_MD_VU0_H
#define FFX_OP_MD_VU0_H

/* Model renderer blocks of op_2B6B50.c. The asm needs the EE layout of ModelRenderScratch; op_md_c.h has the same
 * macros in C, working on its members.
 *
 * Contents, in the order of the file. Each drawer op_md_X has its own drawing loops, one for each kind of face:
 * OP_MD_DRAW_ + drawer + _TRI or _QUAD + _UNTEX or _TEX, and _LIT where the light of the normals is added.
 *   parts of the asm texts       scratchpad offsets, size of a packet, reading the face records
 *   request and colours          OP_MD_COPY_REQUEST, OP_MD_UNPACK_COLOR
 *   op_md_chara_path3            OP_MD_DRAW_TRI_UNLIT, OP_MD_DRAW_TRI_LIT
 *   op_md_ref_nolight            OP_MD_DRAW_ENV_*
 *   op_md_draw_zbuf              OP_MD_DRAW_ZBUF_*
 *   op_md_path3_fog              OP_MD_DRAW_FOG_*
 *   op_md_one8_fog               OP_MD_DRAW_ONE8_FOG_*
 *   op_md_path3_clip             OP_MD_DRAW_CLIP_*
 *   op_md_path3                  OP_MD_DRAW_DIRECT_*
 *   light by normals             OP_MD_LOAD_LIGHT_MATRICES, OP_MD_LIGHT_NORMAL_S16
 *   op_md_prim_ot_fog            OP_MD_DRAW_OT_FOG_*
 *   op_md_one8                   OP_MD_DRAW_ONE8_*
 *   op_md_prim_ot                OP_MD_DRAW_OT_*
 * A block with several users stands with one of them:
 *   vertices to the screen       OP_MD_TRANSFORM_VERTS_DUAL (float) and OP_MD_TRANSFORM_VERTS_S16 (s16): op_md_prim_ot,
 *                                op_md_path3; the first also op_md_ref_nolight, op_md_draw_zbuf, the second op_md_one8
 *                                OP_MD_TRANSFORM_VERTS_S16_FOG: the three drawers with fog, op_md_*_fog
 *   for all drawers              OP_MD_LOAD_CLIP_BOUNDS
 *   for those over PATH3         OP_MD_KICK_STATE, for textured groups in OP_MD_UV_SCROLL_AND_KICK
 *   for op_md_path3_clip         OP_MD_WAIT_GIF_DMA; the others call dmaWaitGif or op_gif_dma_wait
 *   for both op_md_one8          OP_MD_INIT_ONE8_OT, OP_MD_FLUSH_ONE8_OT
 *   for both op_md_prim_ot       OP_MD_WAIT_SPR_DMA, OP_MD_RESTORE_S012
 *
 * The vertices are on the screen before a drawing loop starts. It leaves out a face that is completely outside of the clip bounds,
 * and with MODEL_REQ_CULL_BACK one that shows its back; the comments call the others visible. Only OP_MD_DRAW_CLIP_* cuts faces. */
#include "vu0.h"
#include "op_md_scratch.h"
#include "ffx/model_draw.h"

#include "op_md_c.h"

#endif
