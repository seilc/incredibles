#include "xCommon.h"
#include "zSaveLoad.h"

#include "iCamera.h"
#include "isavegame.h"
#include "iTime.h"
#include "iTRC.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xHudText.h"
#include "xPad.h"
#include "xsavegame.h"
#include "xsavegamepv.h"
#include "xserializer.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "xTextAsset.h"
#include "xutil.h"
#include "zCam.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUI.h"
#include "zUIIncredibles.h"
#include "zUIText.h"

#if IN_JUL19
#include "decomp.h"
#endif

#include <stdio.h>
#include <string.h>

#define MAX_GAMESLOTS 3

enum
{
    SL_FALSE,
    SL_TRUE,
    SL_CANCEL
};

enum
{
    SL_UI_LD_GAMESLOT_GROUP,
    SL_UI_LD_MC_GROUP,
    SL_UI_LOADSAVE_FORMATPROMPT_GROUP,
    SL_UI_LOADSAVE_MCMISSING_GROUP,
    SL_UI_LD_MC_1,
    SL_UI_LD_MC_2,
    SL_UI_LD_SLOT0,
    SL_UI_LD_SLOT1,
    SL_UI_LD_SLOT2,
    SL_UI_LD_GAMESLOT_3,
    SL_UI_LD_GAMESLOT_4,
    SL_UI_LD_GAMESLOT_5,
    SL_UI_LD_GAMESLOT_6,
    SL_UI_LD_GAMESLOT_7,
    SL_UI_LOAD_FORMATPROMPT,
    SL_UI_SAVE_FORMATYES,
    SL_UI_SAVE_FORMATNO,
    SL_UI_SAVE_MCMISSING,
    SL_UI_LOAD_NOGAMES,
    SL_UI_LOAD_NOGAME,
    SL_UI_START_GROUP,
    SL_UI_SV_GAMESLOT_GROUP,
    SL_UI_SV_MC_GROUP,
    SL_UI_SV_MC_1,
    SL_UI_SV_MC_2,
    SL_UI_SV_SLOT0,
    SL_UI_SV_SLOT1,
    SL_UI_SV_SLOT2,
    SL_UI_SV_GAMESLOT_3,
    SL_UI_SV_GAMESLOT_4,
    SL_UI_SV_GAMESLOT_5,
    SL_UI_SV_GAMESLOT_6,
    SL_UI_SV_GAMESLOT_7,
    SL_UI_SAVE_FORMATPROMPT,
    SL_UI_SAVE_OVERWRITE,
#if !IN_RETAIL || (PAL && ENGLISH)
    SL_UI_SAVE_MCDAMAGED,
#else
    SL_UI_OVERWRITE_DAMAGED,
#endif
    SL_UI_LOADSAVE_MCMISSING_GROUP_2,
    SL_UI_SAVE_NOSPACE,
    SL_UI_SAVE_NOSPACEGAME,
    SL_UI_LOAD_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE_2,
    SL_UI_LOAD_BADLOAD,
    SL_UI_SAVE_BADSAVE,
    SL_UI_LOAD_BADFORMAT,
    SL_UI_LOAD_BADFORMATNOMC,
    SL_UI_SAVE_BADFORMAT,
    SL_UI_SAVE_BADFORMATNOMC,
    SL_UI_LOAD_FORMATCONFIRM,
    SL_UI_SAVE_FORMATCONFIRM,
    SL_UI_SAVE_FORMATGROUP,
    SL_UI_SAVE_DISKFREE,
    SL_UI_SAVE_DISKFREE_2,
    SL_UI_SAVE_DAMAGEDMC,
    SL_UI_SAVE_CARDYANKED,
    SL_UI_LOAD_MCDAMAGED,
    SL_UI_SAVE_MCDAMAGED_2,
    SL_UI_SAVE_CARDWRONGDEVICE,
    SL_UI_SAVE_CARDWRONGDEVICE_2,
    SL_UI_LOAD_DAMAGEDSAVE,
    SL_UI_LOAD_DAMAGEDSAVE_2,
    SL_UI_SAVE_OVERWRITE_GROUP,
    SL_UI_SAVE_OVERWRITE_NO,
    SL_UI_PREV_SCREEN_HANDLER,
    SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_PROMPT_CONTROLLER,
    SL_UI_SAVE_COMPLETED,
#if !IN_JUL19
    SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER,
    SL_UI_LOAD_COMPLETED,
#endif
#if IN_RETAIL
    SL_UI_MC_NOW_CHECKING,
    SL_UI_LOAD_NOFORMAT,
#endif
    SL_UI_COUNT
};

struct zSaveLoadUI
{
    U32 entry;
    U32 nameID;
    char* name;
};

static U32 saveSuccess;
static F32 saveload_time_elapsed = 0.01f;
static F32 saveload_time_last;
static F32 saveload_time_current;
static S32 currentCard = -1;
static S32 currentGame = -1;
static S32 saveLoadPromptSel;
static S32 badCard;
#if !IN_JUL19
static U32 startSceneID;
#endif
static S32 sAvailable;
static S32 sNeeded;
static S32 sAccessType;
static F32 dontPoll = 1.0f;
S32 autoSaveCard = -1;
#if !IN_JUL19
S32 prevSelectCard = -1;
S32 prevSelectGame = -1;
#endif

namespace {
bool sIsLoading = true;
S32 loadState;
S32 saveState;
} // namespace

static char currSceneStr[32] = "TEMP";
static char sceneRead[32] = "0000";
S32 g_promptUserSelection = -1;

