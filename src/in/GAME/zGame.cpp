#include "xCommon.h"
#include "zGame.h"

#include "iAsync.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iEnv.h"
#include "iFile.h"
#include "iMemMgr.h"
#include "iPad.h"
#include "iTime.h"
#include "iTRC.h"
#include "iWater.h"
#include "xCM.h"
#include "xColor.h"
#include "xCutsceneMgr.h"
#include "xDebugGraph.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFont.h"
#include "xHud.h"
#include "xMarkerAsset.h"
#include "xModel.h"
#include "xModelBlur.h"
#include "xNavigationMeshAsset.h"
#include "xPad.h"
#include "xRand.h"
#include "xParticleBatch.h"
#include "xRenderState.h"
#include "xRumbleManager.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTextureManager.h"
#include "xTRC.h"
#include "xUpdateCull.h"
#include "xutil.h"
#include "zAsync.h"
#include "zCam.h"
#include "zCamPreset.h"
#include "zCombatSystem.h"
#include "zConfiguration.h"
#include "zCutsceneMgr.h"
#include "zEnt.h"
#include "zEnv.h"
#include "zExplosion.h"
#include "zFire.h"
#include "zFMV.h"
#include "zFX.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zGrass.h"
#include "zHashes.h"
#include "zHud.h"
#include "zLoadingScreen.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMenu.h"
#include "zMusic.h"
#include "zNPCCommon.h"
#include "zOtherAsset.h"
#include "zParticleGenerator.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zPortal.h"
#include "zReticle.h"
#include "zSaveLoad.h"
#include "zScript.h"
#include "zScene.h"
#include "zThrowableSystem.h"
#include "zUI.h"
#include "zUICustom.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zVolume.h"
#include "zBulletTime.h"

#include <rwcore.h>
#include <stdio.h>
#include <string.h>

static U32 sPlayerMarkerStartID;
static F32 sGameOverTimer;
F32 sTimeElapsed;
F32 gRealTimeElapsed;
S64 sTimeLast;
S64 sTimeCurrent;
U32 gLevelChanged;
#if !IN_JUL19
bool gExitAfterPause;
#endif
static S32 g_hiphopReloadHIP;
static S32 g_hiphopForcePortal;
static xTWEAKABLE bool g_renderPreEffects = true;
U32 gzAsyncSceneID;
U32 startPressed = (U32)-1;
U32 gSoak;
#if IN_JUL19 || IN_SEP12 || IN_SEP13
F32 s_dbloop_elapsec;
static U32 s_dbloop_elaptick;
static F32 s_dbloop_fps;
static char switchSceneDest[4];
static bool switchScene;
#endif

char** soaklevels;
#if IN_JUL19
F32 soaktime = 4.0f;
#else
static F32 SOAK_DELAY = 2.0f;
static F32 SOAK_DELAYRAND = 4.0f;
static F32 soaktime = 4.0f;
S32 enableMenuMasher;
S32 enableSuperSoaker;
static U32 superSoakExtraPadOnInput;
static U32 superSoakExtraPadPressInput;
#endif
xPortalAsset dummyPortalAsset;
zPortal dummyPortal;
static U32 loadMeter;

enum en_SOAK_DIR
{
    SOAK_FOR,
    SOAK_BACK,
    SOAK_RAND,
    SOAK_NOMORE,
    SOAK_FORCE = FORCEENUMSIZEINT
};

enum
{
    kAssetTypePlayer = 'PLYR'
};

static void zGameInit_Guts(U32 theSceneID);
static void MoveThePlayerAround();
static void zGameResetPlayerToSceneStart();
static S32 zGameLoopContinue();
static void zGameUpdateMode();
static void DoTheMenuMasher();

static U32 PickNextSoak()
{
    static S32 soakidx = 0;
    static S32 soakcnt = 0;
    static en_SOAK_DIR soakdir = SOAK_FOR;
    static S32 justwrap = 0;
    U32 nextsoak = 0;
    const char* name = NULL;
    const char* spiral = "RANDOM";

    if (soakcnt <= 0) {
        while (soaklevels[soakcnt])
            soakcnt++;
    }

    if (soakcnt == 0) {
        return nextsoak;
    }

    switch (soakdir) {
    case SOAK_FOR:
        spiral = "FORWARD";
        soakidx++;
        if (soakidx >= soakcnt) {
            if (justwrap) soakidx = 0;
            else {
                soakidx = soakcnt - 2;
                soakdir = SOAK_BACK;
                spiral = "BACKWARD";
            }
        }
        name = soaklevels[soakidx];
        break;
    case SOAK_BACK:
        spiral = "BACKWARD";
        soakidx--;
        if (soakidx < 0) {
            if (justwrap) soakidx = soakcnt - 1;
            else {
                soakidx = 0;
                soakdir = SOAK_RAND;
                spiral = "RANDOM";
            }
        }
        name = soaklevels[soakidx];
        break;
    case SOAK_RAND:
    default:
        spiral = "RANDOM";
        U32 tag = globals.sceneCur ? globals.sceneCur->sceneID : 0;
        S32 num_search = 0;
        while (tag == globals.sceneCur->sceneID && num_search < soakcnt) {
            num_search++;
            name = xUtil_select(soaklevels, soakcnt, NULL);
            tag = IDTAG(name[0], name[1], name[2], name[3]);
        }
        break;
    }

    char useme[5] = "";
    if (useme[0]) name = useme;

    nextsoak = IDTAG(name[0], name[1], name[2], name[3]);

    static U32 sumtotal = 0;
    sumtotal++;
    iprintf("SOAKTEST: Portal -> Next scene: %s  Total switches: %d (%s)\n", name, sumtotal, spiral);
    printf("SOAKTEST: Portal -> Next scene: %s  Total switches: %d (%s)\n", name, sumtotal, spiral);

    return nextsoak;
}

