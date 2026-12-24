#include "xCommon.h"
#include "zMenu.h"

#include "iCamera.h"
#include "iFile.h"
#include "xAnim.h"
#include "xCM.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xHud.h"
#include "xRumbleManager.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xTRC.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zMain.h"
#include "zMusic.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUITextAsset.h"

#define ZMENU_PRINT // GUESSED NAME

#if PS2
#define ATTRACTMODE_WAITTIME 30.0f // GUESSED NAME
#else
#define ATTRACTMODE_WAITTIME 45.0f // GUESSED NAME
#endif

#if PS2
static S32 sFirstBoot = TRUE;
#else
S32 sFirstBoot = TRUE;
#endif
static F32 time_elapsed = 0.01f;
static F32 time_last;
static F32 time_current;
static F32 sAttractMode_timer;
static F32 sOneLiner_timer;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
static iSndHandle frozone_speaks = XSNDMGR_INVALID_SND_HANDLE;
#endif
static S32 card;
static S32 sInMenu;
#if GAMECUBE
static S32 corruptFileCount;
#if IN_JUL19
static char corruptFile[3][64];
#else
static char corruptFiles[3][64];
#endif
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
static const F32 ONELINER_WAITTIME = ATTRACTMODE_WAITTIME + 1.0f;
#else
static F32 ONELINER_WAITTIME = 10.0f;
#endif
static F32 holdTmr = 10.0f;
static bool sAllowAttract;

static S32 zMenuLoopContinue();
static U32 zMenuUpdateMode();

static void zMenuDecrementIdleTimer()
{
    sAttractMode_timer -= time_elapsed;
    sOneLiner_timer -= time_elapsed;
}

static void zMenuResetIdleTimer()
{
    sAttractMode_timer = ATTRACTMODE_WAITTIME;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    sOneLiner_timer = xrand_RandomFloatRange(ONELINER_WAITTIME, ATTRACTMODE_WAITTIME * 2.0f);
#else
    sOneLiner_timer = ONELINER_WAITTIME;
#endif
}