zSaveLoadUI zSaveLoadUITable[SL_UI_COUNT + 1] = {
    { SL_UI_LD_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_LD_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_LOADSAVE_FORMATPROMPT_GROUP, 0, "UI LOADSAVE FORMATPROMPT GROUP" },
    { SL_UI_LOADSAVE_MCMISSING_GROUP, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_LD_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_LD_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_LD_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_LD_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_LD_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_LD_GAMESLOT_3, 0, "ld gameslot 3" },
    { SL_UI_LD_GAMESLOT_4, 0, "ld gameslot 4" },
    { SL_UI_LD_GAMESLOT_5, 0, "ld gameslot 5" },
    { SL_UI_LD_GAMESLOT_6, 0, "ld gameslot 6" },
    { SL_UI_LD_GAMESLOT_7, 0, "ld gameslot 7" },
    { SL_UI_LOAD_FORMATPROMPT, 0, "UI TXT LOAD FORMATPROMPT" },
    { SL_UI_SAVE_FORMATYES, 0, "UI SAVE FORMATYES TEXT" },
    { SL_UI_SAVE_FORMATNO, 0, "UI SAVE FORMATNO TEXT" },
    { SL_UI_SAVE_MCMISSING, 0, "UI TXT SAVE MCMISSING" },
    { SL_UI_LOAD_NOGAMES, 0, "UI TXT LOAD NOGAMES" },
    { SL_UI_LOAD_NOGAME, 0, "UI TXT LOAD NOGAME" },
    { SL_UI_START_GROUP, 0, "start group" },
    { SL_UI_SV_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_SV_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_SV_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_SV_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_SV_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_SV_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_SV_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_SV_GAMESLOT_3, 0, "sv gameslot 3" },
    { SL_UI_SV_GAMESLOT_4, 0, "sv gameslot 4" },
    { SL_UI_SV_GAMESLOT_5, 0, "sv gameslot 5" },
    { SL_UI_SV_GAMESLOT_6, 0, "sv gameslot 6" },
    { SL_UI_SV_GAMESLOT_7, 0, "sv gameslot 7" },
    { SL_UI_SAVE_FORMATPROMPT, 0, "UI TXT SAVE FORMATPROMPT" },
    { SL_UI_SAVE_OVERWRITE, 0, "UI TXT SAVE OVERWRITE" },
#if !IN_RETAIL || (PAL && ENGLISH)
    { SL_UI_SAVE_MCDAMAGED, 0, "UI TXT SAVE MCDAMAGED" },
#else
    { SL_UI_OVERWRITE_DAMAGED, 0, "UI TXT OVERWRITE DAMAGED" },
#endif
    { SL_UI_LOADSAVE_MCMISSING_GROUP_2, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_SAVE_NOSPACE, 0, "UI TXT SAVE NOSPACE" },
    { SL_UI_SAVE_NOSPACEGAME, 0, "UI TXT SAVE NOSPACEGAME" },
    { SL_UI_LOAD_DONTREMOVE, 0, "UI TXT LOAD DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE_2, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_LOAD_BADLOAD, 0, "UI TXT LOAD BADLOAD" },
    { SL_UI_SAVE_BADSAVE, 0, "UI TXT SAVE BADSAVE" },
    { SL_UI_LOAD_BADFORMAT, 0, "UI TXT LOAD BADFORMAT" },
    { SL_UI_LOAD_BADFORMATNOMC, 0, "UI TXT LOAD BADFORMATNOMC" },
    { SL_UI_SAVE_BADFORMAT, 0, "UI TXT SAVE BADFORMAT" },
    { SL_UI_SAVE_BADFORMATNOMC, 0, "UI TXT SAVE BADFORMATNOMC" },
    { SL_UI_LOAD_FORMATCONFIRM, 0, "UI LOAD FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATCONFIRM, 0, "UI SAVE FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATGROUP, 0, "UI SAVE FORMATGROUP" },
    { SL_UI_SAVE_DISKFREE, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DISKFREE_2, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DAMAGEDMC, 0, "UI TXT SAVE DAMAGEDMC" },
    { SL_UI_SAVE_CARDYANKED, 0, "UI TXT SAVE CARDYANKED" },
#if IN_JUL19
    { SL_UI_LOAD_MCDAMAGED, 0, "UI TXT SAVE MCDAMAGED" },
#else
    { SL_UI_LOAD_MCDAMAGED, 0, "UI TXT LOAD MCDAMAGED" },
#endif
    { SL_UI_SAVE_MCDAMAGED_2, 0, "UI TXT SAVE MCDAMAGED" },
    { SL_UI_SAVE_CARDWRONGDEVICE, 0, "UI TXT SAVE CARDWRONGDEVICE" },
    { SL_UI_SAVE_CARDWRONGDEVICE_2, 0, "UI TXT SAVE CARDWRONGDEVICE" },
#if IN_JUL19
    { SL_UI_LOAD_DAMAGEDSAVE, 0, "UI TXT LOAD BADLOAD" },
    { SL_UI_LOAD_DAMAGEDSAVE_2, 0, "UI TXT LOAD BADLOAD" },
#else
    { SL_UI_LOAD_DAMAGEDSAVE, 0, "UI TXT LOAD DAMAGEDSAVE" },
    { SL_UI_LOAD_DAMAGEDSAVE_2, 0, "UI TXT LOAD DAMAGEDSAVE" },
#endif
    { SL_UI_SAVE_OVERWRITE_GROUP, 0, "UI SAVE OVERWRITE GROUP" },
    { SL_UI_SAVE_OVERWRITE_NO, 0, "UI SAVE OVERWRITE NO TEXT" },
    { SL_UI_PREV_SCREEN_HANDLER, 0, "UI PREV SCREEN HANDLER" },
    { SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE OKBACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE BACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_PROMPT_CONTROLLER, 0, "UI LOADSAVE PROMPT CONTROLLER" },
    { SL_UI_SAVE_COMPLETED, 0, "UI TXT SAVE COMPLETED" },
#if !IN_JUL19
    { SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, 0, "UI LOADSAVE YESNO PROMPT CONTROLLER" },
    { SL_UI_LOAD_COMPLETED, 0, "UI TXT LOAD COMPLETED" },
#endif
#if IN_RETAIL
    { SL_UI_MC_NOW_CHECKING, 0, "UI TXT MC NOW CHECKING" },
    { SL_UI_LOAD_NOFORMAT, 0, "UI TXT LOAD NOFORMAT" },
#endif
    { 0, 0, NULL },
};

zSaveLoadGame zSaveLoadGameTable[MAX_GAMESLOTS];

static bool IsValidName(char* name);

namespace {
S64 promptStartTime;
#if !IN_JUL19
bool promptActive;
bool promptExiting;

void WaitForPreviousPrompt(bool replace)
{
    if (replace) {
        g_promptUserSelection = -1;
    }
    while ((!replace || promptExiting) && promptActive) {
        zSaveLoad_Tick();
    }
    promptActive = true;
}
#endif

#if IN_JUL19
void EnablePSH()
{
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
}

void DisablePSH()
{
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
}
#endif

void DisplayPrompt(S32 prompt, U32 textID, bool replace)
{
#if IN_JUL19
    zUIText* uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE PROMPT TEXT"));
#else
    WaitForPreviousPrompt(replace);

    zUIText* uiText = NULL;
    switch (prompt) {
    case SL_UI_LOADSAVE_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE PROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE BACKPROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE OKBACKPROMPT TEXT"));
        break;
    case SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER:
        uiText = (zUIText*)zSceneFindObject(xStrHash("UI LOADSAVE YESNOPROMPT TEXT"));
        break;
    }

    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = uiText->GetAsset();
        if (asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
#endif

    uiText->SetText(xTextFindString(zSaveLoadUITable[textID].nameID));
    zSaveLoad_UIEvent(prompt, eEventUISignalActivateScreen);
#if IN_JUL19
    if (replace) {
        DisablePSH();
    }
#endif
    if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER) {
        promptStartTime = iTimeGet();
    }
}

void HidePrompt(S32 prompt, bool wait)
{
#if IN_JUL19
    if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER) {
        S64 now = iTimeGet();
        U32 spins = 0; // GUESSED NAME
        while (iTimeDiffSec(promptStartTime, now) < 3.0f) {
            if (spins % 200 == 0) {
                zSaveLoad_Tick();
                now = iTimeGet();
            }
            spins++;
        }
    } else {
        return;
    }
    zSaveLoad_UIEvent(prompt, eEventUISignalDeactivateScreen);
#else
    if (promptActive) {
        if (prompt == SL_UI_LOADSAVE_PROMPT_CONTROLLER && wait) {
            S64 now = iTimeGet();
#if JAPANESE && IN_RETAIL
            while (iTimeDiffSec(promptStartTime, now) < 2.0f) {
#else
            while (iTimeDiffSec(promptStartTime, now) < 3.0f) {
#endif
                zSaveLoad_Tick();
                now = iTimeGet();
            }
        }
        zSaveLoad_UIEvent(prompt, eEventUISignalDeactivateScreen);
    }
#endif
}

void WaitAndSpin(F32 sec)
{
    S64 startTime = iTimeGet();
    S64 now = startTime;
    while (iTimeDiffSec(startTime, now) < sec) {
        zSaveLoad_Tick();
        now = iTimeGet();
    }
}

void UnselectGameSlot(bool resetMotion)
{
    zUI* gc0 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUI* gc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUI* gc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));
    if (gc0 && gc0->selected)
        zSaveLoad_UIEvent(SL_UI_LD_SLOT0, eEventUIUnselect);
    if (gc1 && gc1->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIResetMotion);
    }
    if (gc2 && gc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIResetMotion);
    }
}

} // namespace

void zUpdateThumbIcon()
{
    S32 i, start, end;
    if (gGameMode == eGameMode_Load) {
        start = SL_UI_LD_SLOT0;
        end = SL_UI_LD_GAMESLOT_3;
    } else {
        start = SL_UI_SV_SLOT0;
        end = SL_UI_SV_GAMESLOT_3;
    }
    for (i = start; i <= end; i++) {
    }
}

void zSaveLoad_Tick()
{
    saveload_time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();

    saveload_time_elapsed = saveload_time_current - saveload_time_last;
    if (saveload_time_elapsed < 0.0f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
    }
    else if (saveload_time_elapsed > 0.1f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
    }

    dontPoll -= saveload_time_elapsed;

    saveload_time_last = saveload_time_current;

    sTimeCurrent = iTimeGet();
    sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);
    sTimeLast = sTimeCurrent;

    xPadUpdate(globals.currentActivePad, saveload_time_elapsed);

    iTRC_CHECK();

    xDrawBegin();

    zSceneUpdate(saveload_time_elapsed);

    xMat4x3 playerMat = *xEntGetFrame(ZPLAYER);
    playerMat.pos.y += 0.6f;
    xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, globals.cam->vel);
    xVec3 playerVel = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos) / sTimeElapsed;
    xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);
    xSndMgrUpdate();

    if (gGameMode == eGameMode_Save && gGameState) {
        zHud::hud_system::instance().update(sTimeElapsed);
    }

    zCamUpdate(saveload_time_elapsed);
    zCamPrepareRender();
    zCamBeginRender();
    zUpdateThumbIcon();
    zSceneRender();
    xDebugUpdate();
    xDrawEnd();
    zCamEndRender();

    iCameraShowRaster(globals.screen->icam);
    gFrameCount++;
}

