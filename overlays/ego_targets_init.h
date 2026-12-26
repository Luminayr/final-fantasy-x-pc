#ifndef FFX_EGO_TARGETS_INIT_H
#define FFX_EGO_TARGETS_INIT_H

/* Both keep the effect id and create the root transform. The first one also looks up the caster and the targets with
 * their places. */
void ego_targets_init_battle(int id);
void ego_targets_init_simple(int id);

#endif
