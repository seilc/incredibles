#ifndef ITIME_H
#define ITIME_H

#include "types.h"

typedef long iTime; // GUESSED NAME

// GUESSED NAMES
#define ITIME_TICKS_PER_SEC 9216000.0f
#define iTimeFromSec(sec) ((iTime)((sec) * ITIME_TICKS_PER_SEC))

void iTimeInit();
iTime iTimeGet();
F32 iTimeDiffSec(iTime time);
F32 iTimeDiffSec(iTime t0, iTime t1);
F32 iTimeGetGame();
void iTimeGameAdvance(F32 elapsed);
void iTimeSetGame(F32 time);
void iProfileClear(U32 sceneID);
void iFuncProfileDump();
char* iFuncProfileFindFunction(U32, U32* offset);

#endif
