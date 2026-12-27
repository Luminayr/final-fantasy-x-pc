#ifndef FFX_ATEL_DBG_H
#define FFX_ATEL_DBG_H

/* Embedded ATEL remote debug server (localhost TCP, line-delimited JSON).
 * Kept strictly C89-compatible so ATEL game sources can include it directly.
 * OFF by default (ffxAtelDbgActive == 0) for zero overhead in normal runs. */

struct Actor;
struct ActorBind;

extern int ffxAtelDbgActive;

int ffxAtelDbgInit(int port);
void ffxAtelDbgShutdown(void);
void ffxAtelDbgVsync(void);
void ffxAtelDbgBeforeOp(struct Actor *a, struct ActorBind *bind, unsigned int op, unsigned int arg);

#endif /* FFX_ATEL_DBG_H */
