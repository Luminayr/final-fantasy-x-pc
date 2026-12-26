#ifndef FFX_MDC_MODEL_H
#define FFX_MDC_MODEL_H

/* Models of characters copied for the effects (MDC): entries, header, transfer queue. */

#include "common.h"

/* One entry per model exported by op_mdc_all_make_main or opus_mdc_make_mimic. */
typedef struct MdcModelEntry {
    EE_PTR(u8) pkt;
    EE_PTR(void) mat;
    u16 flags;
    u16 model_idx;
    u32 padC;
} MdcModelEntry;

/* Character effect packets expose an OMD header after construction. */
static inline struct OmdH *mdcModel(const MdcModelEntry *entry)
{
    return (struct OmdH *)EE_GET(u8 *, entry->pkt);
}

typedef struct MdcHdr {
    EE_PTR(struct Chr) chr;
    u16 count;
    u8 mode;
    u8 pad7[9];
    MdcModelEntry entries[0];
} MdcHdr;

typedef struct MdcTransferCue {
    struct Chr *chr;
    MdcHdr *model;
    u8 pad08[8];
} MdcTransferCue;

enum { MDC_TRANSFER_COUNT = 8 };
extern MdcTransferCue g_OpMdcTransferCues[MDC_TRANSFER_COUNT];
void op_mdc_mem_transfer_cue_free(struct Chr *chr);

u8 *opus_hd_ptr_get(const MdcHdr *model, s32 index);

#endif
