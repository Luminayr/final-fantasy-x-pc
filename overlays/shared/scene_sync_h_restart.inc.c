/* Shared: calls TkRestartSyncH and returns the result of effect_sync_h_flush_get. */
#include "common.h"

int effect_sync_h_flush_get(void);
int TkRestartSyncH(int);

int scene_sync_h_restart(void)
{
    int result = effect_sync_h_flush_get();
    TkRestartSyncH(2);
    return result;
}