static void* asyncLoadSubthread(void*)
{
    zGameInit_Guts(gzAsyncSceneID);
    iAsyncTerminate();
    return NULL;
}

static void zGameInit_Guts(U32 theSceneID)
{
    xRumble::Manager::Get().Reset();

    xCameraFXKill();

    if (g_hiphopReloadHIP)
        zSceneInit(theSceneID, 1);
    else
        zSceneInit(theSceneID, 0);

    g_hiphopReloadHIP = FALSE;
    g_hiphopForcePortal = FALSE;
    zCamSceneEnter(*globals.sceneCur, g_I3);

    zMusicInit();

    zNPC::init_system();

    zGameInitPlayer();
#if !IN_JUL19
    zCamReset(*xEntGetFrame(ZPLAYER));
#endif
}

void zGameInit(U32 theSceneID)
{
#if !IN_JUL19
    stats::reset();
#endif

    globals.LoadingScene = true;
    if (globals.asyncLoadingScreen) {
        gzAsyncSceneID = theSceneID;
        loadSceneID = theSceneID;
        zLoadingScreen screen;
        globals.InitializingLoadingScreen = true;
        zAsync::Init(&screen);
        zAsync::Allocate();
        globals.InitializingLoadingScreen = false;
        iAsyncStart(zAsync::RenderThread);
        asyncLoadSubthread(NULL);
        zAsync::Free();
    } else {
        zGameInit_Guts(theSceneID);
    }
    globals.LoadingScene = false;
}

void zGameExit()
{
    zGameExtras_SceneExit();

#if !IN_JUL19
    xRumble::Manager::Get().Reset();
#endif
    zHud::hud_system::instance().destroy();
    zMusicKill();
#if IN_JUL19
    xSndMgrStopSounds(xSndCat_ALL);
#else
    xSndMgrStopSounds(xSndCat_ALL, false);
#endif
    xSndMgrUpdate();

    zCamSceneExit();

    if (g_hiphopReloadHIP)
        zSceneExit(1);
    else
        zSceneExit(0);
}

void zGameSetup()
{
#if !IN_JUL19
    globals.beforeFirstFrame = true;

    zUICustomStatBox::collect_data();
#endif

    zSceneSetup();

    RpWorld* world = globals.sceneCur->env->geom->world;
    xModel_SceneEnter(world);
    zFX_SceneEnter(world);

    zEnvStartingCamera(gCurEnv);

    xScrFxReset();

    zSceneLoad(globals.sceneCur);

    zMusicUpdate(0.0001f);

    if (globals.ForceCinematic > 0) {
        S32 csncount = xSTAssetCountByType('CSNM');
        if (globals.ForceCinematic <= csncount) {
            for (S32 cnum = 0; cnum < csncount; cnum++) {
                if (cnum == globals.ForceCinematic - 1) {
                    zEntEvent(zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventPreload);
                } else {
                    zEntEvent(zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventDisable);
                }
            }
        } else {
            globals.ForceCinematic = 0;
        }
    }
    else if (globals.ForceCinematic == -1) {
        globals.ForceCinematic = 1;
    }

    xSkyDome_Setup();

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    zEntEventAll(NULL, 0, eEventSceneEnter);

    if (gLevelChanged) {
        zEntEventAll(NULL, 0, eEventLevelBegin);
    }

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    iWaterSceneEnter(globals.currWorld);
#endif

    if (globals.updateMgr) {
        xUpdateCull_Update(globals.updateMgr);
    }

    zLOD_Update(100);

    zGameExtras_SceneInit();

    zGameSetupPlayer();

    zSceneStoreCheckPoint(0);

    zCamPreset::apply_on_scene_prepare();

#if !IN_JUL19
    globals.beforeFirstFrame = false;
#endif
}

void zGamePreRender()
{
    if (!g_renderPreEffects || !globals.sceneCur->enableDrawing)
        return;

    zGrass::pre_render();
    zExplosion::pre_render();
    zFire::pre_render();
    zParticlePreRender();
    xParticleBatchPreRender();
    xScreenWarp::pre_render();
}

