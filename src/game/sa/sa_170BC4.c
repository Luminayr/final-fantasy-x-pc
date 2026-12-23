/* tu_120 0x170bc4-0x171530: high; unk_170BC4 (config/tu_map.tsv) */
#include "common.h"
#include "vu0.h"
#include "ffx/atel_movie.h"
#include "ffx/tex_anim.h"

#include "sa_movie_c.h"

/* Expand one row of four quadwords into two interlaced rows.  When the two
 * fields share a source, load each pair only once. */
#define SA_COPY_FIELD_ROWS(dst, first, second, separate) do { \
    u_long128 lo; \
    u_long128 hi; \
    MMI_LQV(lo, 0, first); \
    MMI_LQV(hi, 16, first); \
    MMI_SQV(lo, 0, dst); \
    MMI_SQV(hi, 16, dst); \
    if (separate) { \
        MMI_LQV(lo, 0, second); \
        MMI_LQV(hi, 16, second); \
    } \
    MMI_SQV(lo, 64, dst); \
    MMI_SQV(hi, 80, dst); \
    MMI_LQV(lo, 32, first); \
    MMI_LQV(hi, 48, first); \
    MMI_SQV(lo, 32, dst); \
    MMI_SQV(hi, 48, dst); \
    if (separate) { \
        MMI_LQV(lo, 32, second); \
        MMI_LQV(hi, 48, second); \
    } \
    MMI_SQV(lo, 96, dst); \
    MMI_SQV(hi, 112, dst); \
} while (0)

static inline void saExpandFields(u64 dst, u64 first, u64 count, u64 second, int separate)
{
    u64 groups;
    u64 span;
    u64 back;
    u64 rows;

    MIPS_DMOVE(groups, count);
    MIPS_DMOVE(span, count);
    span <<= 10;
    back = dst + span;
    do {
        MIPS_DADDIU0(rows, 8);
        do {
            SA_COPY_FIELD_ROWS(dst, first, second, separate);
            first += 64;
            if (separate) {
                second += 64;
            }
            rows--;
            dst += 128;
        } while (rows != 0);

        MIPS_DADDIU0(rows, 8);
        do {
            SA_COPY_FIELD_ROWS(back, first, second, separate);
            first += 64;
            if (separate) {
                second += 64;
            }
            rows--;
            back += 128;
        } while (rows != 0);
        groups--;
    } while (groups != 0);
}

void SaExpandFieldsOneSource(u64 dst, u64 src, u64 groups)
{
    saExpandFields(dst, src, groups, src, 0);
}

void SaExpandFieldsTwoSources(u64 dst, u64 first, u64 groups, u64 second)
{
    saExpandFields(dst, first, groups, second, 1);
}

#include "sa_task_c.h"

void task_slot_free(void *task)
{
    MMI_SQ_ZERO(0xB0, task);
}

