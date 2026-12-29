#ifndef FFX_PPP_REFRACT_VU0_H
#define FFX_PPP_REFRACT_VU0_H

/*
 * Reconstructed VU0 refraction-shader macros for pppRefract_BuildPackets (pppMaterial.c).
 * Raw .word encodings are VU0 instructions ee-as 2.9 cannot encode (vclipw with a partial dest field, vsqrt Q);
 * each carries its mnemonic in a comment.
 */


/* The same two operations in C. Register use as in the asm: $vf1/$vf2 projection (x, y and w factors / z row),
 * $vf4 = (4096, 4096, 1/1024), $vf5-$vf10 packet constants, $vf12 = texture origin, $vf13 = projection scale * strength,
 * $vf15 = last texture coordinate, $vf16-$vf19 view matrix, $vf23 colour scale. */
static inline void PPP_REFRACT_INIT_VU0(const void *proj_mtx, const void *view_mtx, const void *req, const void *spr,
                                        const void *col0, const void *col1)
{
    const Vu0Vec *proj = proj_mtx, *w = spr;
    Vu0Vec *vf = vu0_regs.vf;
    float strength = vu0m_load((const u8 *)req + 0x20).f[0];

    vf[1] = vu0m_load(&proj[3]);
    vf[1].f[0] = vu0m_load(&proj[0]).f[0];
    vf[1].f[1] = vu0m_load(&proj[1]).f[1];
    vf[2] = vu0m_load(&proj[2]);
    vu0m_load4(&vf[16], view_mtx);
    vf[13].f[0] = vf[1].f[0] * strength;
    vf[13].f[1] = vf[1].f[1] * strength;
    vf[5] = vu0m_load(&w[0]);
    vf[6] = vu0m_load(&w[1]);
    vf[8] = vu0m_load(&w[3]);
    vf[10] = vu0m_load(&w[5]);
    vf[4] = vu0m_vec(4096.0f, 4096.0f, 1.0f / 1024.0f, 1.0f);
    vf[12] = vu0m_itofv(vu0m_load(&w[12]), 4, 4);
    vf[23] = vu0m_load(col0);
    vf[24] = vu0m_load(col1);
}

/* returns 0xC0 (nothing written) if a vertex is off screen, else 0 */
static inline s32 pppRefractDrawTri(u8 *spr, u8 *pkt, int use_cache, int read_cache, int refract_mode, void *cache_ptr)
{
    static const u16 colorAt[3] = { 0x60, 0x90, 0xC0 }, posAt[3] = { 0x70, 0xA0, 0xD0 }, uvAt[3] = { 0x50, 0x80, 0xB0 };
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec view[3], screen[3], n, v;
    float z;
    int i;

    for (i = 0; i < 3; i++) {
        v = vu0m_itofv(vu0m_load(spr + 0x60 + i * 0x10), 0, 4);
        n = vu0m_xform(&vf[16], v.f[0], v.f[1], v.f[2], 1.0f);
        v = vu0m_vec(vf[1].f[0] * n.f[0], vf[1].f[1] * n.f[1], vf[1].f[2], vf[1].f[3]);
        v = vu0m_addv(v, vu0m_scalev(vf[2], n.f[2], 4), 4);
        z = vu0m_div(1.0f, v.f[3]);
        n.f[3] = vf[1].f[3] + z;
        view[i] = n;
        screen[i] = vu0m_scalev(v, z, 3);
        if (vu0m_off_screen(screen[i].f[0], screen[i].f[1], v.f[3], &vf[4])) {
            return 0xC0;
        }
    }
    vu0m_store(pkt + 0x10, vf[5]);
    vu0m_store(pkt + 0x20, vf[6]);
    vu0m_store(pkt + 0x30, vf[8]);
    vu0m_store(pkt + 0x40, vf[10]);
    for (i = 0; i < 3; i++) {
        vu0m_store(pkt + colorAt[i], vu0m_ftoiv(vu0m_mulv(vu0m_load(spr + 0x90 + i * 0x10), vf[23], 4), 0, 4));
        v = vu0m_ftoiv(screen[i], 4, 3);
        v.i[3] = 0;
        vu0m_store(pkt + posAt[i], v);

        /* direction from the eye, bent into a texture offset around the screen position */
        n = vu0m_subv(view[i], vf[19], 3);
        n = vu0m_scalev(n, vu0m_div(1.0f, vu0m_len3v(n)), 3);
        if (refract_mode) {
            n = vu0m_scalev(n, n.f[2], 2);
        }
        n = vu0m_scalev(vu0m_mulv(n, vf[13], 2), view[i].f[3], 3);
        n = vu0m_subv(vu0m_addv(n, screen[i], 2), vf[12], 2);
        vf[15].f[0] = n.f[0] * vf[4].f[2];
        vf[15].f[1] = n.f[1] * vf[4].f[2];
        vf[15].f[2] = 1.0f;
        if (use_cache) {
            if (read_cache) {
                vf[15] = vu0m_load((u8 *)cache_ptr + i * 0x10);
            } else {
                vu0m_store((u8 *)cache_ptr + i * 0x10, vf[15]);
            }
        }
        vf[15].f[2] = view[i].f[3];
        vf[15] = vu0m_scalev(vf[15], vf[15].f[2], 2);
        vu0m_store(pkt + uvAt[i], vf[15]);
    }
    /* spr[0xC8] = nearest z in 28.4 fixed point, the sort key */
    n.f[1] = screen[1].f[2] < screen[0].f[2] ? screen[1].f[2] : screen[0].f[2];
    n.f[2] = screen[2].f[2] < n.f[1] ? screen[2].f[2] : n.f[1];
    n.f[3] = (float)vu0m_load(spr + 0x80).i[3];
    vu0m_store(spr + 0xC0, vu0m_ftoiv(n, 4, 4));
    return 0;
}
#define PPP_REFRACT_DRAW_TRI(spr, pkt, use_cache, read_cache, refract_mode, cache_ptr, clipped) \
    ((clipped) = pppRefractDrawTri(spr, pkt, use_cache, read_cache, refract_mode, DISC_PTR(void, cache_ptr)))


#endif