static S64 t0, t1, w0, w1, gloop_time, gwait_time;
static S32 gloop_ct;
static F32 gloop_time_secs, gwait_time_secs, gloop_net_time_secs;

void zGameLoop()
{
    S32 ostrich_delay = 10;

    zGameStateSwitch(eGameState_Play);

#if IN_JUL19
    sTimeLast = iTimeGet() - (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC);
#endif
    if (globals.cmgr) {
        zCutsceneMgrFinishLoad(globals.cmgr);
    } else {
        zHud::hud_system::instance().show();
    }

#if !IN_JUL19
    sTimeLast = iTimeGet() - (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC);
#endif

    gSceneFrameCount = 0;

    do {
#if !IN_JUL19
        if (gSoak && enableMenuMasher) {
            DoTheMenuMasher();
        }

        OSCheckActiveThreads();
#endif

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        switchScene = false;
#endif

        sTimeCurrent = iTimeGet();
        sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);

#if !IN_JUL19
        if (gWasDiskError) {
            sTimeElapsed = 1.0f / 30.0f;
            gWasDiskError = FALSE;
        }

        static xTWEAKABLE F32 gc_max_dt = 1.0f / 6.0f;
        if (sTimeElapsed > gc_max_dt) {
            sTimeElapsed = gc_max_dt;
        }
#endif

        gRealTimeElapsed = sTimeElapsed;

#if !IN_JUL19
        if (!globals.cmgr || !globals.cmgr->csn->Ready) {
            sTimeElapsed *= globals.timeMultiplier;
        }
#endif

        sTimeElapsed = zBulletTime_Update(sTimeElapsed);

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        s_dbloop_elaptick = t1 - t0;
        s_dbloop_elapsec = gRealTimeElapsed;
        s_dbloop_fps = gRealTimeElapsed != 0.0f ? 1.0f / gRealTimeElapsed : 0.0f;
#endif

#if IN_JUL19
        if (globals.slowdown) {
#else
        if (globals.slowdown && !zGameIsPaused()) {
#endif
            sTimeElapsed /= 1 << globals.slowdown;
        }

        sTimeLast = sTimeCurrent;

        t0 = t1;
        t1 = iTimeGet();

        gloop_time += t1 - t0;
        gloop_ct++;
        gloop_time_secs = iTimeDiffSec(gloop_time) / gloop_ct;
        gloop_net_time_secs = iTimeDiffSec(gloop_time - gwait_time) / gloop_ct;

        xPadUpdate(globals.currentActivePad, sTimeElapsed);

#if !IN_JUL19
        if (gSoak && (enableMenuMasher || enableSuperSoaker)) {
            mPad[globals.currentActivePad].on |= superSoakExtraPadOnInput;
            mPad[globals.currentActivePad].pressed |= superSoakExtraPadPressInput;
        }
#endif

        if (globals.player.g.AttractModeDuringGameplay) {
            static F32 sAttractMode_timer = 45.0f;

            if (!globals.cmgr)
                sAttractMode_timer -= sTimeElapsed;

            if (mPad[globals.currentActivePad].pressed || mPad[globals.currentActivePad].analog[0].mag ||
                mPad[globals.currentActivePad].analog[1].mag)
                sAttractMode_timer = 45.0f;

            if (sAttractMode_timer < 0.0f) {
                zGameStateSwitchEvent(eEventDispatcher_SetGameState_Exit);
                sAttractMode_timer = 45.0f;
            }
        }

        if (IsPS2Demo()) {
            if ((xglobals->pad0->on & (k_XPAD_START | k_XPAD_SELECT)) == (k_XPAD_START | k_XPAD_SELECT)) {
                xglobals->PS2demo->bail_timer += sTimeElapsed;
                if (xglobals->PS2demo->bail_timer >= 1.0f) {
                    xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_PLAYABLE_QUIT;
                    xglobals->PS2demo->quit = 1;
                }
            } else {
                xglobals->PS2demo->bail_timer = 0.0f;
            }

            if (!zGameIsPaused() && !zMenuRunning() && !globals.cmgr) {
                xglobals->PS2demo->gameplay_timer -= sTimeElapsed;
            }

            if (xglobals->PS2demo->gameplay_timer < 0.0f) {
                xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_PLAYABLE_GAMEPLAY_TIMEOUT;
                xglobals->PS2demo->quit = 1;
            }
        }

        iTRC_CHECK();

        xPadNormalizeAnalog(*globals.pad[globals.currentActivePad], 40, 127);

        *(volatile F32*)&globals.update_dt = sTimeElapsed; // FAKEMATCH: volatile

        zGameExtras_SceneUpdate(sTimeElapsed);

        iFileAsyncService();

        xDrawBegin();

        S32 isPaused = zGameIsPaused();

#if !IN_JUL19
        GXDrawDone();
#endif

        zSceneUpdate(sTimeElapsed);

        if (!isPaused) {
            ZPLAYER->update(ZPLAYER, globals.sceneCur, sTimeElapsed);
        }

        zCombatSystemUpdate(sTimeElapsed);

        zThrowableSystemUpdate(sTimeElapsed);

        zReticle_Update(sTimeElapsed);

        if (!isPaused) {
            xMat4x3 playerMat = *xEntGetFrame(ZPLAYER);
            playerMat.pos.y += 1.6f;

            xVec3 playerVel;
            if (!xfeq0(sTimeElapsed)) {
                playerVel = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos) / sTimeElapsed;
            } else {
                playerVel.assign(0.0f);
            }

            xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);

            xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, globals.cam->vel);
        }

        xSndMgrUpdate();

        for (U32 i = 0; i < 4; i++) {
            xRumble::Manager::Get().Update(globals.pad[i], ZPLAYER->frame->mat.pos, sTimeElapsed,
#if IN_JUL19
                                           gGameMode == eGameMode_Pause);
#else
                                           gGameMode == eGameMode_Pause || gGameMode == eGameMode_Save);
