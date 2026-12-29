/* tu_290 0x26ac38-0x26b218: low; unk_26AC38 (config/tu_map.tsv) */
/* A key changes either the value itself or its rate. Integration applies the
 * new rate on the frame of the key and keeps adding it until the next change.
 * The B and Float4Key2 callbacks have distinct entries with the same math. */
#include "common.h"
#include "ffx/particle_key.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"

enum { VALUE_SLOT, RATE_SLOT };

/* Effect 44 uses the older packed keys. Their data immediately follows the time,
 * without the padding to a vector boundary. The 32-bit keys have XYZ only.
 * Keep the original stride for currentEvent and supply a zero W delta here. */
static inline float *vectorFloatKey(ParticleKeyFloat4 *key, T6_PrEnt *ctx, float *xyz) {
    if (ctx->eventSize == 16) {
        const float *src = (const float *)((const s32 *)key + 1);
        xyz[0] = src[0];
        xyz[1] = src[1];
        xyz[2] = src[2];
        xyz[3] = 0.0f;
        return xyz;
    }
    return key->delta;
}

static inline s32 *vectorIntKey(ParticleKeyInt4 *key, T6_PrEnt *ctx, s32 *xyz) {
    if (ctx->eventSize == 16) {
        const s32 *src = (const s32 *)key + 1;
        xyz[0] = src[0];
        xyz[1] = src[1];
        xyz[2] = src[2];
        xyz[3] = 0;
        return xyz;
    }
    return key->delta;
}

static inline s16 *shortKey(ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    return ctx->eventSize == 12 ? (s16 *)((s32 *)key + 1) : key->delta;
}

static inline void addFloatKey(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        float xyz[4] __attribute__((aligned(16)));
        float *value = SLOT_WORK(float, base, ctx, VALUE_SLOT);
        VU0_ADD_XYZW_VF10(value, value, vectorFloatKey(key, ctx, xyz));
    }
}

static inline void integrateFloatKey(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    float *value = SLOT_WORK(float, base, ctx, VALUE_SLOT);
    float *rate = SLOT_WORK(float, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            float xyz[4] __attribute__((aligned(16)));
            VU0_ADD_XYZW_VF10(rate, rate, vectorFloatKey(key, ctx, xyz));
        }
        VU0_ADD_XYZW_VF10(value, value, rate);
    }
}

void pppFloat4KeyAdd(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    addFloatKey(base, key, ctx);
}

void pppFloat4KeyClear(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, VALUE_SLOT));
}

void pppFloat4KeyIntegrate(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    integrateFloatKey(base, key, ctx);
}

void pppFloat4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, RATE_SLOT));
}

void pppFloat4KeyIntegrateB(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    integrateFloatKey(base, key, ctx);
}

void pppFloat4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, RATE_SLOT));
}

void pppInt4KeyAdd(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        s32 xyz[4] __attribute__((aligned(16)));
        s32 *value = SLOT_WORK(s32, base, ctx, VALUE_SLOT);
        mmi_add_s32x4(value, value, vectorIntKey(key, ctx, xyz));
    }
}

void pppInt4KeyClear(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SQ_ZERO(0, SLOT_WORK(s32, base, ctx, VALUE_SLOT));
}

static inline void integrateIntKey(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    s32 *value = SLOT_WORK(s32, base, ctx, VALUE_SLOT);
    s32 *rate = SLOT_WORK(s32, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            s32 xyz[4] __attribute__((aligned(16)));
            mmi_add_s32x4(rate, rate, vectorIntKey(key, ctx, xyz));
        }
        mmi_add_s32x4(value, value, rate);
    }
}

void pppInt4KeyIntegrate(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    integrateIntKey(base, key, ctx);
}

void pppInt4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SQ_ZERO(0, SLOT_WORK(s32, base, ctx, RATE_SLOT));
}

void pppInt4KeyIntegrateB(ScriptWork *base, ParticleKeyInt4 *key, T6_PrEnt *ctx) {
    integrateIntKey(base, key, ctx);
}

void pppInt4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SQ_ZERO(0, SLOT_WORK(s32, base, ctx, RATE_SLOT));
}

void pppFloat4Key2Add(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    addFloatKey(base, key, ctx);
}

void pppFloat4Key2Clear(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, VALUE_SLOT));
}

void pppFloat4Key2Integrate(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    integrateFloatKey(base, key, ctx);
}

void pppFloat4Key2ClearRate(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, RATE_SLOT));
}

void pppFloat4Key2IntegrateB(ScriptWork *base, ParticleKeyFloat4 *key, T6_PrEnt *ctx) {
    integrateFloatKey(base, key, ctx);
}

void pppFloat4Key2ClearRateB(ScriptWork *base, T6_PrEnt *ctx) {
    VU0_STORE_UNIT_W_NOP(SLOT_WORK(float, base, ctx, RATE_SLOT));
}

void pppShort4KeyAdd(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    if (!g_pppUpdatePaused && key->frameTime == base->frameTime) {
        s16 *value = SLOT_WORK(s16, base, ctx, VALUE_SLOT);
        mmi_add_s16x4(value, value, shortKey(key, ctx));
    }
}

void pppShort4KeyClear(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SD_ZERO_NOP(SLOT_WORK(s16, base, ctx, VALUE_SLOT));
}

static inline void integrateShortKey(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    s16 *value = SLOT_WORK(s16, base, ctx, VALUE_SLOT);
    s16 *rate = SLOT_WORK(s16, base, ctx, RATE_SLOT);

    if (!g_pppUpdatePaused) {
        if (key->frameTime == base->frameTime) {
            mmi_add_s16x4(rate, rate, shortKey(key, ctx));
        }
        mmi_add_s16x4(value, value, rate);
    }
}

void pppShort4KeyIntegrate(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    integrateShortKey(base, key, ctx);
}

void pppShort4KeyClearRate(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SD_ZERO_NOP(SLOT_WORK(s16, base, ctx, RATE_SLOT));
}

void pppShort4KeyIntegrateB(ScriptWork *base, ParticleKeyShort4 *key, T6_PrEnt *ctx) {
    integrateShortKey(base, key, ctx);
}

void pppShort4KeyClearRateB(ScriptWork *base, T6_PrEnt *ctx) {
    MMI_SD_ZERO_NOP(SLOT_WORK(s16, base, ctx, RATE_SLOT));
}