U32 zSaveLoad_poll(S32 retValue)
{
    if (dontPoll < 0.0f) {
        dontPoll = 1.0f;
        S32 val = zSaveLoad_CardCheckSingle(currentCard);
        if (!val) {
            saveLoadPromptSel = retValue;
            currentGame = 0;
#if IN_RETAIL
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            if (autodata) {
                autodata->Discard();
            }
#endif
        }
        return 1;
    }
#if IN_JUL19
    return 1;
#else
    return 0;
#endif
}

// UNUSED: needed to match (code from BFBB GC)
void zSendEventToThumbIcon(U32 toEvent)
{
    zEntEvent(zSceneFindObject(xStrHash(gGameMode == eGameMode_Load ? "MNU3 THUMBICON" : "MNU4 THUMBICON")), toEvent);
}

void zSaveLoadInit()
{
    zSaveLoadUITableInit(zSaveLoadUITable);
    zSaveLoadGameTableInit(zSaveLoadGameTable);
}

void zSaveLoadGameTableInit(zSaveLoadGame* table)
{
    for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
        table[i].label[0] = '\0';
        table[i].date[0] = '\0';
        table[i].progress = 0;
        table[i].size = 0;
        table[i].thumbIconIndex = 0;
    }
}

void zSaveLoadUITableInit(zSaveLoadUI* table)
{
    for (S32 i = 0; i < SL_UI_COUNT; i++) {
        table[i].nameID = xStrHash(table[i].name);
    }
}

void zSaveLoad_UIEvent(S32 ui, U32 event)
{
    U32 id = zSaveLoadUITable[ui].nameID;
    xBase* sendTo = zSceneFindObject(id);
    zEntEvent(sendTo, event);
#if IN_JUL19
    if (ui == SL_UI_LD_MC_GROUP || ui == SL_UI_SV_MC_GROUP) {
        if (event == eEventUIFocusOn_Select || event == eEventUIFocusOn || event == eEventVisible) {
            EnablePSH();
        } else if (event == eEventUIFocusOff_Unselect || event == eEventUIFocusOff ||
                   event == eEventUIFocusOff_Unselect_Invisible || event == eEventInvisible) {
            DisablePSH();
        }
    }
#endif
}

st_XSAVEGAME_DATA* zSaveLoadSGInit(en_SAVEGAME_MODE mode)
{
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    if (mode == XSG_MODE_LOAD)
#if IN_JUL19
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_DONTREMOVE, true);
#else
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_DONTREMOVE, false);
#endif
    else
#if IN_JUL19
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_DONTREMOVE, true);
#else
        DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_DONTREMOVE, false);
#endif
#if IN_JUL19
    for (S32 i = 0; i < 801; i++) { // GUESSED NAME
        if (i % 200 == 0) {
            zSaveLoad_Tick();
        }
    }
#else
    WaitAndSpin(1.0f);
#endif
    return xSGInit(mode);
}

S32 zSaveLoadSGDone(st_XSAVEGAME_DATA* xsgdata)
{
    HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, false);
    return xSGDone(xsgdata);
}

S32 zSaveLoad_getgame()
{
    return currentGame;
}

S32 zSaveLoad_getcard()
{
    return currentCard;
}

S32 zSaveLoad_getMCavailable()
{
    return sAvailable;
}

S32 zSaveLoad_getMCneeded()
{
    return sNeeded;
}

S32 zSaveLoad_getMCAccessType()
{
    return sAccessType;
}

S32 zSaveLoadGetAutoSaveCard()
{
    return autoSaveCard;
}

S32 format(S32 num, S32 mode)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = zSaveLoadSGInit(mode == 1 ? XSG_MODE_LOAD : XSG_MODE_SAVE);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGTgtSelect(ldinst, num);
        rc = xSGTgtFormatTgt(ldinst, num);
        zSaveLoadSGDone(ldinst);
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = 5;
            break;
        }
        if (rc == 0) {
            zSaveLoad_ErrorFormatPrompt(mode);
        }
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            zSaveLoadSGDone(ldinst);
            rc = 5;
            break;
        }
        if (tgtslot ^ num) { zSaveLoadSGDone(ldinst); break; }
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtFormatTgt(ldinst, 0);
        zSaveLoadSGDone(ldinst);
#if !IN_RETAIL
        if (rc == 0) {
#else
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = 5;
            break;
        } else if (rc == 0) {
#endif
            zSaveLoad_ErrorFormatPrompt(mode);
        }
        break;
    }
    case 0:
        rc = 5;
        zSaveLoadSGDone(ldinst);
        break;
    }
    return rc;
}

S32 CardtoTgt(S32 card)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return card;
    case 1:
        xSGDone(ldinst);
        return 0;
    case 0:
        xSGDone(ldinst);
        return -1;
    }
    return -1;
}

S32 zSaveLoad_CardCount()
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    xSGDone(ldinst);
    if (tgtcnt) {
        return 1;
    }
    return 0;
}

S32 zSaveLoad_CardPrompt(S32 mode)
{
    if ((mode == 1 && loadState == 0) || (mode == 0 && saveState == 0)) {
#if IN_JUL19
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, false);
#else
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, true);
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
#if IN_RETAIL
        UnselectGameSlot(false);
#endif
    } else {
        DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_MCMISSING, true);
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if !IN_JUL19
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
#if IN_RETAIL
        UnselectGameSlot(false);
#endif
    }
#if JAPANESE && IN_RETAIL
    zSaveLoad_UIEvent(SL_UI_LOADSAVE_PROMPT_CONTROLLER, eEventInvisible);
    HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    if ((mode == 1 && loadState == 0) || (mode == 0 && saveState == 0)) {
#if IN_JUL19
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, false);
#else
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#endif
    } else {
        HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#if !IN_RETAIL
        zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#endif
    }
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptFormat(S32 mode)
{
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_FORMATPROMPT, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_SAVE_FORMATPROMPT, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_JUL19
        zSaveLoad_poll(3);
#elif JAPANESE && IN_RETAIL
        zSaveLoad_poll(4);
#else
        if (zSaveLoad_poll(4)) {
            g_promptUserSelection = 2;
        }
#endif
    }
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
#endif
#if !(JAPANESE && IN_RETAIL)
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptSpace(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, true);
#elif !(JAPANESE && IN_RETAIL)
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, false);
#endif
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
#endif
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#if JAPANESE && IN_RETAIL
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_NOSPACE, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_JUL19 || (JAPANESE && IN_RETAIL)
        zSaveLoad_poll(3);
#endif
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn);
#else
    if (currentGame >= 0) {
        zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn);
    }
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptGames(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAMES, true);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAMES, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(3);
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOn_Select);
#else
    zSaveLoad_UIEvent(currentCard + SL_UI_LD_MC_1, eEventUIFocusOn);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptGameSlotEmpty()
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAME, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_NOGAME, false);
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
#if IN_RETAIL
        zSaveLoad_poll(5);
#endif
    }
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
#else
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptOverwrite()
{
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
    DisplayPrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, SL_UI_SAVE_OVERWRITE, true);
#else
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_SAVE_OVERWRITE, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(5);
    }
#if IN_JUL19
    HidePrompt(SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, true);
    switch (currentGame) {
    case 0:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
        break;
    case 1:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT1, eEventUIFocusOn_Select);
        break;
    case 2:
        zSaveLoad_UIEvent(SL_UI_SV_SLOT2, eEventUIFocusOn_Select);
        break;
    }
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptOverwriteDamaged()
{
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
#if !IN_RETAIL || (PAL && ENGLISH)
    zSaveLoad_UIEvent(SL_UI_SAVE_MCDAMAGED, eEventUIFocusOn_Select);
#else
    DisplayPrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, SL_UI_OVERWRITE_DAMAGED, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        zSaveLoad_poll(5);
    }
#if !IN_RETAIL || (PAL && ENGLISH)
    zSaveLoad_UIEvent(SL_UI_SAVE_MCDAMAGED, eEventUIFocusOff_Unselect);
#else
    HidePrompt(SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_ErrorPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    if (mode == 0) {
        zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
    }
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1)
        zSaveLoad_Tick();
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
    return saveLoadPromptSel;
}

S32 zSaveLoad_DamagedSaveGameErrorPrompt(S32 mode)
{
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_LOAD_DAMAGEDSAVE_2, eEventUIFocusOn_Select);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_LOAD_DAMAGEDSAVE, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
#if IN_JUL19
    zSaveLoad_UIEvent(SL_UI_LOAD_DAMAGEDSAVE_2, eEventUIFocusOff_Unselect);
#else
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardWrongDeviceErrorPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, true);
#else
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardDamagedErrorPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_SaveDamagedErrorPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_DAMAGEDMC, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(false);
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_DAMAGEDMC, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardYankedErrorPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_CARDYANKED, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, SL_UI_SAVE_CARDYANKED, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return saveLoadPromptSel;
}

