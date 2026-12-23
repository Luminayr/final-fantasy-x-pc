/* One function shared by containers 09196, 09645: the includer defines SHARED_FN and SHARED_S*, the overlay symbols it uses, and declares the types and externs. */
static __inline__ void SHARED_FN(void *a, void *b, void *c, void *d, void *e, void *f)
{
    void *m[6];

    void **a0_sp = m;

    m[3] = d;
    m[4] = e;
    m[0] = a;
    m[1] = b;
    m[2] = c;
    m[5] = f;
    SHARED_S1(a0_sp);
}
