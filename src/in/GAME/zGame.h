#ifndef ZGAME_H
#define ZGAME_H

#include "types.h"

extern F32 sTimeElapsed;
extern F32 gRealTimeElapsed;
extern S64 sTimeLast;
extern S64 sTimeCurrent;
extern U32 startPressed;
extern U32 gSoak;

enum pause_ability
{
    PA_NONE,
    PA_MENU,
    PA_STALL
};

S32 zGameIsPaused();
pause_ability zGameOkToPause();
void zGamePause();
void zGameInitPlayer();
void zGameSetupPlayer();
void zGameDemoText(F32 fTime);

#endif