S32 zSaveLoad_ErrorFormatPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, true);
#else
    DisplayPrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, false);
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if JAPANESE && IN_RETAIL
    // BUG: SL_UI_LD_GAMESLOT_GROUP, not SL_UI_LD_MC_GROUP
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#endif
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return 6;
}

S32 zSaveLoad_ErrorFormatCardYankedPrompt(S32 mode)
{
#if IN_JUL19
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, true);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
    DisplayPrompt(
        SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, mode == 1 ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, false);
#endif
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    HidePrompt(SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, true);
#if !IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#if JAPANESE && IN_RETAIL
    // BUG: SL_UI_LD_GAMESLOT_GROUP, not SL_UI_LD_MC_GROUP
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#endif
    zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
#endif
    return 6;
}

S32 zSaveLoad_CardCheckSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    S32 tgtslot, card;
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return 1;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        xSGDone(ldinst);
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            if (card == num) {
                return 9;
            }
        }
        if (tgtslot == num) {
            return 1;
        }
        return 0;
    case 0:
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            xSGDone(ldinst);
            return card == num ? 9 : 0;
        }
        xSGDone(ldinst);
        return 0;
    }
    return -1;
}

S32 zSaveLoad_CardCheckFormattedSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = xSGTgtIsFormat(ldinst, num);
        switch (rc) {
        case -1:
            rc = 7;
            break;
        case 1:
            rc = 1;
            break;
        default:
            rc = 0;
            break;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = -1;
            break;
        }
        if (tgtslot ^ num) break;
        rc = xSGTgtIsFormat(ldinst, 0);
        switch (rc) {
        case -1:
            rc = 7;
            break;
        case 1:
            rc = 1;
            break;
        default:
            rc = 0;
            break;
        }
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    if (rc <= 0) {
        return 6;
    }
    rc = xSGTgtSelect(xsgdata, num);
    rc = xSGTgtHasGameDir(xsgdata, num);
    if (rc == 1) {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    } else {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    }
    if (rc == 0) rc = 0;
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_SAVE);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, num);
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = 5;
        }
        if (tgtslot ^ num) break;
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = 5;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    if (rc <= 0) {
        return 6;
    }
    rc = xSGTgtSelect(xsgdata, num);
    rc = xSGTgtHasGameDir(xsgdata, num);
    if (rc == 0) {
        return 0;
    }
    rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    if (rc == 0) {
        rc = 0;
    }
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, num);
        if (rc) {
            rc = 1;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = 5;
        }
        if (tgtslot ^ num) break;
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = 5;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num, S32 game)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    if (rc <= 0) {
        return -1;
    }
    rc = xSGTgtSelect(xsgdata, num);
    rc = xSGGameIsEmpty(xsgdata, game);
    if (rc) {
#if JAPANESE && IN_RETAIL
        S32 bytesNeeded, availOnDisk, neededFiles; // GUESSED NAME
        if (!xSGTgtHaveRoomStartup(xsgdata, num, 0xCC00, game, &bytesNeeded, &availOnDisk, &neededFiles)) {
            rc = 10;
        } else {
            rc = 0;
        }
#else
        rc = 0;
#endif
    }
    else if (rc == 0) {
        rc = 1;
    }
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame(S32 num, S32 game)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    S32 tgtcnt, tgtmax, rc = 0;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, num, game);
        if (rc == 10) {
            break;
        }
        if (rc == 0) break;
        rc = 1;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = -1;
        }
        if (tgtslot ^ num) break;
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, 0, game);
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotOverwrite_Free(S32 num, S32 game)
{
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(num, game);
    switch (result) {
    case -1:
        return result;
    case 0:
        return 1;
    case 1:
        return 0;
    case 10:
        return 10;
    default:
        return 0;
    }
}

S32 zSaveLoad_CardCheck(S32 cardNumber, S32 mode)
{
    S32 result, cardResult = zSaveLoad_CardCheckSingle(cardNumber);
    while (cardResult == 0) {
        badCard = TRUE;
        result = zSaveLoad_CardPrompt(mode);
        if (result == 2 || result == 4) {
            return 2;
        }
        cardResult = zSaveLoad_CardCheckSingle(cardNumber);
    }
    if (cardResult == 9) {
        return 9;
    }
    return 1;
}

S32 zSaveLoad_CardCheckFormatted(S32 cardNumber, S32 mode)
{
    S32 result;
    while (zSaveLoad_CardCheckFormattedSingle(cardNumber) != 1) {
        badCard = TRUE;
        result = zSaveLoad_CardCheckFormattedSingle(cardNumber);
        if (result == -1) {
            return -1;
        }
        if (result == 7) {
            return 7;
        }
        result = zSaveLoad_CardPromptFormat(mode);
        if (result == 2 || result == 4) {
            return 2;
        }
        sAccessType = 3;
        result = format(cardNumber, mode);
#if !(JAPANESE && IN_RETAIL)
        sAccessType = 2;
#endif
        if (result != 1) {
            return result;
        }
        return 11;
    }
    return 1;
}

S32 zSaveLoad_CardCheckValid(S32 cardNumber, S32 mode)
{
    if (mode == 1) {
        return zSaveLoad_CardCheckGames(cardNumber, mode);
    }
    return zSaveLoad_CardCheckSpace(cardNumber, mode);
}

S32 zSaveLoad_CardCheckSpace(S32 cardNumber, S32 mode)
{
#if IN_JUL19
    S32 result;
    while (zSaveLoad_CardCheckSpaceSingle(cardNumber) != 1) {
#else
    S32 result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
    while (result != 1) {
#endif
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckSpaceSingle(cardNumber);
        if (tmp == -1 || tmp == 6 || tmp == 5) {
            return tmp;
        }
        result = zSaveLoad_CardPromptSpace(mode);
        if (result == 2 || result == 4) {
            return 2;
        }
    }
    return 1;
}

S32 zSaveLoad_CardCheckGames(S32 cardNumber, S32 mode)
{
    S32 result = zSaveLoad_CardCheckGamesSingle(cardNumber);
    while (result != 1) {
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckGamesSingle(cardNumber);
        if (tmp == -1 || tmp == 6 || tmp == 5) {
            return tmp;
        }
        result = zSaveLoad_CardPromptGames(mode);
        if (result == 2 || result == 4) {
            return 2;
        }
    }
    return 1;
}

S32 zSaveLoad_CardCheckGameSlot(S32 cardNumber, S32 gameNumber, S32 mode)
{
    if (mode == 1) {
        return zSaveLoad_CardCheckSlotEmpty(cardNumber, gameNumber);
    }
    return zSaveLoad_CardCheckSlotOverwrite(cardNumber, gameNumber);
}

S32 zSaveLoad_CardCheckSlotEmpty(S32 cardNumber, S32 gameNumber)
{
#if IN_JUL19
    S32 result;
    while (zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber) != 1) {
#else
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
    while (result != 1) {
#endif
        result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
#if IN_JUL19
        if (result == -1) {
            return -1;
        }
#else
        if (result == -1 || result == 6) {
            return result;
        }
#endif
        result = zSaveLoad_CardPromptGameSlotEmpty();
        if (result == 2 || result == 4) {
            return 2;
        }
    }
    return 1;
}

S32 zSaveLoad_CardCheckSlotOverwrite(S32 cardNumber, S32 gameNumber)
{
    S32 result = zSaveLoad_CardCheckSlotOverwrite_Free(cardNumber, gameNumber);
    while (result != 1 || result == 10) {
        if (result == -1 || result == 10) {
#if JAPANESE && IN_RETAIL
            if (result == 10) {
                zSaveLoad_CardPromptSpace(0);
            }
#endif
            return result;
        }
        if (IsValidName(zSaveLoadGameTable[gameNumber].label)) {
            result = zSaveLoad_CardPromptOverwrite();
        } else {
            result = zSaveLoad_CardPromptOverwriteDamaged();
        }
        if (result == 5)
            return result;
        if (result != 2 && result != 4)
            break;
        return 2;
    }
    return 1;
}

S32 zSaveLoad_CardPick(S32 mode)
{
    S32 result = 0, done;
    bool formatDone;
    currentCard = -1; saveLoadPromptSel = -1; done = SL_FALSE;

    formatDone = false;
#if JAPANESE && IN_RETAIL
    zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOff);
    zSaveLoad_UIEvent(SL_UI_SV_MC_2, eEventUIFocusOff);
#endif
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventVisible);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_1 : SL_UI_SV_MC_1, eEventUIFocusOn_Select);
#else
    if (prevSelectCard >= 0) {
        zSaveLoad_UIEvent(prevSelectCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
        prevSelectCard = -1;
    } else {
        zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
    }
#endif

    while (done == SL_FALSE && saveLoadPromptSel == -1) {
        if (currentCard != -1) {
#if IN_JUL19
            zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
            zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
            zSaveLoad_UIEvent(currentCard + SL_UI_LD_MC_1, eEventUIUnselect);
            prevSelectCard = currentCard;
#endif

            done = zSaveLoad_CardCheck(currentCard, mode);
            switch (done) {
            case 2:
                currentCard = -1;
                saveLoadPromptSel = -1;
                continue;
            case -1:
                saveLoadPromptSel = -1; done = SL_FALSE;
                continue;
            case 9:
                zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                done = SL_FALSE;
#if IN_JUL19
                currentCard = -1;
                EnablePSH();
                zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_1 : SL_UI_SV_MC_1, eEventUIFocusOn_Select);
#else
#if JAPANESE && IN_RETAIL
                zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_MC_2, eEventUIFocusOff);
#endif
                if (currentCard >= 0)
                    zSaveLoad_UIEvent(currentCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
                else
                    zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
                currentCard = -1;
#endif
                saveLoadPromptSel = -1;
                continue;
            }

            if (!(mode == 1 && false)) {
                done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                switch (done) {
                case 5:
                    done = SL_FALSE;
                    if (saveLoadPromptSel == 3) {
                        saveLoadPromptSel = -1;
                        continue;
                    }
                    if (saveLoadPromptSel == 4) {
                        currentCard = -1;
                        return -1;
                    }
                    break;
                case 6:
#if !IN_RETAIL
                    saveLoadPromptSel = -1; done = SL_FALSE;
#else
                    saveLoadPromptSel = -1; done = 6;
                    currentCard = -1;
#endif
                    continue;
                case 7:
                    zSaveLoad_CardDamagedErrorPrompt(mode);
                    saveLoadPromptSel = -1;
                    done = -1;
                    continue;
                case 2:
                case 4:
                    currentCard = -1;
                    saveLoadPromptSel = -1;
                    continue;
                case -1:
                    saveLoadPromptSel = -1;
                    done = SL_FALSE;
                    continue;
                case 11:
                    break;
                }
            }

            done = zSaveLoad_CardCheckValid(currentCard, mode);
            switch (done) {
            case 5:
            case 6:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                continue;
            case 2:
            case 4:
                saveLoadPromptSel = -1;
                currentGame = -1;
                break;
            case 3:
                break;
            case -1:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                continue;
            }
        }
        zSaveLoad_Tick();
    }

    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);

    zUI* mc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 1 TEXT"));
    zUI* mc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 2 TEXT"));
    if (mc1 && mc1->selected)
        zSaveLoad_UIEvent(SL_UI_LD_MC_1, eEventUIUnselect);
    if (mc2 && mc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIUnselect);
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIResetMotion);
    }
