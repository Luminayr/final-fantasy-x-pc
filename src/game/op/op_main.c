/* tu_314 0x2931b0-0x294cd8: medium; ~op (config/tu_map.tsv) */
/* Start, frame hooks and sound of the op effect system. The main loop (sg_main.c) and the Sphere Grid call the
 * frame hooks, which set up the GS state, pads, random seed and packet buffers. The sound part queues the sound and
 * stream cues of an OEF2 effect resource, moves them to sound memory step by step and plays them with volume and pan
 * from the 3D position. Also here: the heap of the effect scripts and the fog values. Nothing calls op_dvd_debug_print,
 * op_dvd_debug_print2, op_oef2_sep_wave_load_all, op_battle_stream_on_get, func_00293DE8, func_00294180,
 * func_002943E0 and func_00294618. */
#include "common.h"
#include "ffx/disc_ptr.h"
#include "ffx/gs_env.h"
#include "ffx/oef2_sound.h"
#include "ffx/oef2_range.h"
#include "vu0.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_light.h"
#include "ffx/op_sif_ext.h"
#include "ffx/op_trail.h"
#include "ffx/globals.h"
#include "op_vu0.h"

extern int g_OpUserNameYonishi[];
extern int g_OpFrameCounter;
extern int g_OpFrameCounter2;
extern sptr g_OpGlobalPacketBufPtr;

int TkGetControlerHist(s32 a, s32 b, s32 c);
void op_pad_set(int pad, int unused_arg, u16 buttons);
void opu_debug_check(void);
void func_2058390(void);

void op_view_screen_set(void);
void op_oef2_tex_clut_init(void);
void op_oef2_sound_init(void);
void op_fog_param_init(void);
int op_oef2_sep_wave_load(Oef2SoundCue *cue, int flags);

extern s32 g_OpInitFfxDone;
extern u8 g_OpEncounterOef2Buf[];
extern char g_OpInitTestStr[];
void ops_init_work(void);
void func_206B608(void);
void func_206A6B0(void);
void op_init_draw(void);
void op_vram_clear(s32, s32);
void TkSetDebugMenuStatus(s32);
void func_002B4220(s32);
void func_2069D88(void);
void op_et_battle_init(struct Oef2Hdr *);
void op_et_ffx_init(struct Oef2Hdr *);
void func_002B4340(void);
void op_num(const char *fmt, ...);
void op_num_xy_set(s32, s32);
void func_002B4520(s32);
void func_002B42E0(s32);
void func_002B45E0(void);
void func_206C380(void);
void op_et_tex_load_triger(s32);

enum {
    OP_VRAM_CLEAR_FIRST = 0x3400,
    OP_VRAM_BLOCK_COUNT = 0x4000,
    OP_NUM_PRIMARY_BLOCK = 0x2C00,
    OP_PACKET_CAPACITY = 0xC0000,
    OP_METER_SCRIPT = 0x800,
    OP_METER_PARTICLE = 0x801,
    OP_METER_PACKET = 0x802
};

/* Stream checks return the transfer stage in the high bits and the
 * channel in bit zero. SEP-only checks return a queue count instead. */
enum {
    STREAM_WAIT_SYNC = 0x1000,
    STREAM_WAIT_LOAD = 0x2000,
    STREAM_CHANNEL_MASK = 1
};
void op_init_ffx(void)
{
    HwRegs2008250 *controls = &g_OpDebugControls;

    if (g_OpInitFfxDone != 0) {
        return;
    }
    g_OpInitFfxDone = 1;
    ops_init_work();
    if (FFXIsDebug() != 0) {
        s32 viewerProgram = Sg_GetViewerProgram();
        if (viewerProgram == SG_VIEWER_EFFECT || viewerProgram == SG_VIEWER_EFFECT_TEST) {
            func_206B608();
            g_OpRuntimeState.debugMode44 = 1;
        } else {
            func_206A6B0();
            g_OpRuntimeState.debugMode44 = 0;
        }
    } else {
        g_OpRuntimeState.debugMode = 0;
    }
    op_init_draw();
    if (g_OpRuntimeState.standalone != 0) {
        g_OpRuntimeState.debugMode = 0;
    }
    op_vram_clear(OP_VRAM_CLEAR_FIRST, OP_VRAM_BLOCK_COUNT - OP_VRAM_CLEAR_FIRST);
    /* Independent startup seeds for libc and the VU0 random register. */
    srand(0x3F4CF27B);
    {
        u32 seed = 0xBFBFBFBFU;
        VU0_RAND_SEED(seed);
    }
    if (g_OpRuntimeState.mirror != 0) {
        if (controls->padEnabled != 0) {
            g_OpRuntimeState.b3F = 1;
            TkSetDebugMenuStatus(0);
        }
        if (controls->b2 != 0) {
            func_002B4220(controls->textBlock << 8);
        }
        func_2069D88();
    }
    if (g_OpRuntimeState.standalone == 0) {
        opu_et_init();
        EE_GET(int (*)(int), g_OpusCallbacks.effect.start)(0);
        g_OpusHandlePool.encounter = EE_PUT((struct Oef2Hdr *)g_OpEncounterOef2Buf);
        if (g_OpRuntimeState.debugMode != 0) {
            EE_PROTO(s32 (*)(int), opu_test_data_read)(0);
            if (g_OpRuntimeState.userNameMatch != 0) {
                if (controls->resourceMask & OP_TEST_BATTLE) {
                    g_OpusHandlePool.cur = EE_PUT(controls->battle.header);
                    op_et_battle_init(EE_GET(struct Oef2Hdr *, g_OpusHandlePool.cur));
                }
                if (controls->resourceMask & OP_TEST_ENCOUNTER) {
                    g_OpusHandlePool.encounter = EE_PUT(controls->encounter.header);
                }
            }
        }
        op_et_ffx_init(EE_GET(struct Oef2Hdr *, g_OpusHandlePool.encounter));
    }
    if (g_OpRuntimeState.showTestText != 0) {
        func_002B4220(0x3000);
        func_002B4340();
        op_num(g_OpInitTestStr);
        op_num_xy_set(0x10, 0x10);
        func_002B4520(OP_SPR_BASE);
        func_002B42E0(0);
        func_002B4580(0);
        func_002B45E0();
    }
    if (g_OpRuntimeState.debugMode != 0) {
        func_206C380();
    }
    if (g_OpRuntimeState.primary != 0) {
        controls->textBlock = OP_NUM_PRIMARY_BLOCK;
        func_002B4220(OP_NUM_PRIMARY_BLOCK << 8);
        op_et_tex_load_triger(0);
        op_tex_vdisp_load_triger(0);
    }
}

