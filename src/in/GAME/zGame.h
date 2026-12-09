#ifndef ZGAME_H
#define ZGAME_H

#include "types.h"

struct RwCamera;

extern F32 sTimeElapsed;
extern F32 gRealTimeElapsed;
extern S64 sTimeLast;
extern S64 sTimeCurrent;
extern U32 startPressed;
extern U32 gLevelChanged;
extern U32 gSoak;
extern U32 gzAsyncSceneID;
extern char** soaklevels;
extern S32 enableSuperSoaker;
extern S32 enableMenuMasher;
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
void zGamePauseIfPossible(); // UNUSED
void zGameTakeSnapShot(RwCamera*);
void zGameScreenTransitionBegin();
void zGameScreenTransitionUpdate(F32 percentComplete, char* msg);
void zGameScreenTransitionUpdate(F32 percentComplete, char* msg, U8* rgba);
void zGameScreenTransitionEnd();
void zGameInitPlayer();
void zGameSetupPlayer();
void zGamePreRender();
void zGameDemoText(F32 fTime);

#endif
