/* Debug aid: the second pad moves, turns and scales a transform, and the values are printed. */
#include "common.h"

#include "ovl_resident.h"
#include "ovl_globals.h"

extern char g_msg_world_move[];
extern char g_msg_view_move[];
extern char g_msg_lock_move[];
extern char g_msg_pos[];
extern char g_msg_ang[];
extern char g_msg_scl[];

#define DEBUG_PAD_PRINT printf
#include "../../debug_pad_transform.inc.c"