/* Resets the work of the effects. userNameMatch: the name of the user begins as g_OpUserNameYonishi. */
void ops_init_work(void)
{
    s8 standalone;
    u8 *flag;
    int i;
    char *name;

    if (FFXIsPC() != 0) {
        standalone = g_OpRuntimeState.standalone;
    } else {
        standalone = 0;
    }
    memset(&g_OpRuntimeState, 0, sizeof(g_OpRuntimeState));
    g_OpRuntimeState.standalone = standalone;
    g_OpRuntimeState.fileReadEnabled = 1;
    ops_init_spr();
    memset(&g_OpusHandlePool, 0, sizeof(g_OpusHandlePool));
    flag = &g_OpusHandlePool.flags[3];
    for (i = 3; i >= 0; i--, flag--) {
        *flag = 0xFF;
    }
    op_et_eff_init_all();
    opus_chr_handles_clear();
    op_et_chr_reset_all();
    memset(&g_OpSysFlags, 0, sizeof(g_OpSysFlags));
    g_OpSysFlags.b[OP_SYS_ET_TEXTURE_LOAD] = 1;
    g_OpSysFlags.b[OP_SYS_VDISP_TEXTURE_LOAD] = 1;
    g_OpSysFlags.b[OP_SYS_FULL_FRAME_TEXTURE] = 1;
    op_et_bind_default_water();
    op_view_screen_set();
    op_oef2_tex_clut_init();
    op_oef2_sound_init();
    op_fog_param_init();
    name = (char *)Sg_GetUserName();
    g_OpRuntimeState.userNameMatch = 0;
    if (name != 0) {
        for (i = 0; i < 7; i++) {
            if (g_OpUserNameYonishi[i] != *name) {
                return;
            }
            name++;
        }
        g_OpRuntimeState.userNameMatch = 1;
    }
}

void op_loop_ffx_before(void)
{
    HwRegs2008250 *controls = &g_OpDebugControls;

    if (g_OpRuntimeState.debugMode != 0 && controls->printNumbers != 0) {
        func_002B4340();
    }
    if (g_OpRuntimeState.standalone != 0) {
        func_002B4340();
    }
}

/* Sets up the next frame: draw buffers, pads, random numbers and the packet buffers. */
void op_loop_ffx_after(void)
{
    SgDBuff drawBuffers;
    s32 drawPage;
    SgDBuffDc *buffers;

    g_OpFrameCounter++;
    g_OpFrameCounter2++;
    buffers = Sg_GetDBuffDC(&drawPage);
    drawBuffers.page[0].draw = buffers->page[0].draw[0];
    drawBuffers.page[1].draw = buffers->page[1].draw[0];
    op_gs1_init_thunk(&drawBuffers, drawPage & 1);
    op_pad_set(0, 0, TkGetControlerHist(0, 0, 0) & 0xFFFF);
    op_pad_set(1, 0, TkGetControlerHist(1, 0, 0) & 0xFFFF);
    op_random_seed();
    g_OpEffectPacketCursor = EE_PUT(g_OpEffectPacketBufPtr);
    g_OpGlobalPacketCursor = (sptr)DISC_PTR(u8, g_OpGlobalPacketBufPtr);
    if (g_OpRuntimeState.debugMode != 0) {
        opu_debug_check();
        if (g_OpRuntimeState.debugMode != 0) {
            func_2058390();
        }
    }
}

extern s16 g_OpLoopEndSyncH[3];
extern char g_OpLoopEndOverlayMsg[];
extern char g_OpLoopEndSoundWaitMsg[];
extern char g_OpLoopEndSepCountFmt[];
extern char g_OpLoopEndSepTransFmt[];
extern char g_OpLoopEndStreamCue1Msg[];
extern char g_OpLoopEndStreamCue0Msg[];
extern char g_OpLoopEndStreamTrans1Msg[];
extern char g_OpLoopEndStreamTrans0Msg[];
extern char g_OpLoopEndTextureWaitMsg[];
extern char g_OpLoopEndPrayEffectWaitMsg[];
void TkFlushSyncH(int);
int TkGetSyncH(int);
int opd_heap_seg_size_sum(u8 *p);
void func_2068188(void);
void func_2068988(void);
void func_2069078(void);
void func_206C488(void);
void func_20694D0(void);
int TODebugGetPadPrintFlag(void);
int op_oef2_sound_cue_check(int);
int op_oef2_tex_clut_cue_check(int);
void TODapsString(char *);
void func_2058398(void);

