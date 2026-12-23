#ifndef OVL_09533_EXTERNS_H
#define OVL_09533_EXTERNS_H

/* Shared extern declarations for overlay container 09533. */
extern unsigned char D_01B00C80;
extern float vec3_normalize_len(float *);
extern void anim_particle_pool_init(void *, void *, int);
extern void anim_particle_pool_update(void *);
extern void *anim_particle_pool_draw(void *, void *, void *, float);
extern void anim_particle_pool_set_forces(void *, void *, float, float);

#endif /* OVL_09533_EXTERNS_H */
