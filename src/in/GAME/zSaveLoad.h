#ifndef ZSAVELOAD_H
#define ZSAVELOAD_H

#include "types.h"

#include <stddef.h>

struct zSaveLoadGame
{
    char label[64];
    char date[32];
    S32 progress;
    U32 size;
    char thumbIconIndex;
};

extern S32 g_promptUserSelection;
extern zSaveLoadGame zSaveLoadGameTable[];
extern bool autosaveErrorHack;

S32 zSaveLoad_getgame();
S32 zSaveLoad_getcard();
S32 zSaveLoad_getMCavailable();
S32 zSaveLoad_getMCneeded();
S32 zSaveLoad_getMCAccessType();
S32 zSaveLoadGetAutoSaveCard();
void zSaveLoad_BuildName(char* name_txt, size_t max_len, S32 idx);
U32 zSaveLoad_LoadLoop();
U32 zSaveLoad_SaveLoop();
void zSaveLoad_DispatchCB(U32 dispatchEvent, const F32* toParam);
void zSaveLoad_TriggerAutoSave();
void zSaveLoadPreAutoSave(bool onOff);

#endif