S32 zMenuRunning()
{
    return sInMenu;
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zMenuInit(U32 theSceneID)
{
    sInMenu = TRUE;
    ZMENU_PRINT(iTimeGet());
    ZMENU_PRINT(xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
    zCamSceneEnter(*globals.sceneCur, g_I3);
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}
#else
void zMenuInitLoad(U32 theSceneID)
{
    sInMenu = TRUE;
    ZMENU_PRINT(iTimeGet());
    ZMENU_PRINT(xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
}

void zMenuInitSetMode(U32)
{
    zCamSceneEnter(*globals.sceneCur, g_I3);
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}
#endif

void zMenuExit()
{
    zEntEvent(ZPLAYER, eEventVisible, 0.0f);

    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL);

    zCamSceneExit();

    zSceneExit(0);
    sInMenu = FALSE;
}

void zMenuSetup()
{
    zMenuResetIdleTimer();

    sAllowAttract = false;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    sOneLiner_timer = 0.0f;
#endif

    zGameInitPlayer();
    zSceneSetup();
    zGameSetupPlayer();

    xAnimPlaySetState(ZPLAYER->model->Anim->Single, xAnimTableGetState(ZPLAYER->model->Anim->Table, "Menu01"));
    zEntEvent(ZPLAYER, eEventInvisible, 0.0f);

    zEnvStartingCamera(gCurEnv);

    xSkyDome_Setup();

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    if (globals.updateMgr)
        xUpdateCull_Update(globals.updateMgr);

    zEntEvent(ZPLAYER, eEventControlOff);
    ((zCommonPlayer*)ZPLAYER)->DisableGravity(true);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10 && !IN_SEP12
    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash("UI CREATESAVE TEXT"));
        if (asset && asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
#endif
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
U32 zMenuLoop()
#else
U32 zMenuLoop(S32 force_draw_black)
#endif
{
    if (IsPS2Demo()) {
        xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
        xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
    }

    time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;

    zGameExtras_NewGameReset();

    xScrFxFade(&g_BLACK, &g_CLEAR, 0.0f, 1);

    S32 ostrich_delay = 10;
    U32 nextSceneID = 0;

    do {
        S32 draw_black = FALSE;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (force_draw_black) {
            force_draw_black = FALSE;
            draw_black = TRUE;
        }
#endif

        if (zGameModeGet() == eGameMode_Intro) {
            S32 ss = zGameStateGet();
            switch (ss) {
            case eIntroState_Sony:
                draw_black = TRUE;
                zGameStateSwitch(eIntroState_License);
                xScrFxFade(&g_CLEAR, &g_BLACK, 0.0f, 1);
                break;
            case eIntroState_License:
                if (IsPS2Demo()) {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.1f);
                    xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
                    xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
                } else {
                    draw_black = TRUE;
#if GAMECUBE
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
#if !IN_JUL19
                    if (xSTGetLocalizationEnum() == eRegionJP)
                        zFMVPlay(zFMVFileGetName(eFMVFile_D3), k_XPAD_A | k_XPAD_START, 0.0f);
#endif
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.0f);
#else
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 5.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 5.1f);
                    if (xSTGetLocalizationEnum() == eRegionJP)
                        zFMVPlay(zFMVFileGetName(eFMVFile_D3), k_XPAD_A | k_XPAD_START, 5.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 5.1f);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 5.1f);
#endif
                }
                holdTmr = 10.0f;
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Attract);
                xScrFxFade(&g_BLACK, &g_CLEAR, 0.1f, 1);
                break;
            }
        }

        time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
        time_elapsed = time_current - time_last;

        if (time_elapsed < 0.0f) {
            time_elapsed = SECS_PER_VBLANK;
        }

        xCMupdate(time_elapsed);

        if (zGameModeGet() == eGameMode_Title) {
            zMenuDecrementIdleTimer();
            if (sAllowAttract && !globals.noMovies && sAttractMode_timer < 0.0f) {
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                xSndMgrStop(frozone_speaks);
#endif
                zGameStateSwitch(eTitleState_Attract);
            }
            if (sOneLiner_timer < 0.0f) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                xSndMgrPlay(xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL);
#else
                frozone_speaks = xSndMgrPlay(xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL);
#endif
                sOneLiner_timer = ONELINER_WAITTIME;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
                ONELINER_WAITTIME = xrand_RandomFloatRange(ATTRACTMODE_WAITTIME * 0.5f, ATTRACTMODE_WAITTIME - 12.0f);
                ONELINER_WAITTIME = CLAMP(ONELINER_WAITTIME, 10.0f, ATTRACTMODE_WAITTIME);
#endif
            }

            if (zGameStateGet() == eTitleState_Attract) {
                if (sFirstBoot) {
                    zMenuFirstBootSet(FALSE);
#if PS2
                } else if (!IsPS2Demo()) {
#else
                } else {
#endif
                    const char* fname = zFMVFileGetName(eFMVFile_AttractMode);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                    zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed);
#else
                    zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed, true);
#endif
                }

                zGameStateSwitch(eTitleState_Start);

                sAttractMode_timer = ATTRACTMODE_WAITTIME;
            } else {
                zMusicUpdate(time_elapsed);
                for (U32 i = 0; i < k_XPAD_MAX; i++) {
                    xRumble::Manager::Get().Update(globals.pad[i], xVec3::m_Null, time_elapsed, true);
                }
            }

            if (mPad[globals.currentActivePad].pressed) {
                zMenuResetIdleTimer();
            }
        }
        time_last = time_current;

        xPadUpdate(globals.currentActivePad, time_elapsed);
        if (!globals.firstStartPressed) {
            xPadUpdate(1, time_elapsed);
            xPadUpdate(2, time_elapsed);
            xPadUpdate(3, time_elapsed);
        }

        xDrawBegin();

        S32 isPaused = zGameIsPaused();
        zSceneUpdate(time_elapsed);

        if (!isPaused) {
            ZPLAYER->update(ZPLAYER, globals.sceneCur, time_elapsed);
        }

        xSndMgrUpdate();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        for (U32 i = 0; i < k_XPAD_MAX; i++) {
            xRumble::Manager::Get().Update(globals.pad[i], ZPLAYER->frame->mat.pos, time_elapsed, true);
        }
#endif

        iTRC_CHECK();

        if (!isPaused)
            zCamUpdate(time_elapsed);

        zCamPrepareRender();
        zCamBeginRender();

        zSceneRender();

        xDebugUpdate();

        if (draw_black) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
            xScrFxDrawScreenSizeRectangle();
        }

        xDrawEnd();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
            xSndMgrStopSounds(xSndCat_ALL);
            xSndMgrUpdate();
            iPadStopRumble(globals.pad[0]);
#if PS2
            zMainExitScreen();