#endif
        }

#if IN_JUL19
        zSceneUpdateSFXWidgets();
#endif

        xModelBlur::update_all(sTimeElapsed);

        S32 asfg;
        if (sTimeElapsed < EPSILON) {
            asfg = 123;
        }
        zCamPreset::update_all(sTimeElapsed);

        if (!isPaused) {
            if (zBulletTime_IsActive()) {
                zCamUpdate(sTimeElapsed * zBulletTime_GetScale());
            } else {
                zCamUpdate(sTimeElapsed);
            }
        }

        xCameraFXBegin(globals.cam->mat);
        xCameraFXUpdate(globals.cam->mat, globals.screen->icam, sTimeElapsed);

        zScene_UpdateFlyToInterface(sTimeElapsed);

        w0 = iTimeGet();

        zCamPrepareRender();

        zGamePreRender();

        zCamBeginRender();

        w1 = iTimeGet();
        gwait_time += w1 - w0;
        gwait_time_secs = iTimeDiffSec(gwait_time) / gloop_ct;

        xScrFxUpdate(globals.screen->icam, sTimeElapsed);

        zVolume_OccludePrecalc(&globals.cam->mat.pos);

        zSceneRender();

        xFontPrintTopText();

        xDebugUpdate();

        xDebugGraphRender();

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        {
            char tmpStr[384];
            tmpStr[0] = '\0';
#if IN_JUL19
            static S32 displayToggle = globals.demoType == zDT_NONE ? 1 : 0;
#else
            static S32 displayToggle = globals.bAllowMasterCheats ? 1 : 0;
#endif
            xPad* pad = globals.pad0;

            if ((pad->on & (k_XPAD_L2 | k_XPAD_R2)) == (k_XPAD_L2 | k_XPAD_R2) && (pad->pressed & k_XPAD_B))
                displayToggle = ++displayToggle % 2;

            if (displayToggle && globals.bAllowMasterCheats) {
#if IN_JUL19
                sprintf(tmpStr, "NNNN   %.1f %.1f %.1f\nFPS=%5.2f\n",
                        ZPLAYER->model->Mat->pos.x, ZPLAYER->model->Mat->pos.y, ZPLAYER->model->Mat->pos.z,
                        s_dbloop_fps);
#elif IN_SEP12
                sprintf(tmpStr, "NNNN   %.1f %.1f %.1f Build 300\nFPS=%5.2f",
                        ZPLAYER->model->Mat->pos.x, ZPLAYER->model->Mat->pos.y, ZPLAYER->model->Mat->pos.z,
                        s_dbloop_fps);
#else
                sprintf(tmpStr, "NNNN   %.1f %.1f %.1f Build 302\nFPS=%5.2f",
                        ZPLAYER->model->Mat->pos.x, ZPLAYER->model->Mat->pos.y, ZPLAYER->model->Mat->pos.z,
                        s_dbloop_fps);
#endif

                tmpStr[0] = (globals.sceneCur->sceneID >> 24) & 0xFF;
                tmpStr[1] = (globals.sceneCur->sceneID >> 16) & 0xFF;
                tmpStr[2] = (globals.sceneCur->sceneID >> 8) & 0xFF;
                tmpStr[3] = globals.sceneCur->sceneID & 0xFF;
            }

            if (tmpStr[0]) {
                static xfont debugStr = xfont::create(2, NSCREENX(12.0f), NSCREENY(16.0f), 0.0f);

                char* nextToken;
                const char* foo = xStrTok(tmpStr, "\n", &nextToken);
                F32 y = 48.0f;
                if (foo) {
                    debugStr.start_render();
                    while (foo) {
                        debugStr.irender(foo, NSCREENX(40.0f), NSCREENY(y));
                        y += 18.0f;
                        foo = xStrTok(NULL, "\n", &nextToken);
                    }
                    debugStr.stop_render();
                }
            }
        }
#endif

