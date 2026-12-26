#include "externs.h"
#include "looping_particle.h"

extern void effect_chr_build_mdc_delhide(void);

int particle_free_pobject_done(Slot80 *part)
{
    return FreePart(part);
}

int reaper_fade_init(void)
{
    effect_chr_build_mdc_delhide();
    g_reaper_alpha = 1.0f;
    return 1;
}
