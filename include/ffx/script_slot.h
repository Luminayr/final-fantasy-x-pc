#ifndef FFX_SCRIPT_SLOT_H
#define FFX_SCRIPT_SLOT_H

#include "ffx/disc_ptr.h"

struct ScriptWork;

/* pppCallSlotCallback dispatches the active particle table by callbackIndex. */
typedef void (*ScriptSlotCallback)(struct ScriptWork *base, int arg);
extern DISC_WORD(ScriptSlotCallback) *g_pppSlotCallbackTable;

/* The part walker passes the caller's context to each live script. */
struct PppMngFull;
typedef void (*PartCallback)(struct ScriptWork *work, void *context);
void pppCallObjectCallbacks(struct PppMngFull *owner, DISC_WORD(PartCallback) *table, void *context);

#endif
