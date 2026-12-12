#ifndef ZSAVELOAD_H
#define ZSAVELOAD_H

#include "xsavegame.h"

struct zSaveLoadGame
{
    char label[64];
    char date[32];
    S32 progress;
    U32 size;
    char thumbIconIndex;
};

struct zSaveLoadUI;

extern S32 g_promptUserSelection;
extern zSaveLoadGame zSaveLoadGameTable[];
extern bool autosaveErrorHack;

void zUpdateThumbIcon();
void zSaveLoad_Tick();
U32 zSaveLoad_poll(S32 retValue);
void zSendEventToThumbIcon(U32 toEvent); // UNUSED
void zSaveLoadInit();
void zSaveLoadGameTableInit(zSaveLoadGame* table);
void zSaveLoadUITableInit(zSaveLoadUI* table);
void zSaveLoad_UIEvent(S32 ui, U32 event);
st_XSAVEGAME_DATA* zSaveLoadSGInit(en_SAVEGAME_MODE mode);
S32 zSaveLoadSGDone(st_XSAVEGAME_DATA* xsgdata);
S32 zSaveLoad_getgame();
S32 zSaveLoad_getcard();
S32 zSaveLoad_getMCavailable();
S32 zSaveLoad_getMCneeded();
S32 zSaveLoad_getMCAccessType();
S32 zSaveLoadGetAutoSaveCard();
S32 format(S32 num, S32 mode);
S32 CardtoTgt(S32 card);
S32 zSaveLoad_CardCount();
S32 zSaveLoad_CardPrompt(S32 mode);
S32 zSaveLoad_CardPromptFormat(S32 mode);
S32 zSaveLoad_CardPromptSpace(S32 mode);
S32 zSaveLoad_CardPromptGames(S32 mode);
S32 zSaveLoad_CardPromptGameSlotEmpty();
S32 zSaveLoad_CardPromptOverwrite();
S32 zSaveLoad_CardPromptOverwriteDamaged();
S32 zSaveLoad_ErrorPrompt(S32 mode);
S32 zSaveLoad_DamagedSaveGameErrorPrompt(S32 mode);
S32 zSaveLoad_CardWrongDeviceErrorPrompt(S32 mode);
S32 zSaveLoad_CardDamagedErrorPrompt(S32 mode);
S32 zSaveLoad_SaveDamagedErrorPrompt(S32 mode);
S32 zSaveLoad_CardYankedErrorPrompt(S32 mode);
S32 zSaveLoad_ErrorFormatPrompt(S32 mode);
S32 zSaveLoad_ErrorFormatCardYankedPrompt(S32 mode);
S32 zSaveLoad_CardCheckSingle(S32 num);
S32 zSaveLoad_CardCheckFormattedSingle(S32 num);
S32 zSaveLoad_CardCheckSpaceSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num);
S32 zSaveLoad_CardCheckSpaceSingle(S32 num);
S32 zSaveLoad_CardCheckGamesSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num);
S32 zSaveLoad_CardCheckGamesSingle(S32 num);
S32 zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num, S32 game);
S32 zSaveLoad_CardCheckSlotEmpty_hasGame(S32 num, S32 game);
S32 zSaveLoad_CardCheckSlotOverwrite_Free(S32 num, S32 game);
S32 zSaveLoad_CardCheck(S32 cardNumber, S32 mode);
S32 zSaveLoad_CardCheckFormatted(S32 cardNumber, S32 mode);
S32 zSaveLoad_CardCheckValid(S32 cardNumber, S32 mode);
S32 zSaveLoad_CardCheckSpace(S32 cardNumber, S32 mode);
S32 zSaveLoad_CardCheckGames(S32 cardNumber, S32 mode);
S32 zSaveLoad_CardCheckGameSlot(S32 cardNumber, S32 gameNumber, S32 mode);
S32 zSaveLoad_CardCheckSlotEmpty(S32 cardNumber, S32 gameNumber);
S32 zSaveLoad_CardCheckSlotOverwrite(S32 cardNumber, S32 gameNumber);
S32 zSaveLoad_CardPick(S32 mode);
#if IN_JUL19
void zSaveLoad_BuildName(char* name_txt, S32 idx);
#else
void zSaveLoad_BuildName(char* name_txt, size_t max_len, S32 idx);
#endif
S32 zSaveLoad_GameSelect(S32 mode);
bool zSaveLoadGetPreAutoSave();
void zSaveLoadPreAutoSave(bool onOff);
void zSaveLoadAutoSaveUpdate();
S32 zSaveLoad_DoAutoSave();
S32 zSaveLoad_SaveGame();
S32 zSaveLoad_LoadGame();
U32 zSaveLoad_LoadLoop();
U32 zSaveLoad_SaveLoop();
void zSaveLoad_DispatchCB(U32 dispatchEvent, const F32* toParam);
S32 xSGT_SaveInfoCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most);
S32 xSGT_SaveProcCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt);
S32 xSGT_SaveInfoPrefsCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most);
S32 xSGT_SaveProcPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt);
S32 xSGT_LoadLoadCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32);
S32 xSGT_LoadPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32);
void zSaveLoad_TriggerAutoSave();

#endif
