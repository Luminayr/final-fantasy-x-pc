/* tu_290 0x26ac38-0x26b218: low; unk_26AC38 (config/tu_map.tsv) */
/* Particle programs that animate a value of four numbers in the work area of an object, as floats, 32-bit or 16-bit
 * integers. When the time of an event comes, its numbers are added to the value, or to a rate that is added to the
 * value every frame. The matching clear functions reset the value or the rate. */
#include "common.h"
#include "vu0.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"

/* Effect 44 uses the older packed keys. Their data immediately follows the time,
 * without the padding to a vector boundary. The 32-bit keys have XYZ only.
 * Keep the original stride for currentEvent and supply a zero W delta here. */
static inline int *vectorKey(int *event, char *property, int *xyz)
{
    if (((T6_PrEnt *)property)->eventSize == 16) {
        xyz[0] = event[1];
        xyz[1] = event[2];
        xyz[2] = event[3];
        xyz[3] = 0;
        return xyz;
    }
    return event + 4;
}

static inline int *shortKey(int *event, char *property)
{
    return event + (((T6_PrEnt *)property)->eventSize == 12 ? 1 : 2);
}

void pppFloat4KeyAdd(char *a0, int *a1, char *a2) {
    char *p;
    int *q;
    int off;

    if (g_pppUpdatePaused == 0 && a1[0] == ((ScriptWork *)a0)->frameTime) {
        int xyz[4] __attribute__((aligned(16)));
        q = vectorKey(a1, a2, xyz);
        off = PROPERTY_SLOTS((T6_PrEnt *)a2)[0] + (int)sizeof(ScriptWork);
        p = a0 + off;
        VU0_ADD_XYZW_VF10(p, p, q);
    }
}

void pppFloat4KeyClear(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[0] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppFloat4KeyIntegrate(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            VU0_ADD_XYZW_VF10(p1, p1, q);
        }
        VU0_ADD_XYZW_VF10(p0, p0, p1);
    }
}

void pppFloat4KeyClearRate(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppFloat4KeyIntegrateB(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            VU0_ADD_XYZW_VF10(p1, p1, q);
        }
        VU0_ADD_XYZW_VF10(p0, p0, p1);
    }
}

void pppFloat4KeyClearRateB(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppInt4KeyAdd(char *a0, int *a1, char *a2) {
    char *p;
    int *q;
    int off;

    if (g_pppUpdatePaused == 0 && a1[0] == ((ScriptWork *)a0)->frameTime) {
        int xyz[4] __attribute__((aligned(16)));
        q = vectorKey(a1, a2, xyz);
        off = PROPERTY_SLOTS((T6_PrEnt *)a2)[0] + (int)sizeof(ScriptWork);
        p = a0 + off;
        mmi_add_s32x4(p, p, q);
    }
}

void pppInt4KeyClear(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[0] + (int)sizeof(ScriptWork);
    MMI_SQ_ZERO(0, a0);
}

void pppInt4KeyIntegrate(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            mmi_add_s32x4(p1, p1, q);
        }
        mmi_add_s32x4(p0, p0, p1);
    }
}

void pppInt4KeyClearRate(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    MMI_SQ_ZERO(0, a0);
}

void pppInt4KeyIntegrateB(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            mmi_add_s32x4(p1, p1, q);
        }
        mmi_add_s32x4(p0, p0, p1);
    }
}

void pppInt4KeyClearRateB(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    MMI_SQ_ZERO(0, a0);
}

void pppFloat4Key2Add(char *a0, int *a1, char *a2) {
    char *p;
    int *q;
    int off;

    if (g_pppUpdatePaused == 0 && a1[0] == ((ScriptWork *)a0)->frameTime) {
        int xyz[4] __attribute__((aligned(16)));
        q = vectorKey(a1, a2, xyz);
        off = PROPERTY_SLOTS((T6_PrEnt *)a2)[0] + (int)sizeof(ScriptWork);
        p = a0 + off;
        VU0_ADD_XYZW_VF10(p, p, q);
    }
}

void pppFloat4Key2Clear(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[0] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppFloat4Key2Integrate(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            VU0_ADD_XYZW_VF10(p1, p1, q);
        }
        VU0_ADD_XYZW_VF10(p0, p0, p1);
    }
}

void pppFloat4Key2ClearRate(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppFloat4Key2IntegrateB(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int xyz[4] __attribute__((aligned(16)));
            int *q = vectorKey(a1, a2, xyz);
            VU0_ADD_XYZW_VF10(p1, p1, q);
        }
        VU0_ADD_XYZW_VF10(p0, p0, p1);
    }
}

void pppFloat4Key2ClearRateB(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    VU0_STORE_UNIT_W_NOP(a0);
}

void pppShort4KeyAdd(char *a0, int *a1, char *a2) {
    char *p;
    int *q;
    int off;

    if (g_pppUpdatePaused == 0 && a1[0] == ((ScriptWork *)a0)->frameTime) {
        q = shortKey(a1, a2);
        off = PROPERTY_SLOTS((T6_PrEnt *)a2)[0] + (int)sizeof(ScriptWork);
        p = a0 + off;
        mmi_add_s16x4(p, p, q);
    }
}

void pppShort4KeyClear(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[0] + (int)sizeof(ScriptWork);
    MMI_SD_ZERO_NOP(a0);
}

void pppShort4KeyIntegrate(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int *q = shortKey(a1, a2);
            mmi_add_s16x4(p1, p1, q);
        }
        mmi_add_s16x4(p0, p0, p1);
    }
}

void pppShort4KeyClearRate(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    MMI_SD_ZERO_NOP(a0);
}

void pppShort4KeyIntegrateB(char *a0, int *a1, char *a2) {
    int *offs = PROPERTY_SLOTS((T6_PrEnt *)a2);
    char *p0 = a0 + (offs[0] + (int)sizeof(ScriptWork));
    char *p1 = a0 + (offs[1] + (int)sizeof(ScriptWork));

    if (g_pppUpdatePaused == 0) {
        if (a1[0] == ((ScriptWork *)a0)->frameTime) {
            int *q = shortKey(a1, a2);
            mmi_add_s16x4(p1, p1, q);
        }
        mmi_add_s16x4(p0, p0, p1);
    }
}

void pppShort4KeyClearRateB(char *a0, char *a1) {
    a0 += PROPERTY_SLOTS((T6_PrEnt *)a1)[1] + (int)sizeof(ScriptWork);
    MMI_SD_ZERO_NOP(a0);
}