/* What op_oef2_sound_cue_check finds, by the messages of op_loop_end_ffx: a stream whose data is on the way, or one whose
 * transfer has not started. The channel, 0 or 1, is added. A smaller number counts the waiting SEP cues. */
enum {
    CUE_CHECK_STREAM_CUE = 0x1000,
    CUE_CHECK_STREAM_TRANS = 0x2000,
    CUE_CHECK_CHANNEL = 1
};

/* The lines of the memory display in debug mode */
enum {
    HEAP_DISPLAY_SCRIPT = 0x800,   /* g_OpuEtHeapBuf */
    HEAP_DISPLAY_PARTICLE = 0x801, /* g_OpPartHeapMgr */
    HEAP_DISPLAY_PACKET = 0x802    /* the shared packet buffer */
};

/* End of a frame: in debug mode the displays; while an effect overlay is loaded and the pad print flag is set, a list of what the
 * loader still waits for. */
void op_loop_end_ffx(void)
{
    char buf[0x400];
    HwRegs2008250 *controls = &g_OpDebugControls;
    int cue;

    if (g_OpRuntimeState.debugMode != 0) {
        HHead *heap;

        TkFlushSyncH(3);
        g_OpLoopEndSyncH[0] = TkGetSyncH(3);
        TkRestartSyncH(3);
        opd_heap_display_set_par(opd_heap_seg_size_sum((u8 *)EE_GET(void *, g_OpusResidentStorage.header.pool.heap)), OPUS_HEAP_SIZE,
                                 OP_METER_SCRIPT);
        heap = &g_OpPartHeapMgr.main;
        /* DEBT(FAKE): the size of the heap in the variable of the queue state; with its own or without one 4 instructions off */
        cue = (sptr)EE_GET(HBlk *, heap->last) - (sptr)EE_GET(HBlk *, heap->first);
        opd_heap_display_set_par(heap->used, cue / 2, OP_METER_PARTICLE);
        opd_heap_display_set_par(EE_GET(u8 *, g_OpEffectPacketCursor) - g_OpEffectPacketBufPtr, OP_PACKET_CAPACITY, OP_METER_PACKET);
        if (controls->b1 != 0) {
            if (g_OpRuntimeState.b0C == 0) {
                if (controls->b3 != 0) {
                    func_2068188();
                    func_2068988();
                }
                func_2069078();
                func_206C488();
            } else {
                if (controls->b9 & 1) {
                    func_2069078();
                }
                if (controls->b9 & 2) {
                    func_206C488();
                }
            }
        } else {
            if (controls->b9 & 1) {
                func_2069078();
            }
            if (controls->b9 & 2) {
                func_206C488();
            }
        }
        if (g_OpRuntimeState.debugMode44 == 1) {
            func_20694D0();
        }
    }
    if (g_OpSysFlags.overlayActive != 0 && TODebugGetPadPrintFlag() != 0) {
        char *p;

        p = buf + sprintf(buf, g_OpLoopEndOverlayMsg);
        cue = op_oef2_sound_cue_check(OEF2_OVERLAY_MASK);
        if (cue != 0) {
            p += sprintf(p, g_OpLoopEndSoundWaitMsg);
            p += sprintf(p, g_OpLoopEndSepCountFmt, g_OpOef2SoundQueue.count);
            p += sprintf(p, g_OpLoopEndSepTransFmt, g_OpOef2SoundQueue.phase);
            if (cue & STREAM_WAIT_SYNC) {
                if (cue & STREAM_CHANNEL_MASK) {
                    p += sprintf(p, g_OpLoopEndStreamCue1Msg);
                } else {
                    p += sprintf(p, g_OpLoopEndStreamCue0Msg);
                }
            } else if (cue & STREAM_WAIT_LOAD) {
                if (cue & STREAM_CHANNEL_MASK) {
                    p += sprintf(p, g_OpLoopEndStreamTrans1Msg);
                } else {
                    p += sprintf(p, g_OpLoopEndStreamTrans0Msg);
                }
            }
        }
        if (op_oef2_tex_clut_cue_check(OEF2_OVERLAY_MASK) != 0) {
            p += sprintf(p, g_OpLoopEndTextureWaitMsg);
        }
        if (g_OpSysFlags.b[OP_SYS_PRAY_WAIT] != 0) {
            sprintf(p, g_OpLoopEndPrayEffectWaitMsg);
        }
        TODapsSetPos(0x10, 0x28);
        TODapsString(buf);
    }
    if (g_OpRuntimeState.debugMode != 0) {
        func_2058398();
    }
}

/* The heap grows from its start, the segments grow down from its end. Segment 1 is the head of the list, and its max_idx
 * and count belong to the whole heap. */
typedef struct OpHeapSeg {
    u8 *start;
    u8 *end;
    union {
        struct {
            s16 prev;
            s16 next;
        } segment;
        s32 word; /* 0: the entry is free */
    } link;
    s16 max_idx;
    u16 count;
} OpHeapSeg;

/* Segment index of the heap that ends at heapEnd */
#define OP_HEAP_SEG(heapEnd, index) ((OpHeapSeg *)(heapEnd) - (index))

