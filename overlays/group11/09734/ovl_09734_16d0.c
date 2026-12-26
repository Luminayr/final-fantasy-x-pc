#include "particle_runtime.h"
#include "common.h"
#include "ffx/oef2_sound.h"

extern Oef2SoundCue *g_sound_cue_0;
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern float g_reaper_scale;
extern float g_finger_beam_scale;
extern float g_finger_beam_offset_y;
extern float g_reaper_pos[4];

void sceVu0CopyVector(void *, void *);

s32 doom_finger_beam_part0_init(Slot80 *slot) {
    float soundPos[4];
    float scale;

    {
        DISC_WORD(PppPdt) *parts = DISC_PTR(DISC_WORD(PppPdt), g_particle_cfg->parts);
        g_PppCurrentHeapMgr = &g_particle_heap_mgr;
        _pppStartPart(slot, 0x1000, DISC_PTR(PppPdt, parts[0]), 1);
    }
    scale = g_finger_beam_scale;
    slot->pose.angles[0] = 0;
    slot->pose.angles[1] = 0;
    slot->pose.angles[2] = 0;
    slot->pose.angles[3] = 1;
    slot->pose.scale[0] = scale;
    slot->pose.scale[1] = scale;
    slot->pose.scale[2] = scale;
    slot->pose.scale[3] = 1.0f;
    sceVu0CopyVector(soundPos, g_reaper_pos);
    soundPos[1] = g_reaper_pos[1] + g_finger_beam_offset_y * g_reaper_scale;
    op_oef2_se_3d_on(g_sound_cue_0, soundPos, 256);
    return 1;
}