#endif

    if (formatDone && done == 1) {
        return 11;
    }
    if (done == 1) {
        return done;
    }
    if (saveLoadPromptSel != -1) {
        return saveLoadPromptSel;
    }
    return done;
}

static bool IsValidName(char* name)
{
#if !IN_RETAIL || (PAL && ENGLISH)
    if (strcmp(name, "") == 0) {
#else
    if (strcmp(name, "") == 0 || strcmp(name, xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"))) == 0) {
#endif
        return false;
    }
#if IN_JUL19
    for (S32 i = 0; name[i] != '\0'; i++) {
        if (name[i] >= 'A' && name[i] <= 'z') {
            continue;
        }
        if (name[i] >= '0' && name[i] <= '9') {
            continue;
        }
        if (name[i] == ' ') {
            continue;
        }
        if (name[i] == '!') {
            continue;
        }
        if (name[i] == '.') {
            continue;
        }
        if (name[i] == '\'') {
            continue;
        }
        if (name[i] == ',') {
            continue;
        }
        if (name[i] == '-') {
            continue;
        }
        if (name[i] == '&') {
            continue;
        }
        return false;
    }
#endif
    return true;
}

static void BuildIt(char* build_txt, S32 i)
{
    char date1[32] = {};
    char date2[32];
    char biggerbuf[256] = {};
    char displaySizeUnit[32];

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));

    if (!IsValidName(zSaveLoadGameTable[i].label)) {
        strcpy(build_txt, damaged_save_name);
        return;
    }

    strncpy(date1, zSaveLoadGameTable[i].date, 5);
    date1[2] = '/';
    sprintf(biggerbuf, "%s/%c%c", date1, zSaveLoadGameTable[i].date[8], zSaveLoadGameTable[i].date[9]);
    strncpy(date2, biggerbuf, sizeof(date2));
    date2[sizeof(date2) - 1] = '\0';

    memset(displaySizeUnit, 0, sizeof(displaySizeUnit));

#if !IN_RETAIL || (PAL && ENGLISH)
    if (zSaveLoadGameTable[i].size == 1)
        strcpy(displaySizeUnit, "block");
    else
        strcpy(displaySizeUnit, "blocks");
#else
    xRegion region = xSTGetLocalizationEnum();
    if (zSaveLoadGameTable[i].size == 1) {
        switch (region) {
        case eRegionDE:
#if JAPANESE
            strcpy(displaySizeUnit, "BL\201\326CKE");
#else
            strcpy(displaySizeUnit, "BL\326CKE");
#endif
            break;
        case eRegionFR:
            strcpy(displaySizeUnit, "bloc");
            break;
        case eRegionNL:
            strcpy(displaySizeUnit, "blok");
            break;
        default:
            strcpy(displaySizeUnit, "block");
            break;
        }
    } else {
        switch (region) {
        case eRegionDE:
#if FRENCH || GERMAN || JAPANESE
            strcpy(displaySizeUnit, "BL\201\326CKE");
#else
            strcpy(displaySizeUnit, "BL\326CKE");
#endif
            break;
        case eRegionFR:
            strcpy(displaySizeUnit, "blocs");
            break;
        case eRegionNL:
            strcpy(displaySizeUnit, "blokken");
            break;
#if JAPANESE
        case eRegionJP:
        {
            const char* diskfree = xTextFindString(xStrHash("UI TXT LOAD DISKFREE")); // GUESSED NAME
            if (diskfree) {
                strncpy(displaySizeUnit, diskfree + strlen(diskfree) - 10, 10);
                break;
            }
        }
#endif
        default:
            strcpy(displaySizeUnit, "blocks");
            break;
        }
    }
#endif

    sprintf(biggerbuf, "%d%%  %s    (%d %s)\n%s", zSaveLoadGameTable[i].progress, date2, zSaveLoadGameTable[i].size,
            displaySizeUnit, zSaveLoadGameTable[i].label);

    strncpy(build_txt, biggerbuf, 128);

    date1[31] = '\0';
}

#if IN_JUL19
void zSaveLoad_BuildName(char* name_txt, S32 idx)
#else
void zSaveLoad_BuildName(char* name_txt, size_t max_len, S32 idx)
#endif
{
    char desired[128], current_name[128];

    BuildIt(desired, idx);

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));

    S32 counter = 0;
    for (S32 i = 0; i < idx; i++) {
        BuildIt(current_name, i);

        if (strcmp(zSaveLoadGameTable[i].label, zSaveLoadGameTable[idx].label) == 0 &&
            strcmp(current_name, damaged_save_name) != 0) {
            counter++;
        }
    }

    if (counter > 0) {
        sprintf(name_txt, "%s (%d)", desired, counter);
#if IN_JUL19
        name_txt[63] = '\0';
#else
        name_txt[max_len] = '\0';
#endif
    } else {
        strcpy(name_txt, desired);
    }
}

S32 zSaveLoad_GameSelect(S32 mode)
{
    S32 done = 0;
    badCard = TRUE;

    while (badCard) {
        currentGame = -1;
        saveLoadPromptSel = -1;

        S32 rc;
        st_XSAVEGAME_DATA* svinst;

        S32 use_tgt = CardtoTgt(currentCard);
#if IN_RETAIL
        if (use_tgt == -1) {
            return 5;
        }
#endif

        S32 emptyCount = 0;

        for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
            svinst = xSGInit(XSG_MODE_LOAD);

            rc = xSGTgtSelect(svinst, use_tgt);

            if (xSGGameIsEmpty(svinst, i)) {
                const char* empty_string = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, empty_string);
                strcpy(zSaveLoadGameTable[i].date, empty_string);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
                emptyCount++;
            }

#if !IN_JUL19
            else if (iSGIsGameCorrupt(svinst->isgsess, i)) {
                const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, damaged_save_name);
                strcpy(zSaveLoadGameTable[i].date, damaged_save_name);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
            }