/* Clears the buffer and returns its end, by which the other functions know the heap. */
u8 *op_heap_init(u8 *buf, int size)
{
    int off;
    u8 *end;

    if (size == 0) {
        return 0;
    }
    for (off = size - 0x10; off >= 0; off -= 0x10) {
        *(u_long128 *)(buf + off) = 0;
    }
    end = buf + size;
    MMI_SQ_ZERO(-0x10, end);
    MMI_SQ_ZERO(-0x20, end);
    OP_HEAP_SEG(end, 1)->end = buf;
    OP_HEAP_SEG(end, 1)->start = buf;
    return end;
}

extern char g_OpMallocHeapOverMsg[];
extern char g_OpFreeNoAddressMsg[];

/* First-fit search in address order. Reuse an unused descriptor after
 * finding a gap or reaching the last live segment. */
void *op_malloc(void *heapEnd, int size)
{
    u8 *heap = heapEnd;
    OpHeapSeg *seg;
    OpHeapSeg *next_seg;
    int next;
    int prev_idx;
    u8 *start;
    int i;

    size = (size + 0xF) & 0x0FFFFFF0;
    seg = OP_HEAP_SEG(heap, 1);
    for (;;) {
        next = seg->link.segment.next;
        if (next != 0) {
            u8 *cur_end = seg->end;
            next_seg = OP_HEAP_SEG(heap, next);
            if (next_seg->start - cur_end >= size) {
                prev_idx = (heap - (u8 *)seg) / (int)sizeof(OpHeapSeg);
                start = cur_end;
                goto alloc; /* DEBT(GOTO): break rotates the first-fit search */
            }
            seg = next_seg;
        } else {
            prev_idx = (heap - (u8 *)seg) / (int)sizeof(OpHeapSeg);
            start = seg->end;
            if (start + size >= heap) {
                DebugPrintf(g_OpMallocHeapOverMsg);
                /* stops the program; a host compiler would leave the write out and go on */
                EE_ONLY(*(int *)0 = 0;) HOST_ONLY(__builtin_trap();)
            }
            break;
        }
    }
alloc:
    for (i = 2; ; i++) {
        seg = OP_HEAP_SEG(heap, i);
        if (seg->link.segment.prev == 0) {
            seg->link.segment.next = next;
            seg->end = start + size;
            seg->link.segment.prev = prev_idx;
            seg->start = start;
            seg = OP_HEAP_SEG(heap, prev_idx);
            seg->link.segment.next = i;
            if (next != 0) {
                seg = OP_HEAP_SEG(heap, next);
                seg->link.segment.prev = i;
            }
            if (OP_HEAP_SEG(heap, 1)->max_idx < i) {
                OP_HEAP_SEG(heap, 1)->max_idx = i;
            }
            OP_HEAP_SEG(heap, 1)->count++;
            return start;
        }
    }
}

/* Marks a segment as free and sets the number of segments in use. */
static inline void opHeapSegClear(u8 *heap, OpHeapSeg *seg, u16 count)
{
    seg->link.word = 0;
    ((OpHeapSeg *)heap)[-1].count = count;
}

/* An address that is not in the heap stops the program in the same way. */
void op_free(void *heapEnd, void *ptr)
{
    int max_idx;
    int i;
    OpHeapSeg *seg;
    u8 *base;
    int prev;

    if (ptr == 0) {
        return;
    }
    base = heapEnd;
    max_idx = OP_HEAP_SEG(base, 1)->max_idx;
    for (i = 2; i <= max_idx; i++) {
        seg = OP_HEAP_SEG(base, i);
        if (seg->link.word != 0 && seg->start == ptr) {
            if (i >= max_idx) {
                OP_HEAP_SEG(base, 1)->max_idx = max_idx - 1;
            }
            prev = seg->link.segment.prev;
            /* DEBT(FAKE): the counter takes the index of the next segment; with a variable of its own 21 instructions off */
            i = seg->link.segment.next;
            OP_HEAP_SEG(base, prev)->link.segment.next = i;
            if (i != 0) {
                OP_HEAP_SEG(base, i)->link.segment.prev = prev;
            }
            opHeapSegClear(base, seg, ((OpHeapSeg *)base)[-1].count - 1);
            return;
        }
    }
    DebugPrintf(g_OpFreeNoAddressMsg);
    /* stops the program, as in op_malloc */
    EE_ONLY(*(void **)0 = ptr;) HOST_ONLY(__builtin_trap();)
}

/* Bytes in the segments of the list from entry 2 on; entry 1 is the empty head. */
int opd_heap_seg_size_sum(u8 *heap)
{
    int count = OP_HEAP_SEG(heap, 1)->count;
    OpHeapSeg *seg;
    int total = 0;
    int i;
    u16 next;

    if (count == 0) {
        return 0;
    }
    seg = OP_HEAP_SEG(heap, 2);
    for (i = 0; i < count; i++) {
        total += seg->end - seg->start;
        next = seg->link.segment.next;
        if (next == 0) {
            break;
        }
        seg = OP_HEAP_SEG(heap, next);
    }
    return total;
}

void op_heap_display_set_heap(sptr heap, int label) {
    if (g_OpDebugMode != 0) {
        opd_heap_display_set(label);
        func_206C440(heap, label);
    }
}

