#ifndef FFX_TEXT_H
#define FFX_TEXT_H

/* Name or description of a character, and a message text in the usual color with a shadow: two functions. */

void *MsGetMenuChrInfo(int id, int kind);
int TOMkpBaseMesFontPlain(void *text, int x, int y); /* no return value */

#endif
