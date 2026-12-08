#ifndef ZGAME_H
#define ZGAME_H

#include "types.h"

extern F32 sTimeElapsed;
extern F32 gRealTimeElapsed;
extern S64 sTimeLast;
extern S64 sTimeCurrent;
extern U32 startPressed;
extern U32 gSoak;

S32 zGameIsPaused();
void zGameInitPlayer();
void zGameSetupPlayer();
void zGameDemoText(F32 fTime);

#endif