#if IN_SEP12 || IN_SEP13
        {
            char str[8];
            SCENEIDSTR(xglobals->sceneCur->sceneID, str);

            char tmpstr[256];
            S32 memfree = (iMemMgrGetMinFreeSpace() + 511) >> 10;

            if (globals.cmgr) {
                sprintf(tmpstr, "%s memfree:  %5d KB (CUTSCENE)\n", str, memfree);
            } else {
                sprintf(tmpstr, "%s memfree:  %5d KB\n", str, memfree);
            }

            if (gFrameCount % 60 == 0) {
                OSReport(tmpstr);
            }

            static xtextbox tb =
                xtextbox::create(xfont::create(0, NSCREENX(18.0f), NSCREENY(24.0f), 0.0f), screen_bounds, 0);
            tb.bounds = screen_bounds;
            tb.bounds.contract(NSCREENX(8.0f), NSCREENY(84.0f), NSCREENX(8.0f), NSCREENY(24.0f));
            tb.set_text(tmpstr);
            tb.render(false);
        }
#endif

        xDrawEnd();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
#if IN_JUL19
            xSndMgrStopSounds(xSndCat_ALL);
#else
            xSndMgrStopSounds(xSndCat_ALL, false);
#endif
            xSndMgrUpdate();

            iPadStopRumble(globals.pad0);
        }

        zCamEndRender();
        iEnvEndRenderFX(NULL);

        RwGameCubeSetMinRetraceCount(globals.minVSyncCnt);

        iCameraShowRaster(globals.screen->icam);

        xCameraFXEnd(globals.cam->mat, globals.screen->icam);

        zMusicUpdate(sTimeElapsed);

        zGameUpdateMode();

        gFrameCount++;
        gSceneFrameCount++;

        if (ostrich_delay > 0) {
            ostrich_delay--;
        } else {
            zGameSetOstrich(eGameOstrich_InScene);

#if IN_JUL19
            if (gTrcPad[0].state != TRC_PadInserted && !globals.NoPadCheck &&
                !globals.dontShowPadMessageDuringLoadingOrCutScene) {
#else
            bool controlOn = !globals.player.ControlOff;
            bool moviePadInsertion = !globals.dontShowPadMessageDuringLoadingOrCutScene && controlOn &&
                                     gTrcPad[0].state != TRC_PadInserted && !globals.NoPadCheck;

            if (moviePadInsertion) {
#endif
                globals.dontShowPadMessageDuringLoadingOrCutScene = true;
                xTRCPad(gTrcPad[0].id, TRC_PadMissing);
#if IN_JUL19
                zGamePause();
#endif
            }

#if !IN_JUL19
            zSaveLoadAutoSaveUpdate();
#endif
        }

#if IN_JUL19 || IN_SEP12 || IN_SEP13
        if (switchScene) {
            static zPortal portal;
            static xPortalAsset portalAsset;

            memset(&portalAsset, 0, sizeof(xPortalAsset));

            portalAsset.baseType = eBaseTypePortal;
            portalAsset.assetCameraID = HASH_START;
            portalAsset.assetMarkerID = HASH_WARP_MARKER;
            portalAsset.sceneID = (switchSceneDest[0] << 24) | (switchSceneDest[1] << 16) |
                                  (switchSceneDest[2] << 8) | switchSceneDest[3];

            zMusicKill();
            zPortalInit(&portal, &portalAsset);
            zSceneSwitch(&portal, 1);
            zGameStateSwitchEvent(eEventDispatcher_SetGameState_Play);
        }
#endif

#if !IN_JUL19
        if (!zGameIsPaused() && gExitAfterPause) {
            zGameStateSwitchEvent(eEventDispatcher_SetGameState_Exit);
            zUIIncrediblesResetGame();
            gExitAfterPause = false;
        }
#endif
    } while (zGameLoopContinue());
}

S32 zGameIsPaused()
{
    if (gGameMode == eGameMode_Pause) {
        return TRUE;
    }

    if (gGameMode == eGameMode_Save) {
        return TRUE;
    }

    if (gGameMode == eGameMode_Title) {
        return TRUE;
    }

#if !IN_JUL19
    if (gGameMode == eGameMode_Load) {
        return TRUE;
    }

    if (gGameMode == eGameMode_Save) {
        return TRUE;
    }
#endif

    if (gGameMode == eGameMode_Intro) {
#if IN_JUL19
        return TRUE;
#else
        return FALSE;
#endif
    }

    if (gGameMode == eGameMode_Boot) {
        return TRUE;
    }

    return FALSE;
}

static S32 zGameLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit) {
        return FALSE;
    }

    if (gGameMode == eGameMode_Game) {
        return gGameState == eGameState_Play || gGameState == eGameState_GameOver || gGameState == eGameState_GameStats;
    }

    if (gGameMode == eGameMode_Save) {
        zSaveLoad_SaveLoop();
        sTimeLast = iTimeGet();
        t1 = iTimeGet();
    }

    return TRUE;
}

