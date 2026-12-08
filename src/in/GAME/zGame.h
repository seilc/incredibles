#ifndef ZGAME_H
#define ZGAME_H

#include "types.h"

extern F32 sTimeElapsed;
extern F32 gRealTimeElapsed;
extern S64 sTimeLast;
extern S64 sTimeCurrent;
extern U32 startPressed;
extern U32 gSoak;
extern U32 gzAsyncSceneID;
extern char** soaklevels;
extern S32 enableSuperSoaker;
extern bool gExitAfterPause;

enum pause_ability
{
    PA_NONE,
    PA_MENU,
    PA_STALL
};

void zGameInit(U32 theSceneID);
void zGameExit();
void zGameSetup();
void zGameLoop();
S32 zGameIsPaused();
pause_ability zGameOkToPause();
void zGamePause();
void zGameInitPlayer();
void zGameSetupPlayer();
void zGameDemoText(F32 fTime);

#endif