#endif
            else {
                strcpy(zSaveLoadGameTable[i].label, xSGGameLabel(svinst, i));

                if (strcmpi(zSaveLoadGameTable[i].label, zSceneGetLevelName(SCENE_ID_MNU_START)) == 0) {
                    strcpy(zSaveLoadGameTable[i].label,
                           zSceneGetLevelName(IDTAG(globals.sceneStart[0], globals.sceneStart[1],
                                                    globals.sceneStart[2], globals.sceneStart[3])));
                }

                strcpy(zSaveLoadGameTable[i].date, xSGGameModDate(svinst, i));
                zSaveLoadGameTable[i].progress = xSGGameProgress(svinst, i);
                zSaveLoadGameTable[i].size = xSGGameSize(svinst, i);

                zSaveLoadGameTable[i].size = (zSaveLoadGameTable[i].size + 8191) & ~8191;

                zSaveLoadGameTable[i].size /= 8192;
                zSaveLoadGameTable[i].size += 3;

                zSaveLoadGameTable[i].thumbIconIndex = xSGGameThumbIndex(svinst, i);
                if (strcmpi(zSaveLoadGameTable[i].label, "") == 0) {
                    zSaveLoadGameTable[i].thumbIconIndex = -1;
                }
            }

            rc = xSGDone(svinst);
        }

        zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventVisible);
#if IN_JUL19
        zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#else
        if (prevSelectGame >= 0) {
            zSaveLoad_UIEvent(prevSelectGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
            prevSelectGame = -1;
        } else
            zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
#endif
        if (mode == 0) {
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE, eEventVisible);
        }

        badCard = FALSE;

        while (done == 0 && saveLoadPromptSel == -1) {
            zSaveLoad_Tick();
#if JAPANESE && IN_RETAIL
            zSaveLoad_poll(4);
#else
            zSaveLoad_poll(3);
#endif

            if (saveLoadPromptSel == 4) {
                done = saveLoadPromptSel;
#if JAPANESE && IN_RETAIL
                currentGame = -1;
#endif
            }

            if (currentGame != -1) {
#if JAPANESE && IN_RETAIL
                if (mode == 0) {
                    sAccessType = 2;
                } else if (mode == 1) {
                    sAccessType = 1;
                }
#endif
#if !IN_JUL19
                prevSelectGame = currentGame;
#endif
                done = zSaveLoad_CardCheck(currentCard, mode);
                if (done != 1) {
                    currentGame = -1;
                    badCard = FALSE;
                    if (done == 9) {
                        zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                        done = 9;
                    }
                    break;
                }

                if (!(mode == 1 && false)) {
                    done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                    if (done != 1) {
                        switch (done) {
                        case 5:
                            saveLoadPromptSel = -1; done = 0;
                            break;
                        case 7:
                            done = zSaveLoad_CardDamagedErrorPrompt(mode);
                            done = 7;
                            saveLoadPromptSel = -1;
                            badCard = FALSE;
                            break;
                        case 2:
                            currentGame = -1;
                            badCard = FALSE;
                            break;
                        }
                        continue;
                    }
                }

                done = zSaveLoad_CardCheckValid(currentCard, mode);
                if (done != 1) {
                    switch (done) {
                    case 5:
                    case 6:
                        saveLoadPromptSel = -1; done = 0;
                        continue;
                    case 2:
                        saveLoadPromptSel = -1;
                        currentGame = -1;
                        badCard = FALSE;
                        continue;
                    }
                }

                if (!badCard) {
                    done = zSaveLoad_CardCheckGameSlot(currentCard, currentGame, mode);
                    if (done != 1) {
                        switch (done) {
                        case -1:
                        case 5:
                            saveLoadPromptSel = -1; done = 0;
                            break;
                        case 2:
                            currentGame = -1;
                            done = 12;
#if !IN_JUL19
                            saveLoadPromptSel = -1;
#endif
                            break;
                        default:
                            break;
                        }
                    }
                } else {
                    currentGame = -1; done = 0;
                }
            }
        }
    }

    if (mode == 1) {
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventEnable);
    }
#if IN_JUL19
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
    zSaveLoad_UIEvent(mode == 1 ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(true);
#endif

    return done;
}

#if !IN_JUL19
static bool preAutoSaving;
bool autosaveErrorHack;

bool zSaveLoadGetPreAutoSave()
{
    return preAutoSaving;
}

void zSaveLoadPreAutoSave(bool onOff)
{
    if (!preAutoSaving && onOff) {
        autosaveErrorHack = false;
    }

    if (preAutoSaving = onOff) {
        ResetButton::DisableReset();
    } else {
        ResetButton::EnableReset();
    }
}

void zSaveLoadAutoSaveUpdate()
{
    xBase* sendTo = NULL;
    if (globals.autoSaveFeature) {
        if (preAutoSaving && xSTGetLocalizationEnum() == eRegionKR) {
            char* list[3] = { "AUTO_SAVE", "AUTO_SAVE_CHANGED", NULL };
            for (S32 i = 0; list[i]; i++) {
                zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash(list[i]));
                if (asset->fontSizeW == 16) {
                    asset->fontSizeW = 21;
                    asset->fontSizeH = 21;
                    asset->fontSpacingX = 21;
                    asset->fontSpacingY = 21;
                }
            }
        }

        if (preAutoSaving) {
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            S32 lastCard = autodata->LastPhysicalSlot();

            if (lastCard >= 0) {
                autoSaveCard = lastCard;

                s32 memSize, sectorSize;
                S32 resultCode = CARDProbeEx(lastCard, &memSize, &sectorSize);
                switch (resultCode) {
                case CARD_RESULT_READY:
                case CARD_RESULT_BUSY:
                    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventVisible);
                    }
                    break;
                default:
                    autosaveErrorHack = true;
                    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventInvisible);
                    }
                    sendTo = zSceneFindObject(xStrHash("AUTO_SAVE_FAILED"));
                    if (sendTo) {
                        zEntEvent(sendTo, eEventVisible);
                    }
                    globals.autoSaveFeature = false;
                    zSaveLoadPreAutoSave(false);
                }
            }
        }
    }
}
#else
DECOMP_FORCEACTIVE("UI AUTOSAVEOK TEXT", "UI AUTOSAVEFAIL TEXT")
#endif

S32 zSaveLoad_DoAutoSave()
{
    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* svinst;

#if !IN_JUL19
    startSceneID = zUIIncrediblesGetAutoSaveStage();
#endif

    XSGAutoData* autodata = xSGAutoSave_GetCache();
    if (!autodata) {
        return -1;
    }

    if (!autodata->IsValid()) {
        return -1;
    }

    S32 use_tgt = CardtoTgt(autodata->LastTarget());

    S32 use_game = autodata->LastGame();
#if !IN_JUL19
    S32 lastPhysicalSlot = autodata->LastPhysicalSlot();
#endif

    autodata->Discard();

    svinst = xSGInit(XSG_MODE_SAVE);
#if !IN_JUL19
    S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
    if (physicalSlot != lastPhysicalSlot) {
        use_tgt = 1;
    }
#endif

    xSGTgtSelect(svinst, use_tgt);

    xSGGameSet(svinst, use_game);

    if (!svinst) teststat = FALSE;

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);
    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);

    U32 progress = zSceneCalcProgress();
    char label[64];
#if IN_JUL19
    const char* area = zSceneGetLevelName(globals.sceneCur->sceneID);
#else
    const char* area = zSceneGetLevelName(startSceneID);
#endif
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    if (!rc) {
        teststat = FALSE;
    }

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc) asstat = xSGAsyncStatus(svinst, 1, NULL);

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        xSGTgtHasGameDir(svinst, use_tgt);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                break;
            case XSG_ASTAT_INPROG:
                break;
            case XSG_ASTAT_SUCCESS:
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                success = FALSE;
                break;
            default:
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    rc = xSGDone(svinst);
    if (!rc) teststat = FALSE;

    if (success && teststat) {
        if (autodata) {
            S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
            autodata->SetCache(use_tgt, use_game, physicalSlot);

            globals.autoSaveFeature = true;
        }

        return 1;
    }

#if !IN_JUL19
    if (autodata) {
        autodata->Discard();
    }

    globals.autoSaveFeature = false;
#endif
    return -1;
}