pause_ability zGameOkToPause()
{
#if IN_JUL19
    if (globals.cmgr) {
#else
    if (globals.cmgr || xCMisRunning() || zGameIsPaused() || globals.player.ControlOff) {
#endif
        return PA_NONE;
    }

#if !IN_JUL19
    if (gTrcPad[0].state == TRC_PadMissing) {
        return PA_STALL;
    }
#endif

    return PA_MENU;
}

void zGamePause()
{
    if (gGameMode != eGameMode_Pause) {
        zBulletTime_Stop();

        zGameModeSwitch(eGameMode_Pause);
        zGameStateSwitch(eGameState_FirstTime);

        xRumble::Manager::Get().StopRumbling();

        zEntEvent("techbutton6_click", eEventPlay);
    }
}

void zGameStall()
{
}

static void zGameUpdateMode()
{
    if (gGameMode == eGameMode_Game) {
        if (gSoak) {
            if (gGameState == eGameState_Play && !globals.cmgr) {
                soaktime -= 2.0f * SECS_PER_VBLANK;
                if (soaktime < 0.0f) {
                    xMemDebug_SoakLog(xUtil_idtag2string(globals.sceneCur->sceneID));

                    gGameState = eGameState_SceneSwitch;
                    dummyPortalAsset.assetCameraID = 0;
                    dummyPortalAsset.assetMarkerID = 0;
                    dummyPortalAsset.ang = 0.0f;
                    dummyPortalAsset.sceneID = PickNextSoak();

                    dummyPortal.passet = &dummyPortalAsset;
                    globals.sceneCur->pendingPortal = &dummyPortal;

#if IN_JUL19
                    soaktime = 4.0f * xurand() + 0.2f;
#else
                    soaktime = SOAK_DELAYRAND * xurand() + SOAK_DELAY;
#endif
                }

#if !IN_JUL19
                if (enableSuperSoaker) {
                    MoveThePlayerAround();
                }
#endif
            }
        }

        if (gGameState == eGameState_Play) {
            iTimeGameAdvance(sTimeElapsed);

            if (globals.pad0->pressed & k_XPAD_START) {
#if IN_JUL19
                if (zGameOkToPause()) {
                    if (!startPressed) {
                        zUIIncrediblesSetPauseType(PAUSE_NORMAL);
                        zGamePause();
                    } else {
                        xTRCReset();
                        startPressed = TRUE;
                    }
                }
#else
                switch (zGameOkToPause()) {
                case PA_NONE:
                    xTRCReset();
                    startPressed = TRUE;
                    break;
                case PA_MENU:
                    zUIIncrediblesSetPauseType(PAUSE_NORMAL);
                    if (!startPressed) {
                        zGamePause();
                    }
                    break;
                case PA_STALL:
                    zGameStall();
                    break;
                }
#endif
            } else {
                startPressed = FALSE;
            }

            if (globals.demoType == zDT_E3 && (globals.pad0->pressed & (k_XPAD_B | k_XPAD_D | k_XPAD_L1 | k_XPAD_R1)) &&
                (globals.pad0->on & (k_XPAD_B | k_XPAD_D | k_XPAD_L1 | k_XPAD_R1)) == (k_XPAD_B | k_XPAD_D | k_XPAD_L1 | k_XPAD_R1)) {
                zSceneReset();
            }
        }
        else if (gGameState == eGameState_GameStats) {
        } else if (gGameState == eGameState_SceneSwitch) {
            xPortalAsset* passet = globals.sceneCur->pendingPortal->passet;
            U32 nextSceneID = passet->sceneID;

            sPlayerMarkerStartID = passet->assetMarkerID;
            U32 sPlayerMarkerStartCamID = passet->assetCameraID;

            zGameExit();

#if !IN_JUL19
            xTextureManager::Get().FreeMemory();
#endif

            zGameInit(nextSceneID);
            zGameSetup();

#if !IN_JUL19
            globals.sceneCur->enableDrawing = true;
#endif

            if (globals.cmgr) {
                zCutsceneMgrFinishLoad(globals.cmgr);
            } else {
                zHud::hud_system::instance().show();
            }

            zSceneStoreCheckPoint(sPlayerMarkerStartCamID);

            sTimeLast = iTimeGet() - (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC);

            zGameStateSwitch(eGameState_Play);

#if !IN_JUL19
            stats::reset();
#endif
            zUICustomStatBox::collect_data();
        }
        else if (gGameState == eGameState_LoseChance) {
            zSceneReset();

            zGameStateSwitch(eGameState_Play);
        }
        else if (gGameState == eGameState_GameOver) {
            if (sGameOverTimer == 0.0f) {
                sGameOverTimer = 5.0f;

                xScrFxFade(&g_CLEAR, &g_BLACK, 0.9f * sGameOverTimer, 1);
            } else {
                sGameOverTimer -= sTimeElapsed;
                xprintf("GAME OVER (%f secs)\n", sGameOverTimer);
                if (sGameOverTimer <= 0.0f) {
                    sGameOverTimer = 0.0f;
                    zGameStateSwitch(eGameState_Exit);
                }
            }
        }
        else if (gGameState == eGameState_Exit) {
            sGameOverTimer = 0.0f;
        }
    }
}

void zGameTakeSnapShot(RwCamera*)
{
}

RwCamera* sGameScreenTransCam;
static RpWorld* gWorld;
static RpLight* DirectionalLight;

void zGameScreenTransitionBegin()
{
    if (globals.asyncLoadingScreen) {
        return;
    }

    RwFrame* frame;

    zGameSetOstrich(eGameOstrich_Loading);

    globals.dontShowPadMessageDuringLoadingOrCutScene = false;

    sGameScreenTransCam = iCameraCreate(FB_XRES, FB_YRES);
    if (!sGameScreenTransCam) {
        return;
    }

    DirectionalLight = RpLightCreate(rpLIGHTDIRECTIONAL);
    if (!DirectionalLight) {
        return;
    }

    RwRGBAReal col;
    col.red = col.green = col.blue = 1.0f;
    col.alpha = 0.0f;
    RpLightSetColor(DirectionalLight, &col);

    frame = RwFrameCreate();
    RpLightSetFrame(DirectionalLight, frame);

    RwBBox box;
    box.sup.x = 10000.0f;
    box.sup.y = 10000.0f;
    box.sup.z = 10000.0f;
    box.inf.x = -10000.0f;
    box.inf.y = -10000.0f;
    box.inf.z = -10000.0f;
    gWorld = RpWorldCreate(&box);

    RpWorldAddCamera(gWorld, sGameScreenTransCam);

    zGameTakeSnapShot(sGameScreenTransCam);
}

void zGameScreenTransitionUpdate(F32 percentComplete, char* msg)
{
    if (globals.asyncLoadingScreen) {
        return;
    }

    if (zMenuIsFirstBoot()) {
        return;
    }

    zGameScreenTransitionUpdate(percentComplete, msg, NULL);
}

U32 bgID = HASH_fx_boomball_smoke_RW3;
F32 bgu1;
F32 bgv1;
F32 bgu2 = 1.333f;
F32 bgv2 = 1.0f;
U8 bgr = 96;
U8 bgg = 96;
U8 bgb = 96;
U8 bga = 128;

void zGameScreenTransitionUpdate(F32 percentComplete, char* msg, U8* rgba)
{
    if (globals.asyncLoadingScreen) {
        return;
    }

    if (zMenuIsFirstBoot()) {
        return;
    }

    RwRGBA back_col = { 0, 0, 0, 255 };

    if (rgba) {
        back_col.red = rgba[0];
        back_col.green = rgba[1];
        back_col.blue = rgba[2];
        back_col.alpha = rgba[3];
    }

    xPadUpdate(globals.currentActivePad, sTimeElapsed);

    xDrawBegin();

    if (sGameScreenTransCam) {
        iTRC_CHECK();

        RwCameraClear(sGameScreenTransCam, &back_col, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);

        RwCameraBeginUpdateWrapper(sGameScreenTransCam);

        RwTexture* tex = (RwTexture*)xSTFindAsset(bgID);
        if (tex) {
            RwRaster* ras = tex->raster;
            if (ras) {
                F32 recipCamZ = 1.0f / RwCameraGetFarClipPlane(sGameScreenTransCam);

                RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDZERO);
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
                RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)ras);

                RwIm2DVertex vx[4];
                RwReal z = RwIm2DGetFarScreenZ();

                RwIm2DVertexSetScreenX(&vx[0], 0.0f);
                RwIm2DVertexSetScreenY(&vx[0], 0.0f);
                RwIm2DVertexSetScreenZ(&vx[0], z);
                RwIm2DVertexSetRecipCameraZ(&vx[0], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[0], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[0], bgu1, recipCamZ);
                RwIm2DVertexSetV(&vx[0], bgv1, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[1], 0.0f);
                RwIm2DVertexSetScreenY(&vx[1], FB_YRES);
                RwIm2DVertexSetScreenZ(&vx[1], z);
                RwIm2DVertexSetRecipCameraZ(&vx[1], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[1], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[1], bgu1, recipCamZ);
                RwIm2DVertexSetV(&vx[1], bgv2, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[2], FB_XRES);
                RwIm2DVertexSetScreenY(&vx[2], 0.0f);
                RwIm2DVertexSetScreenZ(&vx[2], z);
                RwIm2DVertexSetRecipCameraZ(&vx[2], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[2], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[2], bgu2, recipCamZ);
                RwIm2DVertexSetV(&vx[2], bgv1, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[3], FB_XRES);
                RwIm2DVertexSetScreenY(&vx[3], FB_YRES);
                RwIm2DVertexSetScreenZ(&vx[3], z);
                RwIm2DVertexSetRecipCameraZ(&vx[3], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[3], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[3], bgu2, recipCamZ);
                RwIm2DVertexSetV(&vx[3], bgv2, recipCamZ);

                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vx, 4);

                RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
                RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
                RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
            }
        }
    }

    xprintf("Loading... %3.2f\n", percentComplete);
    if (msg) {
        xprintf(msg);
    }

    char meter[256] = "...";
    switch ((loadMeter / 25) % 5) {
    case 0:
        strcpy(meter, "   ");
        break;
    case 1:
        strcpy(meter, ".  ");
        break;
    case 2:
        strcpy(meter, ".. ");
        break;
    case 3:
        strcpy(meter, "...");
        break;
    case 4:
        loadMeter = 0;
        break;
    }

    loadMeter++;

    xDebugUpdate();
    xDrawEnd();

    if (sGameScreenTransCam) {
        RwCameraEndUpdate(sGameScreenTransCam);

        RwCameraShowRaster(sGameScreenTransCam, NULL, rwRASTERFLIPWAITVSYNC);
    }
}