void op_heap_display_set_par(s32 used, s32 capacity, s32 label) {
    if (g_OpDebugMode != 0) {
        opd_heap_display_set_par(used, capacity, label);
    }
}

void op_heap_display_set(int label) {
    if (g_OpDebugMode != 0) {
        opd_heap_display_set(label);
    }
}

void func_00293DE8(void) {
    if (g_OpDebugMode != 0) {
        func_206C380();
    }
}

void op_fog_param_init(void)
{
    OpFogParam *param = &g_OpFogParam;
    int unused[4]; /* DEBT(PADDING): the original reserves a 16-byte frame */

    param->colorScale.slope = 8.0f;
    param->colorScale.min = 0.0f;
    param->colorScale.offset = -32.0f;
    param->colorScale.max = 128.0f;
    param->constantFog.slope = 0.0f;
    param->constantFog.min = 255.0f;
    param->constantFog.offset = 0.0f;
    param->constantFog.max = 255.0f;
    param->constantScale.slope = 0.0f;
    param->constantScale.min = 0.0f;
    param->constantScale.offset = 128.0f;
    param->constantScale.max = 128.0f;
}

/* Takes the color and the range of the fog from the field. */
void op_fog_param_set(void)
{
    OpFogParam *param = &g_OpFogParam;
    int rgb[4]; /* yiGetFogColor writes four */
    int unused[4]; /* DEBT(PADDING): 16 more bytes in the original frame, as in op_fog_param_init */

    yiGetFogColor(rgb);
    param->color[0] = rgb[0];
    param->color[1] = rgb[1];
    param->color[2] = rgb[2];
    yiGetFogParam(&param->nearDepth, &param->farDepth, &param->amount);
    param->fog.max = 255.0f;
    param->fog.offset = -param->nearDepth;
    param->fog.min = 255.0f - param->amount;
    param->fog.slope = -EE_DIV(255.0f, param->farDepth - param->nearDepth);
}

/* Bit of owu_chr_drawoff_back: while the upload of the textures is off, the units of these characters are not drawn. */
enum { DRAWOFF_NO_TEXTURE = 2 };

void op_et_tex_load_triger(int on)
{
    enum { HIDE_TEXTURE_OFF = 2 };
    OpCharacterStatus *character;
    int i;
    int unused[OP_EXTRA_HANDLES]; /* DEBT(PADDING): one unused word per status slot */

    g_OpEtTexLoadTrigger = on;
    character = owu_chr_status;
    if (on) {
        for (i = 0; i < OP_EXTRA_HANDLES; i++, character++) {
            if (character->chr != 0 && character->characterIndex < OP_CHARACTER_COUNT) {
                owu_chr_drawoff_back[character->characterIndex] &= ~HIDE_TEXTURE_OFF;
            }
        }
    } else {
        for (i = 0; i < OP_EXTRA_HANDLES; i++, character++) {
            if (character->chr != 0 && character->characterIndex < OP_CHARACTER_COUNT) {
                owu_chr_drawoff_back[character->characterIndex] |= HIDE_TEXTURE_OFF;
            }
        }
    }
}

void opd_exit_from_ovl(void) {
    op_oef2_tex_clut_ovl_clear(0xFFFFFFFF);
}

void op_dvd_debug_print(int value)
{
    char buf[1024];

    sprintf(buf, g_OpDvdDebugPrintFmt, value);
    AtelPs2DebugString(buf);
}

void op_dvd_debug_print2(int value)
{
    char buf[1024];

    sprintf(buf, g_OpDvdDebugPrintFmt, value);
    AtelPs2DebugString2(buf);
}

typedef struct {
    float nearDistance; /* the volume falls from maxVolume here to minVolume at farDistance */
    float farDistance;
    float maxVolume;
    float minVolume;
    float f10; /* never read */
    float panAngle; /* the pan reaches maxPan at this angle, in 1/4096 turn */
    float maxPan;
    float minPan;
    float volumeIntercept;
    float volumeSlope;
    float centerPan;
    float panScale;
} Op3dSoundParam;

extern Op3dSoundParam g_Op3dSoundParam;

/* Oef2SoundQueue.phase: what the cue at the head of the queue waits for */
enum {
    CUE_IDLE = 0,
    CUE_START_TRANSFER = 1,
    CUE_WAIT_SEP = 2,
    CUE_WAIT_WAVE = 3
};

enum { CUE_ADDRESS_FLOOR = 0x100000 };

#define CUE_STREAM_PENDING ((Oef2SoundCue *)-1)

/* Angles of op_deg_get count 4096 for a full turn. */
#define TURN_QUARTER 1024.0f
#define TURN_HALF 2048.0f
#define TURN_FULL 4096.0f

extern Oef2SoundRef g_OpOef2SoundRefTableAlt[OEF2_CUE_CAPACITY];