#endif
        }

        zCamEndRender();

        iCameraShowRaster(globals.screen->icam);

        nextSceneID = zMenuUpdateMode();

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (globals.sceneCur->pendingPortal) {
#else
        if (globals.sceneCur->pendingPortal && gTrcPad[0].state == TRC_PadInserted) {
#endif
            if (gGameMode != eGameMode_Game)
                zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(eGameState_FirstTime);
            nextSceneID = globals.sceneCur->pendingPortal->passet->sceneID;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
            if (GCN_DEMO_PARAM) {
                nextSceneID = IDTAG('N','I','0','1');
            }
#endif
        }
        gFrameCount++;

        if (ostrich_delay > 0)
            ostrich_delay--;
        else {
            zGameSetOstrich(eGameOstrich_InScene);
            if (gTrcPad[0].state != TRC_PadInserted) {
                globals.dontShowPadMessageDuringLoadingOrCutScene = true;
                xTRCPad(gTrcPad[0].id, TRC_PadMissing);
            }
        }

        iFileAsyncService();
    } while (zMenuLoopContinue());

    zGameExtras_NewGameReset();

    return nextSceneID;
}

static S32 zMenuLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit)
        return FALSE;
    return gGameMode != eGameMode_Game;
}

static U32 zMenuUpdateMode()
{
    U32 retVal = 0;

    if (gGameMode == eGameMode_Load) {
        F32 elapsed1 = iTimeGet() - time_last;
#if !IN_JUL19
        sTimeLast = iTimeGet();
#endif

        retVal = zSaveLoad_LoadLoop();
        if (retVal == IDTAG('0','0','0','0')) {
            retVal = 0;
        }
        else if (retVal == SCENE_ID_MNU_START) {
            retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                           globals.sceneStart[3]);
        }
        time_last = elapsed1 + iTimeGet();
    }
    else if (gGameMode == eGameMode_Save) {
#if !IN_JUL19
        sTimeLast = iTimeGet();
#endif
        retVal = zSaveLoad_SaveLoop();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (retVal) {
#endif
            globals.autoSaveFeature = true;
            retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                           globals.sceneStart[3]);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        }
#endif
    }
    return retVal;
}

#if GAMECUBE
S32 zMenuGetCorruptFile(char (*fileName)[64])
{
    for (S32 i = 0; i < corruptFileCount; i++) {
#if IN_JUL19
        strcpy(fileName[i], corruptFile[i]);
#else
        strcpy(fileName[i], corruptFiles[i]);
#endif
    }

    return corruptFileCount;
}
#endif

S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles)
{
    st_XSAVEGAME_DATA* ldinst = xSGInit(XSG_MODE_SAVE);
#if IN_SEP13
    printf("In zMenuCardCheckStartup\n");
#endif
    S32 tgtcnt, tgtmax, rc = FALSE, tgtslot;

    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    bool cardWithSpace = false;

    switch (tgtcnt) {
    case 2:
        card = -1;

#if !IN_JUL19
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
#if GAMECUBE
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            rc = TRUE;
#else
            if (xSGCheckMemoryCard(ldinst, tgtslot)) {
                rc = TRUE;
                if (bytesNeeded) {
                    *bytesNeeded = 0;
                }
                if (availOnDisk) {
                    *availOnDisk = 0;
                }
                if (neededFiles) {
                    *neededFiles = 0;
                }
            } else {
                rc = FALSE;
                *bytesNeeded = -3;
                *availOnDisk = -3;
                *neededFiles = -3;
            }
#endif
            break;
        }
#if GAMECUBE
        if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            rc = TRUE;
            break;
        }