void zGameScreenTransitionEnd()
{
    if (globals.asyncLoadingScreen) {
        return;
    }

    _rwFrameSyncDirty();

    if (DirectionalLight) {
        RpLightDestroy(DirectionalLight);
        DirectionalLight = NULL;
    }

    if (gWorld) {
        if (sGameScreenTransCam) {
            RpWorldRemoveCamera(gWorld, sGameScreenTransCam);
            iCameraDestroy(sGameScreenTransCam);
            sGameScreenTransCam = NULL;
        }

        RpWorldDestroy(gWorld);
        gWorld = NULL;
    }
}

void zGameInitPlayer()
{
    xEntAsset* asset;
    S32 playerCount = xSTAssetCountByType(kAssetTypePlayer);

    asset = (xEntAsset*)xSTFindAssetByType(kAssetTypePlayer, playerCount - 1, NULL);
    asset->baseType = eBaseTypePlayer;

    asset->modelInfoID = xStrHash(zConfig_getPlayerModelInfoString(globals.playerTag));
    ZPLAYER->SetLorezModelID(zConfig_getPlayerLorezModelID(globals.playerTag));
    ZPLAYER->Init(asset);

    zPlayerReset(ZPLAYER);
}

void zGameSetupPlayer()
{
    zGameResetPlayerToSceneStart();
}

