#ifndef FFX_IOP_H
#define FFX_IOP_H

/* Internal interface of port/sound. See docs/SOUND.md. */
#include "common.h"
#include "ffx/types.h"

enum { IOP_RAM = 0x200000, IOP_CLOCK = 36864000, SPU_RATE = 48000, SAMPLE_CYCLES = IOP_CLOCK / SPU_RATE };
enum { IRQ_SPU = 9, IRQ_DMA4 = 36, IRQ_DMA7 = 40 };

/* iop.c: the processor, and what its kernel and libraries did */
extern _Alignas(16) u8 iopRam[IOP_RAM];
int iopBoot(void);             /* loads and starts the two modules from the disc; 0 on success */
void iopStep(void);            /* the time of one sample passes */
void iopInterrupt(int irq);    /* requested by the hardware; the handler runs in the next step */
/* Starts a remote procedure call; 0 on success. When iopDone says so, the answer is at receive. One at a time for each server */
int iopCall(u32 server, int command, const void *send, int sendSize, void *receive, int receiveSize);
int iopDone(u32 server);
void iopReport(void);
u32 iopIoChecksum(void);
u32 spuMemoryChecksum(void);
u32 spuRegisterChecksum(void);

/* spu2.c: the sound chip and its two DMA channels */
void spuReset(void);
u16 spuRead(u32 offset);                    /* registers from 0x1F900000 */
void spuWrite(u32 offset, u16 value);
void spuDmaStart(int core, u32 address, u32 bytes, int fromMemory);
void spuDmaStop(int core);
u32 spuDmaAddress(int core);                /* where the running transfer is */
int spuDmaBusy(int core);
void spuSample(s16 out[2]);                 /* the time of one sample passes */

#endif
