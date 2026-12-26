/* Overlay 09478: Zanmato, helpers for the particle manager, the damage and the pool of list nodes. */
#include "ffx/types.h"
#include "p8_types.h"

extern P8PppMgr *g_PppCurrentHeapMgr;
extern P8Node g_list_node_pool[1023];
extern u16 g_list_node_free_count;
extern u16 g_list_node_next_index;

extern void _pppAllFreePObject(P8PObj *);
extern int effect_list_remove(P8List *, P8PObj *);
extern P8PObj *effect_list_iter_get(P8List *);
extern void effect_list_iter_next(P8List *);
extern int effect_apply_damage(s32, s32);

s32 particle_mgr_free_all(P8PppMgr *mgr) {
    s32 count = 0;
    P8List *particles = &mgr->list;
    P8PObj *particle;

    particles->links.iter.cur = particles->links.iter.head;
    while ((particle = effect_list_iter_get(particles)) != 0) {
        g_PppCurrentHeapMgr = mgr;
        _pppAllFreePObject(particle);
        count++;
        particle->flags &= 0x7FFF;
        effect_list_remove(particles, particle);
        if (particle == effect_list_iter_get(particles)) {
            effect_list_iter_next(particles);
        }
    }
    return count;
}

T6_LtRes *particle_mgr_get_resource(P8PppMgr *mgr, s32 index) {
    return &mgr->res[index];
}

ShapeAnimation **particle_mgr_get_shape_anim(P8PppMgr *mgr, s32 index) {
    return &mgr->tbl[index];
}

void effect_apply_damage_all(void) {
    effect_apply_damage(-5, 0);
}

void effect_apply_damage_all_no_motion(void) {
    effect_apply_damage(-5, 2);
}

void particle_apply_damage(P8PObj *particle) {
    effect_apply_damage(particle->param.chr, 0);
}

void particle_apply_hit_motion_only(P8PObj *particle) {
    effect_apply_damage(particle->param.chr, 8);
}

void particle_apply_damage_no_motion(P8PObj *particle) {
    effect_apply_damage(particle->param.chr, 2);
}

void effect_list_pool_init(void) {
    P8Node *node = g_list_node_pool;
    s32 i;
    for (i = 0; i < 1023; i++) {
        node->val = 0;
        node++;
    }
    g_list_node_next_index = 0;
    g_list_node_free_count = 1023;
}

u16 effect_list_pool_free_count(void) {
    return g_list_node_free_count;
}

void effect_list_init(P8List *list) {
    list->links.iter.cur = 0;
    list->links.node.next = 0;
    list->links.node.prev = 0;
    list->count = 0;
}
