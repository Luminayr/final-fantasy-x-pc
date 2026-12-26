/* Effect 09437 (Blitz Ace): the start values. The partner is the woman of the party with the highest affection; her
 * voice is loaded here. If there is none, the scene goes on without a partner. */
#include "common.h"
#include "scene.h"

extern s32 g_partner_voice_cue_ids[];
extern s32 g_caster_motion_seq_done;
extern s32 g_partner_motion_seq_done;

extern int MsGetChrModelID(s32);

void blitz_ace_init_state(void)
{
    BlitzAceWork *work = g_scene_work;
    s32 partner;

    effect_target_get_pos(-1, &work->origin, 0);
    work->yaw = effect_target_get_yaw(-1);
    partner = MsEffectChrGetLoveLoveMax();
    if (partner >= 0) {
        work->partner = partner;
        work->partnerModel = MsGetChrModelID(partner);
        work->partnerVoice = g_partner_voice_cue_ids[partner];
        effect_sound_stream_cue(&g_effect_oef2_data, work->partnerVoice, 0);
    } else {
        work->partnerModel = -1;
    }
    work->finished = 0;
    work->afterimage = -1;
    g_caster_motion_seq_done = 1;
    g_partner_motion_seq_done = 1;
    effect_overdrive_slot_reset();
}