void op_oef2_sound_init(void)
{
    Oef2SoundQueue *queue = &g_OpOef2SoundQueue;
    Op3dSoundParam *param;
    Oef2SoundRef *sepRef = g_OpOef2SepRefTable;
    Oef2SoundRef *altRef = g_OpOef2SoundRefTableAlt;
    int i;

    for (i = 0; i < OEF2_CUE_CAPACITY; i++) {
        sepRef->id = sepRef->flags = 0;
        altRef->id = altRef->flags = 0;
        sepRef++;
        altRef++;
        queue->pending[i] = 0;
        queue->flags[i] = 0;
    }
    param = &g_Op3dSoundParam;
    queue->head = 0;
    queue->count = 0;
    queue->streams[0] = queue->streams[1] = 0;
    queue->phase = CUE_IDLE;
    param->nearDistance = 32.0f;
    param->farDistance = 512.0f;
    param->maxVolume = 127.0f;
    param->minVolume = 96.0f;
    param->f10 = 64.0f;
    param->panAngle = 768.0f;
    param->maxPan = 96.0f;
    param->minPan = 32.0f;
    param->centerPan = (param->minPan + param->maxPan) * 0.5f;
    param->volumeSlope = (param->minVolume - param->maxVolume) / (param->farDistance - param->nearDistance);
    param->volumeIntercept = param->maxVolume - param->volumeSlope * param->nearDistance;
    param->panScale = (param->maxPan - param->centerPan) / param->panAngle;
}

int op_oef2_sep_is_loaded(Oef2SoundCue *cue) {
    int i;
    int id;

    if (cue->data.address <= CUE_ADDRESS_FLOOR) {
        return 0;
    }
    id = DISC_PTR(SepHeader, cue->data.address)->id;
    for (i = 0; i < OEF2_CUE_CAPACITY; i++) {
        if (g_OpOef2SepRefTable[i].id == id) {
            return 1;
        }
    }
    return 0;
}

int func_00294180(void) {
    return 0;
}

/* Sends the SEP data of a cue, unless it is loaded, and its wave bank. flags: the users of the SEP data, see op_oef2_sep_free_all;
 * they are not added if the data is loaded already. Returns 1 if there is a wave bank. */
int op_oef2_sep_wave_load(Oef2SoundCue *cue, int flags)
{
    Oef2SoundRef *ref;
    SepHeader *sep;
    int i;
    s32 bankRef;
    SqsBankHdr *bank;

    if (op_oef2_sep_is_loaded(cue) == 0) {
        sep = DISC_PTR(SepHeader, cue->data.address);
        ref = g_OpOef2SepRefTable;
        i = 0;
        do {
            if (ref->id == 0) {
                ref->id = sep->id;
                ref->flags |= flags;
                SndSepTransSepOnly(sep, sep->size);
                break;
            }
            i++;
            ref++;
        } while (i < OEF2_CUE_CAPACITY);
    }
    bankRef = cue->bankRef.encoded;
    if (bankRef <= 0) {
        return 0;
    }
    bank = DISC_PTR(SqsBankHdr, bankRef);
    SndStandbyBattleWave(bank, SndGetWaveSize(bank));
    return 1;
}

void op_oef2_sep_wave_load_all(Oef2Hdr *res, int flags)
{
    int count = res->cnt[OEF2_TABLE_SOUNDS];
    int i;
    Oef2SoundCue *cue;

    for (i = 0; i < count; i++) {
        cue = op_oef2_a_get(res, OEF2_TABLE_SOUNDS, i);
        if (cue != 0) {
            op_oef2_sep_wave_load(cue, flags);
        }
    }
}

/* Sends the data of a stream cue to one of the two channels. */
void op_oef2_stream_load(Oef2SoundCue *cue, int channel, int unused)
{
    void *stream;

    if (cue != 0) {
        stream = DISC_PTR(void, cue->data.address);
        if (cue->type == OEF2_CUE_STREAM) {
            g_OpBattleStreamOn = 1;
            if (channel == 0) {
                V6_D76F0((sptr)stream, 0);
                g_OpOef2StreamCueRefs[0] = cue;
            } else {
                V6_D76F0(0, (sptr)stream);
                g_OpOef2StreamCueRefs[1] = cue;
            }
        }
    }
}

/* Gives back the SEP data of the users in flags; without users left it is stopped and cleared. */
void op_oef2_sep_free_all(int flags)
{
    Oef2SoundRef *ref = g_OpOef2SepRefTable;
    int i;
    int id;

    for (i = 0; i < OEF2_CUE_CAPACITY; i++, ref++) {
        if (ref->flags & flags) {
            ref->flags &= ~flags;
            if (ref->flags == 0) {
                id = ref->id;
                SndSepStop(id);
                SndSepClear(id);
                ref->id = 0;
            }
        }
    }
}

/* Only relocated SEP pointers carry a readable sound ID. */
int op_oef2_sep_number_get(Oef2SoundCue *cue) {
    if (cue->data.address <= CUE_ADDRESS_FLOOR) {
        return -1;
    }
    return DISC_PTR(SepHeader, cue->data.address)->id;
}

/* A number of the sound bank of a cue. */
int func_002943E0(Oef2SoundCue *cue) {
    if (cue->bankRef.address <= CUE_ADDRESS_FLOOR) {
        return -1;
    }
    return DISC_PTR(SqsBankHdr, cue->bankRef.address)->h2;
}

int op_oef2_sound_cue_push(Oef2SoundCue *cue, int flags)
{
    Oef2SoundQueue *queue = &g_OpOef2SoundQueue;
    u16 count = queue->count;
    int slot;

    if (count >= OEF2_CUE_CAPACITY || cue->type != OEF2_CUE_SEP) {
    fail:
        return -1;
    }
    if (cue->data.address == 0) {
        goto fail; /* DEBT(GOTO): combining the guards moves the return after this load */
    }
    queue->count = count + 1;
    slot = (queue->head + count) & (OEF2_CUE_CAPACITY - 1);
    queue->pending[slot] = cue;
    queue->flags[slot] = flags;
    NO_RESULT;
}

