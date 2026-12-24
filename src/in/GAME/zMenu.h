#ifndef ZMENU_H
#define ZMENU_H

#include "types.h"

S32 zMenuRunning();
#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zMenuInit(U32 theSceneID);
#else
void zMenuInitLoad(U32 theSceneID);
void zMenuInitSetMode(U32);
#endif
void zMenuExit();
void zMenuSetup();
#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zMenuLoop();
#else
U32 zMenuLoop(S32 force_draw_black);
#endif
#if GAMECUBE
S32 zMenuGetCorruptFile(char (*fileName)[64]);
#endif
S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles);
U32 zMenuGetBadCard();
#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController);
#else
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController, bool displayDemoBlink);
#endif
S32 zMenuIsFirstBoot();
void zMenuFirstBootSet(S32 val);
void zMenuPause(bool bPause);
void zMenuAllowAtract(bool allowAttract);

#endif
