/* Summoning Bahamut: two particles of the ascent fade out in 10 steps and are freed. Used by 09212 and 09631; the
 * includer defines SHARED_FN and SHARED_S1 to SHARED_S4, and declares EFFECT_SCRIPT_RUNNING, EffectScript and
 * FadeActor. */
#ifndef SHARED_S4
#define SHARED_S4 FadeScene      /* the scene type */
#endif

void SHARED_FN(EffectScript *a0)
{
    SHARED_S4 *scene = (SHARED_S4 *)SHARED_S1;
    int cnt = a0->reg[0].number;

    cnt--;
    if (cnt == 0) {
        SHARED_S2(SHARED_S3, &scene->actors[3]);
        SHARED_S2(SHARED_S3, &scene->actors[4]);
        a0->state = EFFECT_SCRIPT_RUNNING;
    } else {
        int d = 10;
        int val;
        FadeActor *obj;

        a0->reg[0].number = cnt;
        val = (cnt << 12) / d;
        obj = &scene->actors[3];
        obj->channels[2] = val;
        obj->channels[1] = val;
        obj->channels[0] = val;
        obj = &scene->actors[4];
        obj->channels[2] = val;
        obj->channels[1] = val;
        obj->channels[0] = val;
    }
}
