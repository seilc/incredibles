#ifndef ICUTSCENE_H
#define ICUTSCENE_H

#include "types.h"

#include <rpworld.h>

struct xCutscene;

void iCSSoundSetup(xCutscene* csn);
U32 iCSFileOpen(xCutscene* csn);
void iCSFileAsyncRead(xCutscene* csn, void* dest, U32 size);
void iCSFileClose(xCutscene* csn);
S32 iCSLoadStep(xCutscene* csn);
void iCutsceneSkinInstanceHack(RpAtomic* atomic, bool enable_hack);

#endif
