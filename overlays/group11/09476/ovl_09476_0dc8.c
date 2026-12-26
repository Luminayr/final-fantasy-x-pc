#include "../../ribbon.h"

void wakizashi_ribbon_init(Ribbon *ribbon)
{
    ribbon->colors[0].packed = 0x00808000;
    ribbon->colors[1].packed = 0x80808060;
    ribbon->next = 0;
    ribbon->count = 0;
}
