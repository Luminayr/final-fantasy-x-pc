/* Effect 09657 (Thor's Hammer, underwater): the targets as a group; if model 0x1084 is there, it is the centre. */
#define TARGET_GROUP_SPECIAL_CENTER
#define EgoTgts_init EgoTgts_init_special_center
#define ego_chr_get_group_point EgoChr_get_optpos17_thunk
#include "target_group_init.inc.c"
