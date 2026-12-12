#ifndef ZMENU_H
#define ZMENU_H

#include "types.h"

S32 zMenuRunning();
void zMenuInit(U32 theSceneID);
void zMenuInitLoad(U32 theSceneID);
void zMenuInitSetMode(U32);
void zMenuExit();
void zMenuSetup();
#if IN_JUL19
U32 zMenuLoop();
#else
U32 zMenuLoop(S32 force_draw_black);
#endif
S32 zMenuGetCorruptFile(char (*fileName)[64]);
S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles);
U32 zMenuGetBadCard();
#if IN_JUL19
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
