/* One function shared by containers 09196, 09645: the includer defines SHARED_FN and SHARED_S*, the overlay symbols it uses, and declares the types and externs. */
static __inline__ void SHARED_FN(void *a, void *b, s32 *dst, s32 val)
{
    void *m[2];

    m[1] = b;

    m[0] = a;

    *dst = val;
    SHARED_S1(m);
}