int op_oef2_stream_cue(Oef2SoundCue *cue, int channel, int unusedMask) {
    if (cue->type != OEF2_CUE_STREAM) {
        return -1;
    }
    if (g_OpOef2SoundQueue.streams[channel & 1] != 0) {
        return -1;
    }
    g_OpOef2SoundQueue.streams[channel & 1] = cue;
    return 0;
}

/* Puts the SEP cues from to to of a file into the queue. */
int op_oef2_sound_cue_multi(Oef2Hdr *res, u16 from, u16 to, int flags)
{
    u16 end;
    int i;
    Oef2SoundCue *cue;

    if (res->cnt[OEF2_TABLE_SOUNDS] == 0) {
        return 0;
    }
    end = to + 1;
    if (end >= res->cnt[OEF2_TABLE_SOUNDS]) {
        end = res->cnt[OEF2_TABLE_SOUNDS];
    }
    for (i = from; i < end; i++) {
        cue = op_oef2_a_get(res, OEF2_TABLE_SOUNDS, i);
        if (cue != 0 && cue->type == OEF2_CUE_SEP) {
            op_oef2_sound_cue_push(cue, flags);
        }
    }
    NO_RESULT;
}

/* 0 if nothing waits, else CUE_CHECK_* or the number of cues. A stream whose data has arrived leaves its channel here. */
int op_oef2_sound_cue_check(int unused)
{
    Oef2SoundQueue *queue = &g_OpOef2SoundQueue;
    u16 count = 0;

    if (queue->streams[0] != 0) {
        if (queue->streams[0] != CUE_STREAM_PENDING) {
            return STREAM_WAIT_LOAD;
        }
        if (SndDataSendSync(0)) {
            return STREAM_WAIT_SYNC;
        }
        queue->streams[0] = 0;
    }
    if (queue->streams[1] != 0) {
        if (queue->streams[1] != CUE_STREAM_PENDING) {
            return STREAM_WAIT_LOAD | 1;
        }
        if (SndDataSendSync(0)) {
            return STREAM_WAIT_SYNC | 1;
        }
        queue->streams[1] = 0;
    }
    /* DEBT(FAKE): the test changes nothing; return queue->count or two returns 11 instructions off */
    if (queue->count != 0) {
        count = queue->count;
    }
    return count;
}

int func_00294618(void) {
    return 0;
}

/* Works off everything that waits before it returns. */
void op_oef2_sound_cue_trans(int mask) {
    while (op_oef2_sound_cue_check(mask)) {
        op_oef2_sound_cue_loop();
    }
}

/* Tick one SEP or wave transfer first. The stream channels share the
 * transfer path and are serviced in order once the SEP queue drains. */
void op_oef2_sound_cue_loop(void)
{
    Oef2SoundQueue *queue = &g_OpOef2SoundQueue;
    s8 state;
    int slot;
    Oef2SoundCue *cue;

    if (queue->count != 0) {
        state = queue->phase;
        if (state == CUE_WAIT_SEP) {
            if (SndSyncTrans(0) != 0) {
                return;
            }
            queue->phase = CUE_WAIT_WAVE;
            SndStandbySepWave();
            return;
        }
        if (state == CUE_WAIT_WAVE) {
            if (SndSyncWaveTrans(0) != 0) {
                return;
            }
            queue->phase = CUE_IDLE;
            queue->head++;
            if (--queue->count != 0) {
                goto dispatchSep; /* DEBT(GOTO): avoid a second queue count test on the idle path */
            }
        } else if (state != CUE_START_TRANSFER) {
        dispatchSep:
            queue->phase = CUE_WAIT_SEP;
            slot = queue->head & (OEF2_CUE_CAPACITY - 1);
            cue = queue->pending[slot];
            if (cue == 0) {
                return;
            }
            if (op_oef2_sep_wave_load(cue, queue->flags[slot]) == 0) {
                queue->phase = CUE_WAIT_WAVE;
            }
            return;
        } else {
            queue->phase = CUE_WAIT_SEP;
            return;
        }
    }
    if (queue->streams[0] != 0) {
        if (queue->streams[0] != CUE_STREAM_PENDING) {
            op_oef2_stream_load(queue->streams[0], 0, 0);
            queue->streams[0] = CUE_STREAM_PENDING;
        }
        return;
    }
    if (queue->streams[1] != 0) {
        if (queue->streams[1] != CUE_STREAM_PENDING) {
            op_oef2_stream_load(queue->streams[1], 1, 0);
            queue->streams[1] = CUE_STREAM_PENDING;
        }
    }
}

extern float g_OpCameraMatrix[];
void op_apply_m_w1(Vec4 *dst, const Vec4 *matrix, const Vec4 *src);

/* Distance from the camera to pos. rows[0] is the position in view space, rows[1] the origin. */
static inline float opViewDistance(Vec4 *rows, const float *pos)
{
    op_apply_m_w1(&rows[0], (const Vec4 *)g_OpCameraMatrix, (const Vec4 *)pos);
    MMI_SQ_ZERO(0x10, rows); /* rows[1] */
    return op_length_get(&rows[0].x, &rows[1].x);
}

/* Volume and pan (the result) of a sound at a point: the volume from the distance to the camera, the pan from the direction. The
 * half turn behind the camera mirrors the one in front. volumeScale: 256 is 1. */
