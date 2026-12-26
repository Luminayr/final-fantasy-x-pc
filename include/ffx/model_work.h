#ifndef FFX_MODEL_WORK_H
#define FFX_MODEL_WORK_H

/* Copies the models of characters for the effects: functions of op, and Sg_PacketGetPtr. */

#include "common.h"

struct Chr;

void *Sg_PacketGetPtr(void);
void op_mdc_all_make_main(void *buffer, struct Chr *chr, s32 mode, s32 flag, s32 check_mimic, void *work);
void op_mdc_all_make(void *buffer, struct Chr *chr, s32 mode, void *work);
void op_mdc_all_make_delhide(void *buffer, struct Chr *chr, s32 mode, void *work);

#endif