static void zGameResetPlayerToSceneStart()
{
    if (!sPlayerMarkerStartID)
        return;

    pointer_asset* pointer = (pointer_asset*)xSTFindAsset(sPlayerMarkerStartID);

    if (pointer && pointer->valid()) {
        xEntFrame* frame = ZPLAYER->frame;
        frame->mat.pos = pointer->loc;
        frame->rot.angle = DEG2RAD(pointer->yaw);
        frame->rot.axis = xVec3::m_UnitAxisY;
        xMat3x3Euler(&ZPLAYER->frame->mat, frame->rot.angle, 0.0f, 0.0f);
        xMat4x3Copy((xMat4x3*)ZPLAYER->model->Mat, &frame->mat);
        zCamReset(frame->mat);
    } else {
        xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(sPlayerMarkerStartID);

        if (marker) {
            xVec3Copy(&ZPLAYER->frame->mat.pos, &marker->pos);
        }
    }

    sPlayerMarkerStartID = 0;
}

#if !IN_JUL19
void zGameDemoText(F32 fTime)
{
    static F32 lastTime = 0.0f;
    static F32 presentTime = 0.0f;
    static const char* TXT_DEMO = NULL;

    if (!TXT_DEMO)
        TXT_DEMO = xTextFindString("TXT_DEMO");

    if (lastTime > fTime)
        lastTime = fTime;

    F32 elapsedTime = fTime - lastTime;

    lastTime = fTime;
    presentTime += elapsedTime;
    if (presentTime > 1.0f) {
        presentTime = 0.0f;
    }

    F32 fAlpha;
    if (presentTime < 0.5f) {
        F32 fPot = presentTime / 0.5f;
        fAlpha = 0.8f * fPot + -0.2f * (1.0f - fPot);
        fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);
    } else {
        F32 fPot = (presentTime - 0.5f) / 0.5f;
        fAlpha = -0.2f * fPot + 0.8f * (1.0f - fPot);
        fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);
    }

    U8 alpha = 255.0f * fAlpha + 0.5f;
    xColor color = { 0xFF, 0xFF, 0x00, alpha };
    xColor dropcolor = { 0x52, 0x00, 0x8B, alpha };
    basic_rect<F32> bounds = { 0.0f, 0.25f, 1.0f, 1.0f };

    static xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(27.0f), NSCREENY(32.0f), 0.0f, color, bounds, dropcolor, -3.0f, 3.0f), bounds);

    tb.font.color = color;
    tb.font.shadowColor = dropcolor;
    tb.set_text(TXT_DEMO);
    tb.render();
}
#endif

static void MoveThePlayerAround()
{
}

static void DoTheMenuMasher()
{
}