#if IN_JUL19
        if (corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile)) {
#else
        if (corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles)) {
#endif
            *bytesNeeded = -4;
            *availOnDisk = -4;
            *neededFiles = -4;
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            rc = TRUE;
            break;
        }
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        rc = xSGTgtHaveRoom(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#else
        rc = xSGTgtHaveRoomStartup(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#endif
        if (!rc) {
#if IN_JUL19
            card = 0;
#else
            card = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
            rc = FALSE;
        } else {
            cardWithSpace = true;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
#if !IN_JUL19
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
#endif
        xSGTgtSelect(ldinst, 1);
        rc = xSGTgtIsFormat(ldinst, 1);
        if (rc == 0) {
#if GAMECUBE
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
            card = (card == -1) ? 1 : 0;
            rc = TRUE;
#else
            if (xSGCheckMemoryCard(ldinst, tgtslot)) {
                rc = TRUE;
                if (bytesNeeded) {
                    *bytesNeeded = 0;
                }
                if (availOnDisk) {
                    *availOnDisk = 0;
                }
                if (neededFiles) {
                    *neededFiles = 0;
                }
            } else {
                rc = FALSE;
                *bytesNeeded = -3;
                *availOnDisk = -3;
                *neededFiles = -3;
            }
#endif
            break;
        }
#if GAMECUBE
        if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
            card = (card == -1) ? 1 : 0;
            rc = TRUE;
            break;
        }
        if (corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile)) {
            *bytesNeeded = -4;
            *availOnDisk = -4;
            *neededFiles = -4;
            card = (card == -1) ? 1 : 0;
            rc = TRUE;
            break;
        }

        rc = xSGTgtHaveRoom(ldinst, 1, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#else
        rc = xSGTgtHaveRoom(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#endif
        if (!rc) {
#if GAMECUBE
            card = (card == -1) ? 1 : 0;
#else
            if (cardWithSpace) {
                rc = TRUE;
            } else {
                card = xSGTgtPhysSlotIdx(ldinst, 1);
            }
#endif
        }
#endif
        break;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
#if GAMECUBE
        if (tgtslot == 1) {
            card = iSGCheckForWrongDevice();
            if (card >= 0) {
                rc = TRUE;
                *bytesNeeded = -2;
                *availOnDisk = -2;
                *neededFiles = -2;
                break;
            }
        }
#endif

        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtIsFormat(ldinst, 0);
        if (rc == 0) {
#if GAMECUBE
            *bytesNeeded = -1;
            *availOnDisk = -1;
            *neededFiles = -1;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            rc = TRUE;
#else
            if (xSGCheckMemoryCard(ldinst, tgtslot)) {
                rc = TRUE;
                if (bytesNeeded) {
                    *bytesNeeded = 0;
                }
                if (availOnDisk) {
                    *availOnDisk = 0;
                }
                if (neededFiles) {
                    *neededFiles = 0;
                }
            } else {
                rc = FALSE;
                *bytesNeeded = -3;
                *availOnDisk = -3;
                *neededFiles = -3;
            }
#endif
            break;
        }
#if GAMECUBE
        if (rc < 0) {
            *bytesNeeded = -5;
            *availOnDisk = -5;
            *neededFiles = -5;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            rc = TRUE;
            break;
        }
#if IN_JUL19
        if (corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFile)) {
#else
        if (corruptFileCount = xSGCheckForCorruptFiles(ldinst, corruptFiles)) {
#endif
            *bytesNeeded = -4;
            *availOnDisk = -4;
            *neededFiles = -4;
            card = xSGTgtPhysSlotIdx(ldinst, 0);
            rc = TRUE;
            break;
        }
#endif

#if IN_SEP13
        printf("Calling the same xSGTgtHaveRoomStartup it calls on the dev kit\n");
#endif
#if IN_JUL19 || IN_AUG05 || IN_AUG10
        rc = xSGTgtHaveRoom(ldinst, 0, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#else
        rc = xSGTgtHaveRoomStartup(ldinst, 1, 0xCC00, -1, bytesNeeded, availOnDisk, neededFiles);
#endif
        if (!rc) {
            card = xSGTgtPhysSlotIdx(ldinst, 0);
        }
        break;
    case 0:
        rc = TRUE;
#if GAMECUBE
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            *bytesNeeded = -2;
            *availOnDisk = -2;
            *neededFiles = -2;
            break;
        }
#endif
        *bytesNeeded = -3;
        *availOnDisk = -3;
        *neededFiles = -3;
        break;
    }

    xSGDone(ldinst);
    return rc ? FALSE : TRUE;
}

U32 zMenuGetBadCard()
{
    return card + 1;
}

#if IN_JUL19 || IN_AUG05 || IN_AUG10
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController)
#else
void zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                  bool lockController, bool displayDemoBlink)
#endif
{
    if (!filename)
        return;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController);
#else
    zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink);
#endif
    time_last = iTimeGet();
    time_current = time_last;
    sAttractMode_timer = ATTRACTMODE_WAITTIME;
}

S32 zMenuIsFirstBoot()
{
    return sFirstBoot;
}

void zMenuFirstBootSet(S32 val)
{
    sFirstBoot = val;
}
void zMenuPause(bool bPause)
{
    if (!bPause) {
        time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;
        sTimeLast = iTimeGet();
    }
}

void zMenuAllowAtract(bool allowAttract)
{
    sAllowAttract = allowAttract;
}
