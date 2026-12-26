/* Disc-free register tests. The IO processor only supplies RAM and records interrupt requests. */
#include "iop.h"
#include <stdio.h>

_Alignas(16) u8 iopRam[IOP_RAM];
static int irqs;

void iopInterrupt(int irq)
{
    if (irq == IRQ_SPU) {
        irqs++;
    }
}

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main(void)
{
    s16 out[2];

    spuReset();
    spuWrite(0x19E, 0x3000);
    spuWrite(0x59E, 0x3001);
    spuWrite(0x1AA, 0x3000);
    spuWrite(0x1AC, 123);
    CHECK(!irqs);
    spuWrite(0x19A, 0x40);
    spuWrite(0x59A, 0x40);
    spuWrite(0x5AA, 0x3000);
    CHECK(spuRead(0x5AC) == 123 && irqs == 1 && spuRead(0x7C2) == 4);
    spuWrite(0x5AC, 456);
    CHECK(irqs == 2 && spuRead(0x7C2) == 12);
    spuWrite(0x1AA, 0x3000);
    spuDmaStart(0, 0, 4, 1);
    CHECK(irqs == 2);
    spuWrite(0x19A, 0);
    CHECK(spuRead(0x7C2) == 8);
    spuWrite(0x19A, 0x40);
    spuWrite(0x1AA, 0x2FFF);
    spuDmaStart(0, 0, 4, 1);
    CHECK(irqs == 3 && spuRead(0x7C2) == 12);

    spuReset();
    spuWrite(0x19E, 0x3007);
    spuWrite(0x19A, 0x40);
    spuWrite(0x5C2, 0x3000);
    spuWrite(0x5A0, 1);
    CHECK(irqs == 4 && spuRead(0x7C2) == 4);
    spuWrite(0x59E, 0x800);
    spuWrite(0x59A, 0x40);
    spuSample(out);
    CHECK(irqs == 5 && spuRead(0x7C2) == 12);
    return 0;
}
