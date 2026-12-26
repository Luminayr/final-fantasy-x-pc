#ifndef MESH_BANKS_H
#define MESH_BANKS_H

/* The packets of the mesh renderers (draw_two_pass_mesh.inc.c and its sisters). They are built in two banks of the
 * scratchpad: while the DMA controller sends one to the GIF, the CPU fills the other. A bank is one DMA END tag and
 * behind it up to PACKET_TRIANGLES triangles of TRIANGLE_QWC quadwords; the tags and the colours that never change
 * are written once, before the first triangle. The renderer defines the two numbers and SETUP_QWC, the size of a
 * packet with settings in front of the banks (0 without one).
 * The MESH_BANK_* are plain blocks that change the variables of the renderer: p the place of the next quadword,
 * packet the bank being filled, used its triangles, side its number. */
#include "ffx/dma_channel.h"
#include "ffx/gs_values.h"
#include "ovl_qword.h"

#define TRIANGLE_BANK(side) SCRATCHPAD_BANK_AT(side, SETUP_QWC)

/* The tag for a full bank at p */
#define MESH_BANK_BEGIN(p) \
    { \
        (p)->q = 0; \
        (p)->w[0] = DMA_TAG_END(PACKET_TRIANGLES * TRIANGLE_QWC); \
        (p)++; \
    }

/* Sends a full bank and goes to the other one */
#define MESH_BANK_SEND_FULL(channel, packet, p, used, side) \
    { \
        sceGsSyncPath(0, 0); \
        sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(packet)); \
        (used) = 0; \
        (side) ^= 1; \
        (p) = TRIANGLE_BANK(side); \
        (packet) = (p); \
        MESH_BANK_BEGIN(p); \
    }

/* The same at the end of a group, for the triangles that are there */
#define MESH_BANK_SEND_REST(channel, packet, p, used, side) \
    { \
        (packet)->q = 0; \
        (packet)->w[0] = DMA_TAG_END((used) * TRIANGLE_QWC); \
        (used) = 0; \
        sceGsSyncPath(0, 0); \
        sceDmaSend(channel, DMA_SCRATCHPAD_CHAIN(packet)); \
        (side) ^= 1; \
        (p) = TRIANGLE_BANK(side); \
        (packet) = (p); \
        MESH_BANK_BEGIN(p); \
    }

#endif