S32 zSaveLoad_SaveGame()
{
#if !IN_JUL19
    startSceneID = globals.sceneCur->sceneID;
#endif

    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;

    st_XSAVEGAME_DATA* svinst = NULL;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    S32 use_game = currentGame;

    svinst = zSaveLoadSGInit(XSG_MODE_SAVE);

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        zSaveLoadSGDone(svinst);
        return 8;
    }

    xSGTgtSelect(svinst, use_tgt);
    xSGGameSet(svinst, use_game);

    if (!svinst) {
        teststat = FALSE;
    }

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);

    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);

    U32 progress = zSceneCalcProgress();
    char label[64];
#if IN_JUL19
    const char* area = zSceneGetLevelName(globals.sceneCur->sceneID);
#else
    const char* area = zSceneGetLevelName(startSceneID);
#endif
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    if (!rc) {
        teststat = FALSE;
    }

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc) {
            asstat = xSGAsyncStatus(svinst, 1, &whyFail);
        }

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        xSGTgtHasGameDir(svinst, use_tgt);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                break;
            case XSG_ASTAT_INPROG:
                break;
            case XSG_ASTAT_SUCCESS:
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                success = FALSE;
                break;
            default:
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        zSaveLoadSGDone(svinst);
        return 8;
    }

    rc = zSaveLoadSGDone(svinst);
    if (!rc) teststat = FALSE;

    XSGAutoData* asg = xSGAutoSave_GetCache();
    if (success && teststat) {
        S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
        return 1;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_DAMAGE:
    case XSG_WHYERR_OTHER:
        return 7;
    case XSG_WHYERR_NOCARD:
    case XSG_WHYERR_CARDYANKED:
        return 8;
    }

    return -1;
}

S32 zSaveLoad_LoadGame()
{
#if JAPANESE && IN_RETAIL
    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
    if (strcmp(zSaveLoadGameTable[currentGame].label, damaged_save_name) == 0) {
        return 7;
    }
#endif

    S32 success = FALSE, teststat = TRUE, rc;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* ldinst;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    ldinst = zSaveLoadSGInit(XSG_MODE_LOAD);

    rc = xSGTgtSelect(ldinst, use_tgt);

    xSGGameSet(ldinst, currentGame);

    if (!ldinst) {
        teststat = FALSE;
    }

    rc = xSGAddLoadClient(ldinst, IDTAG('R','O','O','M'), NULL, xSGT_LoadLoadCB);
    rc = xSGAddLoadClient(ldinst, IDTAG('P','R','E','F'), NULL, xSGT_LoadPrefsCB);

    rc = xSerial_svgame_register(ldinst, XSG_MODE_LOAD);

    rc = xSGSetup(ldinst);
    if (!rc) {
        teststat = FALSE;
    }

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(ldinst);
        if (rc) {
            asstat = xSGAsyncStatus(ldinst, 1, &whyFail);
        }
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                break;
            case XSG_ASTAT_INPROG:
                break;
            case XSG_ASTAT_SUCCESS:
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                success = FALSE;
                break;
            default:
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(ldinst);

        if (rc < 0) {
            whyFail = XSG_WHYERR_OTHER; teststat = FALSE;
        }

        else if (!rc) {
            teststat = FALSE;
        }
    }

    rc = zSaveLoadSGDone(ldinst);
    if (!rc)
        teststat = FALSE;
    XSGAutoData* asg = xSGAutoSave_GetCache();

    if (success && teststat) {
        S32 use_game = currentGame;
        S32 physicalSlot = xSGTgtPhysSlotIdx(ldinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
        return 1;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_OTHER:
        return 7;
    }

    return -1;
}

U32 zSaveLoad_LoadLoop()
{
    S32 result;
    zSaveLoadInit();
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
    promptActive = false;
#endif

    sAccessType = 1;
    sIsLoading = true;

    loadState = 0;
#if JAPANESE && IN_RETAIL
    currentCard = -1;
#endif
    while (loadState != 6) {
#if !IN_JUL19
        g_promptUserSelection = -1;
#endif
        switch (loadState) {
        case 0:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
#if IN_JUL19
                result = zSaveLoad_CardPrompt(1);
#else
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(1);
                    currentCard = -1;
                } else {
                    result = zSaveLoad_CardPrompt(1);
                }
#endif

                if (result == 2 || result == 4) {
                    loadState = 8;
                    hasCard = false;
                    break;
                }
            }
            if (hasCard)
                loadState = 1;
            break;
        }
        case 1:
        {
            S32 tmp = zSaveLoad_CardPick(1);
            switch (tmp) {
            case 1:
                loadState = 2;
                break;
            case 4:
                loadState = 8;
                break;
#if !IN_RETAIL
            case -1:
                loadState = 0;
                break;
            case 0:
            case 2:
                break;
#else
            case -1:
            case 2:
                loadState = 0;
                break;
            default:
                loadState = 0;
                break;
#endif
            }
            break;
        }
        case 2:
        {
            S32 tmp = zSaveLoad_GameSelect(1);
            switch (tmp) {
            case 2:
            case 4:
            case 5:
            case 6:
            case 7:
            case 9:
#if !IN_RETAIL
                loadState = 1;
#else
                loadState = 0;
#endif
#if JAPANESE && IN_RETAIL
                currentCard = -1;
#endif
#if IN_JUL19
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect_Invisible);
#else
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
#endif
                break;
#if !IN_JUL19
            case 12:
                break;
#endif
            case 1:
                loadState = 9;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(1);
                loadState = 1;
                break;
            }
            break;
        }
        case 8:
            zGameModeSwitch(eGameMode_Title);
            zGameStateSwitch(eTitleState_Start);

            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
            UnselectGameSlot(false);
#endif

            loadState = 6;
            break;
        case 9:
        {
            S32 result = zSaveLoad_LoadGame();
            switch (result) {
            case 1:
#if !IN_JUL19
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_LOAD_COMPLETED, false);
                HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, true);
#endif

                zGameModeSwitch(eGameMode_Game);
                zGameStateSwitch(eGameState_FirstTime);
                loadState = 6;
#if IN_JUL19
                zUIIncrediblesSetUpdateUnlock();
#endif
                globals.autoSaveFeature = true;
                break;
            case 7:
                zSaveLoad_DamagedSaveGameErrorPrompt(1);
#if IN_JUL19
                loadState = 1;
#else
                loadState = 2;
#endif
                saveLoadPromptSel = -1;
                break;
            default:
                zSaveLoad_ErrorPrompt(1);
                loadState = 1;
                saveLoadPromptSel = -1;
            }
            break;
        }
        case 6:
            break;
        }
    }

#if IN_RETAIL
    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata) {
            autodata->Refresh();
        }
    }
#endif

#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);
#endif

    return IDTAG(sceneRead[0], sceneRead[1], sceneRead[2], sceneRead[3]);
}

U32 zSaveLoad_SaveLoop()
{
    zSaveLoadInit();
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
    promptActive = false;
#endif

    S32 result;
    sIsLoading = false;
    saveSuccess = FALSE;

    saveState = 0;
#if JAPANESE && IN_RETAIL
    currentCard = -1;
#endif
    while (saveState != 6) {
#if !IN_JUL19
        g_promptUserSelection = -1;
#endif
        switch (saveState) {
        case 0:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
#if IN_JUL19
                result = zSaveLoad_CardPrompt(0);
#else
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(1);
                    currentCard = -1;
                } else
                    result = zSaveLoad_CardPrompt(0);
#endif
                if (result == 2 || result == 4) {
                    saveState = 6;
                    gGameMode = eGameMode_Pause;
                    hasCard = false;
                    break;
                }
            }
            if (hasCard)
                saveState = 1;
            break;
        }
        case 1:
        {
            S32 tmp = zSaveLoad_CardPick(0);
            switch (tmp) {
            case 1:
                saveState = 2;
                break;
            case 4:
                if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
                    saveState = 6;
                    gGameMode = eGameMode_Pause;
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                    UnselectGameSlot(false);
#endif
                } else {
                    saveState = 11;
                }
                break;
            case 11:
                saveState = 10;
                currentGame = 0;
                break;
            default:
                saveState = 0;
                break;
            }
            break;
        }
        case 2:
        {
#if !(JAPANESE && IN_RETAIL)
            sAccessType = 2;
#endif
            S32 tmp = zSaveLoad_GameSelect(0);
            switch (tmp) {
            case 2:
            case 4:
            case 5:
            case 6:
            case 7:
            case 9:
#if IN_JUL19
                saveState = 1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff_Unselect_Invisible);
#else
                saveState = 0;
                currentCard = -1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
#endif
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
                break;
            case 1:
                saveState = 10;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(0);
                saveState = 1;
                break;
            case 12:
                break;
#if !IN_JUL19 && !(JAPANESE && IN_RETAIL)
            case 11:
                saveState = 10;
                currentGame = 0;
                break;
#endif
            }
            break;
        }
        case 11:
            if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
                zGameModeSwitch(eGameMode_Game);
                zGameStateSwitch(eGameState_Play);
            } else {
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Start);
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
#if IN_JUL19
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff_Unselect);
#else
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                UnselectGameSlot(false);
#endif
            }
            saveState = 6;
            break;
        case 10:
        {
            result = zSaveLoad_SaveGame();

            if (result == 1) {
                gGameMode = eGameMode_Pause;
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
                saveState = 1;
                saveSuccess = TRUE;
#if IN_JUL19
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_COMPLETED, true);
#else
                DisplayPrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, SL_UI_SAVE_COMPLETED, false);