int op_3d_vol_pan_get(const float *pos, int volumeScale, int *volume)
{
    Vec4 work[4]; /* DEBT(PADDING): two rows for opViewDistance; rows 2 and 3 are unused, only the size of the frame shows them */
    Op3dSoundParam *param = &g_Op3dSoundParam;
    float value;
    int scaled;
    float angle;

    value = opViewDistance(work, pos) * param->volumeSlope + param->volumeIntercept;
    if (value > param->maxVolume) {
        value = param->maxVolume;
    }
    if (value < param->minVolume) {
        value = param->minVolume;
    }
    scaled = (int)value;
    scaled = (scaled * volumeScale) / CUE_VOLUME_UNITY;
    if (scaled > CUE_VOLUME_MAX) {
        scaled = CUE_VOLUME_MAX;
    }
    *volume = scaled;
    angle = op_deg_get(0, 0.0f, 0.0f, work[0].x, work[0].z);
    /* Fold the rear half of a 4096-unit turn onto the front half. */
    if (angle > TURN_QUARTER && angle < TURN_HALF + TURN_QUARTER) {
        if (angle < TURN_HALF) {
            value = (TURN_HALF - angle) * param->panScale;
        } else {
            value = -((angle - TURN_HALF) * param->panScale);
        }
    } else {
        if (angle < TURN_QUARTER) {
            value = angle * param->panScale;
        } else {
            value = -((TURN_FULL - angle) * param->panScale);
        }
    }
    value += CUE_PAN_CENTER;
    if (value < param->minPan) {
        value = param->minPan;
    }
    if (value > param->maxPan) {
        value = param->maxPan;
    }
    return (int)value;
}

/* Plays a cue: a SEP by its number, a stream on each channel that holds it. Returns 0 if the cue has no known type. The volume comes by
 * address, as op_3d_vol_pan_get gives it; by value op_oef2_se_3d_on is 29 instructions off. */
static inline int opSoundCuePlay(Oef2SoundCue *cue, int pan, const int *volume)
{
    int id;
    int started;

    if (cue->type == OEF2_CUE_SEP) {
        id = op_oef2_sep_number_get(cue);
        if (id >= 0) {
            SndSepPlay(id, pan, *volume);
        }
        return 1;
    }
    if (cue->type == OEF2_CUE_STREAM) {
        started = 0;
        g_OpBattleStreamOn = 1;
        SndStopBattleStream();
        if (g_OpOef2StreamCueRefs[0] == cue) {
            SndStartBattleStream(0, pan, *volume);
            started++;
        }
        if (g_OpOef2StreamCueRefs[1] == cue) {
            SndStartBattleStream(1, pan, *volume);
            started++;
        }
        if (started == 0) {
            DebugPrintf(g_OpStreamFalseFmt, cue);
        }
        return 1;
    }
    return 0;
}

/* Plays a cue at a point, or in the middle without one. Returns 0 if the cue has no known type. */
int op_oef2_se_3d_on(Oef2SoundCue *cue, const float *position, int volumeScale)
{
    int pan;
    int volume;

    if (position != 0) {
        pan = op_3d_vol_pan_get(position, volumeScale, &volume);
    } else {
        volume = volumeScale * CUE_VOLUME_MAX / CUE_VOLUME_UNITY;
        pan = CUE_PAN_CENTER;
    }
    return opSoundCuePlay(cue, pan, &volume);
}

/* Moves a cue that plays. Returns 0 if a SEP cue does not play any more or the type is unknown, always 1 for a stream. */
int op_oef2_se_3d_move(Oef2SoundCue *cue, const float *position, int volumeScale)
{
    int pan;
    int volume;
    int id;

    if (position != 0) {
        pan = op_3d_vol_pan_get(position, volumeScale, &volume);
    } else {
        volume = volumeScale * CUE_VOLUME_MAX / CUE_VOLUME_UNITY;
        pan = CUE_PAN_CENTER;
    }
    if (cue->type == OEF2_CUE_SEP) {
        id = op_oef2_sep_number_get(cue);
        if (id >= 0) {
            if (SndIsSepPlay(id) == 0) {
                return 0;
            }
            SndSepPanDirect(id, pan);
            SndSepVolumeDirect(id, volume);
            return 1;
        }
    }
    if (cue->type == OEF2_CUE_STREAM) {
        SndVagStreamVolumeDirect(volume);
        SndVagStreamPanDirect(pan);
        return 1;
    }
    return 0;
}

/* Plays a cue with a given pan. */
int op_oef2_se_on(Oef2SoundCue *cue, int pan, int volumeScale)
{
    int volume = volumeScale * CUE_VOLUME_MAX / CUE_VOLUME_UNITY;

    return opSoundCuePlay(cue, pan, &volume);
}

void op_oef2_se_fade_out(Oef2SoundCue *cue, int duration)
{
    if (cue->type == OEF2_CUE_SEP) {
        SndSepVolumeTranslate(op_oef2_sep_number_get(cue), duration, 0);
    }
}

#ifndef FFX_TARGET_JP
u8 op_battle_stream_on_get(void) {
    return g_OpBattleStreamOn;
}
#endif

#ifndef FFX_PARTIAL_EE
/* ops_init_work compares exactly seven characters, one int per letter. */
int g_OpUserNameYonishi[7] PAL_DATA("op_user_name") = { 'y', 'o', 'n', 'i', 's', 'h', 'i' };
#endif