#endif
                HidePrompt(SL_UI_LOADSAVE_PROMPT_CONTROLLER, true);

                saveLoadPromptSel = -1;
                if (globals.sceneCur->sceneID == SCENE_ID_MNU_START) {
                    xBase* sendTo = zSceneFindObject(xStrHash("UI CREATESAVE CONTROLLER"));
                    zEntEvent(sendTo, eEventUISignalSwitchScreens);
                    return saveSuccess;
                } else {
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                }
                break;
            }

            switch (result) {
            case 7:
                zSaveLoad_SaveDamagedErrorPrompt(0);
                break;
            case 8:
                zSaveLoad_CardYankedErrorPrompt(0);
                break;
            case 10:
                zSaveLoad_CardPromptSpace(0);
                break;
            case 9:
            default:
                zSaveLoad_ErrorPrompt(0);
                break;
            }
            saveState = 1;
#if JAPANESE && IN_RETAIL
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
            if (currentGame >= 0) {
                zSaveLoad_UIEvent(currentGame + SL_UI_SV_SLOT0, eEventUIFocusOff);
            }
#endif
            break;
        }
        case 6:
            break;
        }
    }

    sAccessType = 0;
#if !IN_JUL19
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);
#endif

#if IN_RETAIL
    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata) {
            autodata->Refresh();
        }
    }
#endif

    return saveSuccess;
}

void zSaveLoad_DispatchCB(U32 dispatchEvent, const F32* toParam)
{
    st_XSAVEGAME_DATA* inst = NULL;
    switch (dispatchEvent) {
    case eEventDispatcher_SLBack:
        saveLoadPromptSel = 4;
        break;
    case eEventDispatcher_SLRetry:
        saveLoadPromptSel = 3;
        break;
    case eEventDispatcher_SLCancel:
        break;

    case eEventDispatcher_SLSelectCard:
        currentCard = toParam[0];
        inst = xSGInit(gGameMode == eGameMode_Save ? XSG_MODE_SAVE : XSG_MODE_LOAD);
        zSaveLoad_CardCheckSpaceSingle_doCheck(inst, currentCard);
        xSGDone(inst);
        break;

    case eEventDispatcher_SLSelectSlot:
        currentGame = toParam[0];
        break;
    case eEventDispatcher_SLOkay:
        saveLoadPromptSel = 3;
        break;
    case eEventDispatcher_UserSelectYes:
        g_promptUserSelection = 0;
        break;
    case eEventDispatcher_UserSelectNo:
        g_promptUserSelection = 1;
        break;
    case eEventDispatcher_UserSelectBack:
        g_promptUserSelection = 2;
        break;
    case eEventDispatcher_UserSelectionReset:
        g_promptUserSelection = -1;
        break;
#if !IN_JUL19
    case eEventDispatcher_PromptExiting:
        promptExiting = true;
        break;
    case eEventDispatcher_LoadSavePromptDead:
        promptExiting = false;
        promptActive = false;
        break;
#endif
    }
}

S32 xSGT_SaveInfoCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    S32 slen = 0;

    slen = xSGWriteStrLen(currSceneStr);

    *need = slen;
    *most = *need * 2;

    return 1;
}

S32 xSGT_SaveProcCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;

#if IN_JUL19
    strcpy(currSceneStr, xUtil_idtag2string(globals.sceneCur->sceneID));
#else
    strcpy(currSceneStr, xUtil_idtag2string(startSceneID));
#endif

    amy = xSGWriteData(xsgdata, wctxt, currSceneStr, 1, strlen(currSceneStr));

    sum += amy;

    return sum + 1;
}

S32 xSGT_SaveInfoPrefsCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    S32 slen = 0;
    slen += sizeof(S32);
    slen += sizeof(F32);
    slen += sizeof(F32);
    slen += sizeof(S32);
    slen += sizeof(S32);

    *need = slen;
    *most = *need * 2;

    return 1;
}

S32 xSGT_SaveProcPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;
#if IN_JUL19
    F32 fMusicVolume = xSndMgrGetVolume(xSndCat_MUSIC);
    F32 f3DVolume = xSndMgrGetVolume(xSndCat_GAME_3D);
#else
    F32 fMusicVolume = xSndMgrGetUserVolume(xSndCat_MUSIC);
    F32 f3DVolume = xSndMgrGetUserVolume(xSndCat_GAME_3D);
#endif

    amy = xSGWriteData(xsgdata, wctxt, (S32*)&gSnd.sndMode);
    sum += amy;
    amy = xSGWriteData(xsgdata, wctxt, &fMusicVolume);
    sum += amy;
    amy = xSGWriteData(xsgdata, wctxt, &f3DVolume);
    sum += amy;
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration);
    sum += amy;
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_subtitles);
    sum += amy;

    return sum + 1;
}

S32 xSGT_LoadLoadCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    char bigbuf[32] = {};
    S32 amy = 0, sum = 0, compdiff = 0;

    amy = xSGReadData(xsgdata, rctxt, bigbuf, 1, strlen(currSceneStr));
    sum += amy;

    if (strlen(currSceneStr) != strlen(bigbuf)) {
        compdiff++;
    }
    if (!compdiff) {
        strcpy(sceneRead, bigbuf);
    }

    return !compdiff;
}

S32 xSGT_LoadPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    S32 amy = 0, sum = 0, compdiff = 0;
    xSndMode tempSndMode;
    F32 fMusicVol, f3DVol;

#if IN_JUL19
    amy = xSGReadData(xsgdata, rctxt, (S32*)&gSnd.sndMode);
#else
    amy = xSGReadData(xsgdata, rctxt, (S32*)&tempSndMode);
    if (gSnd.sndMode && tempSndMode) {
        gSnd.sndMode = tempSndMode;
    }
#endif

    sum += amy;

    amy = xSGReadData(xsgdata, rctxt, &fMusicVol);
    sum += amy;
    amy = xSGReadData(xsgdata, rctxt, &f3DVol);
    sum += amy;
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration);
    sum += amy;
    amy = xSGReadData(xsgdata, rctxt, &globals.option_subtitles);
    sum += amy;

#if IN_JUL19
    xSndMgrSetVolume(xSndCat_MUSIC, fMusicVol);
    xSndMgrSetVolume(xSndCat_GAME_3D, f3DVol);
#else
    xSndMgrSetUserVolume(xSndCat_MUSIC, fMusicVol);
    xSndMgrSetUserVolume(xSndCat_ALL_BUT_MUSIC, f3DVol);
#endif

    if (globals.option_vibration) {
        xPadRumbleEnable(globals.currentActivePad, 1);
    } else {
        xPadRumbleEnable(globals.currentActivePad, 0);
    }

    return !compdiff;
}

void zSaveLoad_TriggerAutoSave()
{
#if !IN_JUL19
    if (!zSaveLoadGetPreAutoSave()) {
        return;
    }
#endif

    S32 result = zSaveLoad_DoAutoSave();
    xBase* sendTo;
    if (result < 0) {
#if IN_JUL19
        sendTo = zSceneFindObject(xStrHash("UI AUTOSAVEFAIL TEXT"));
#else
        sendTo = zSceneFindObject(xStrHash("AUTO_SAVE_FAILED"));
#endif
        if (sendTo) {
            zEntEvent(sendTo, eEventVisible);
        }
#if IN_RETAIL
        globals.autoSaveFeature = false;
#endif
    }
#if IN_JUL19
    sendTo = zSceneFindObject(xStrHash("UI AUTOSAVEOK TEXT"));
#else
    sendTo = zSceneFindObject(xStrHash("UI AUTO SAVE GROUP"));
#endif
    if (sendTo) {
        zEntEvent(sendTo, eEventInvisible);
    }
#if !IN_JUL19
    zSaveLoadPreAutoSave(false);
#endif
}
