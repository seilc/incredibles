#include "xCommon.h"
#include "zMain.h"

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
#include "iAsync.h"
#endif
#include "iCamera.h"
#include "iFile.h"
#include "iFMV.h"
#if PS2
#include "isavegame.h"
#endif
#include "iSystem.h"
#include "xBehaveMgr.h"
#include "xCam.h"
#if PS2
#include "xDebug.h"
#endif
#include "xEntBoulder.h"
#include "xEntMotion.h"
#include "xFont.h"
#include "xFXHighDynamicRange.h"
#include "xHud.h"
#include "xIni.h"
#include "xMemory.h"
#include "xOutputMgr.h"
#include "xProjectedTexture.h"
#include "xRenderBuffer.h"
#include "xScrFx.h"
#include "xserializer.h"
#include "xSubTitles.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "zAssetTypes.h"
#include "zCameraTweak.h"
#include "zCheat.h"
#include "zCineFX.h"
#include "zCombatSystem.h"
#include "zCombo.h"
#include "zConfiguration.h"
#include "zDispatcher.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zLoadingScreen.h"
#include "zMenu.h"
#include "zNPCCombat.h"
#include "zNPCMgr.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSplash.h"
#include "zTalkBox.h"
#include "zUIIncredibles.h"
#include "zVar.h"
#if PS2
#include "zWater.h"
#endif

#include <ctype.h>

#if PS2
static char* ISG_GC_GAMENAME = "????";
#else
static char* ISG_GC_GAMENAME = "GICE";
#endif

F32 VBLANKS_PER_SEC = 60.0f;
F32 SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;
U32 FB_XRES = SCREEN_WIDTH;
U32 FB_YRES = SCREEN_HEIGHT;
#if PS2
U32 FB_DEPTH = 32;
#else
U32 FB_DEPTH = 24;
#endif
U32 SCENE_ID_MNU_INGAME;
U32 SCENE_ID_MNU_START;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
S32 GCN_DEMO_PARAM;
#endif
eGameVidMode gVidMode;
zGlobals globals;
xGlobals* xglobals = &globals;
F32 ShortbreadCookieJar;
S32 gBuildNumber = BUILDNUM;
U32 gEE2BuildNumber = 0x000A000F;

enum eStartupErrors
{
    eNoError,
    eNoFormat,
    eDamagedCard,
    eWrongDevice,
    eNoCards,
    eCorruptFile,
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    eMaxSaveFiles,
#endif
    eNoController
};

static S32 sShowMenuOnBoot = TRUE;
static st_SERIAL_PERCID_SIZE g_xser_sizeinfo[] = {
    { 'PLYR', 0x148 },
    { 0, 0 }
};

static void zMainOutputMgrSetup();
static void zMainInitGlobals();
static void zMainParseINIGlobals(xIniFile* ini);
static void zMainMemLvlChkCB();
static void zMainLoop();
static void zMainReadINI(const char* iniName);
static void zMainMemCardQueryPost(S32 bytesNeeded, S32 availOnDisk, S32 neededFiles, S32 showMsg);
static void zMainLoadFontHIP();

void zMainSetPAL()
{
    gVidMode = eGameVidModePAL;
}
void zMainSetNTSC()
{
    gVidMode = eGameVidModeNTSC;
}

namespace {

enum
{
    gMaxCountryCodes = 4
};

S32 gCountryCodeCount;
char gCountryCodes[gMaxCountryCodes][3];

inline void set_rect_vert(RwIm2DVertex& vert, F32 x, F32 y, F32 z, F32 u, F32 v, F32 rcz)
{
    RwIm2DVertexSetScreenX(&vert, x);
    RwIm2DVertexSetScreenY(&vert, y);
    RwIm2DVertexSetScreenZ(&vert, z);
    RwIm2DVertexSetRecipCameraZ(&vert, rcz);
    RwIm2DVertexSetU(&vert, u, rcz);
    RwIm2DVertexSetV(&vert, v, rcz);
    RwIm2DVertexSetIntRGBA(&vert, 255, 255, 255, 255);
}

inline void set_rect_verts(RwIm2DVertex* vert, F32 x, F32 y, F32 w, F32 h, F32 z, F32 ooz)
{
    set_rect_vert(vert[0], x, y, z, 0.0f, 0.0f, ooz);
    set_rect_vert(vert[1], x, y + h, z, 0.0f, 1.0f, ooz);
    set_rect_vert(vert[2], x + w, y, z, 1.0f, 0.0f, ooz);
    set_rect_vert(vert[3], x + w, y + h, z, 1.0f, 1.0f, ooz);
}

void render_rect(const basic_rect<F32>& bounds)
{
    if (bounds.empty()) return;
    RwReal z = RwIm2DGetNearScreenZ();
    if (xabs(z) <= EPSILON)
        z = (z >= 0.0f) ? EPSILON : -EPSILON;
    F32 cooz = 1.0f / z;
    RwIm2DVertex vert[4];
    set_rect_verts(vert, bounds.x, bounds.y, bounds.w, bounds.h, z, cooz);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vert, 4);
}

void zMainLanguageSelectionINI(xIniFile* ini)
{
    const char* _buf;
    S32 index = 0;
    _buf = xIniGetString(ini, "LanguageSetting", "", index);
    while (index > 0) {
        gCountryCodes[gCountryCodeCount][0] = _buf[0];
        gCountryCodes[gCountryCodeCount][1] = _buf[1];
        gCountryCodes[gCountryCodeCount][2] = '\0';
        gCountryCodeCount++;
        _buf = xIniGetString(ini, "LanguageSetting", "", index);
    }
}

void zMainLanguageSelection()
{
    F32 flagXRES = FB_XRES;
    F32 flagWidth = 0.226f * flagXRES;
#if IN_JUL19
    F32 flagSpacingX = 0.016f * flagXRES;
    F32 flagHeight = 0.6f * flagWidth;
    F32 flagStartX = 0.5f * (FB_XRES - gCountryCodeCount * (flagWidth + flagSpacingX));
    F32 flagStartY = (FB_YRES - flagHeight) / 2.0f;
#else
    F32 flagSpacingX = 0.05f * flagXRES;
    F32 flagSpacingY = 0.05f * FB_YRES;
    F32 flagHeight = 0.6f * flagWidth;
    F32 flagStartX = 0.5f * (FB_XRES - 2.0f * (flagWidth + flagSpacingX));
    F32 flagStartY = FB_YRES / 2.0f - (flagHeight + flagSpacingY);
#endif
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool pressedXAfterRemove = true;
    bool ignoreNextRelease = false;
#endif
    if (gCountryCodeCount == 0)
        return;
    if (gCountryCodeCount == 1) {
        xSTSetLocalizationCode(gCountryCodes[0]);
        return;
    }

    xMemPushBase();
    zSceneLoadPackFile(IDTAG('M','N','L','S'), XST_OPTS_HIP, false);

    iSndInitSceneLoaded();
    xSndMgrSceneInit();

    RwTexture* textures[gMaxCountryCodes][2];
#if IN_JUL19
    xSndGroupHandle soundGroups[gMaxCountryCodes];
#endif
    S32 highlighted = 0;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    const char* defaultRegion = apszRegionCode[xSTGetLocalizationEnum()];
#else
    const char* defaultRegion = xRegionCode(xSTGetLocalizationEnum());
#endif
    for (S32 i = 0; i < gCountryCodeCount; i++) {
        U32 countryHash = xStrHash(gCountryCodes[i]);
        textures[i][0] = (RwTexture*)xSTFindAsset(countryHash);
        textures[i][1] = (RwTexture*)xSTFindAsset(xStrHashCat(countryHash, "_active"));
#if IN_JUL19
        soundGroups[i] = xSndMgrGetSoundGroup(xStrHashCat(countryHash, "_SG"));
#endif
        if (stricmp(defaultRegion, gCountryCodes[i]) == 0)
            highlighted = i;
    }
    RwTexture* texture;
    RwRaster* background = NULL;
    texture = (RwTexture*)xSTFindAsset(xStrHash("background"));
    if (texture)
        background = RwTextureGetRaster(texture);

    RwRaster* noController = NULL;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    texture = (RwTexture*)xSTFindAsset(xStrHash("nocontroller"));
#else
    if (xSTGetLocalizationEnum() == eRegionFR) {
        texture = (RwTexture*)xSTFindAsset(xStrHash("nocontroller_FRNL"));
    } else {
        texture = (RwTexture*)xSTFindAsset(xStrHash("nocontroller"));
    }
#endif
    if (texture) {
        noController = RwTextureGetRaster(texture);
    }

    iTime prevTime = iTimeGet();
    F32 dt = 0.0f;
    F32 flashTimer = -0.258f;
    xPadUpdate(0, dt);

    RwCamera* cam = iCameraCreate(FB_XRES, FB_YRES);
    RwRGBA bg = { 0, 0, 0, 0 };
#if IN_JUL19
    iSndHandle hSound = xSndMgrPlay(soundGroups[highlighted], xSnd_LOOP, NULL);
#endif
    do {
        RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ | rwCAMERACLEARSTENCIL);
        RwCameraBeginUpdateWrapper(cam);

        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, background);
        basic_rect<F32> bounds;
        bounds.x = 0.0f;
        bounds.y = 0.0f;
        bounds.w = FB_XRES;
        bounds.h = FB_YRES;
        render_rect(bounds);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (gTrcPad[0].state != TRC_PadInserted) {
            xTRCPad(gTrcPad[0].id, TRC_PadMissing);
            flashTimer -= dt;
            if (flashTimer < -0.258f) {
                flashTimer = 0.86f;
            }
            if (flashTimer > 0.0f) {
                basic_rect<F32> bounds;
                bounds.x = (flagXRES - 128.0f) / 2.0f;
                bounds.y = 0.05f * flagXRES;
                bounds.w = 128.0f;
                bounds.h = 128.0f;
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, noController);
                render_rect(bounds);
            }
        } else {
            flashTimer = -0.258f;
#if IN_JUL19
            if ((globals.pad0->pressed & k_XPAD_LEFT) || (globals.pad0->pressed & k_XPAD_RIGHT)) {
                xSndMgrStop(hSound);
                if (globals.pad0->pressed & k_XPAD_LEFT) {
                    highlighted = (highlighted + gCountryCodeCount - 1) % gCountryCodeCount;
                } else {
                    highlighted = (highlighted + 1) % gCountryCodeCount;
                }
                if (soundGroups[highlighted]) {
                    hSound = xSndMgrPlay(soundGroups[highlighted], xSnd_LOOP, NULL);
                }
            }
#else
            if (globals.pad0->pressed & (k_XPAD_LEFT | k_XPAD_RIGHT)) {
                if ((highlighted ^ 1) < gCountryCodeCount)
                    highlighted ^= 1;
            } else if (globals.pad0->pressed & (k_XPAD_UP | k_XPAD_DOWN)) {
                if ((highlighted ^ 2) < gCountryCodeCount)
                    highlighted ^= 2;
            }
#endif
        }
#else
        if (gTrcPad[0].state == TRC_PadInserted && !pressedXAfterRemove && (globals.pad0->pressed & k_XPAD_A)) {
            pressedXAfterRemove = true;
            ignoreNextRelease = true;
            globals.pad0->released = 0;
            globals.pad0->pressed = 0;
        }

        if (gTrcPad[0].state == TRC_PadInserted && pressedXAfterRemove) {
            if (globals.pad0->pressed & (k_XPAD_LEFT | k_XPAD_RIGHT)) {
                if ((highlighted ^ 1) < gCountryCodeCount)
                    highlighted ^= 1;
            }
            else if (globals.pad0->pressed & (k_XPAD_UP | k_XPAD_DOWN)) {
                if ((highlighted ^ 2) < gCountryCodeCount)
                    highlighted ^= 2;
            }
        }
#endif

        for (S32 i = 0; i < gCountryCodeCount; i++) {
            RwRaster* raster = RwTextureGetRaster(textures[i][i == highlighted]);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

            basic_rect<F32> bounds;
#if IN_JUL19
            bounds.x = flagStartX + i * (flagSpacingX + flagWidth);
            bounds.y = flagStartY;
#else
            bounds.x = flagStartX + (i % 2) * (flagSpacingX + flagWidth);
            bounds.y = flagStartY + (i / 2) * (flagSpacingY + flagHeight);
#endif
            bounds.w = flagWidth;
            bounds.h = flagHeight;
            render_rect(bounds);
        }
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (gTrcPad[0].state != TRC_PadInserted || !pressedXAfterRemove) {
            if (pressedXAfterRemove) {
                pressedXAfterRemove = false;
            }
            if (gTrcPad[0].state != TRC_PadInserted) {
                xTRCPad(gTrcPad[0].id, TRC_PadMissing);
            }

            F32 size = 0.9f * FB_YRES;
            basic_rect<F32> bounds;
            bounds.x = (FB_XRES - size) / 2.0f;
            bounds.y = (FB_YRES - size) / 2.0f;
            bounds.w = size;
            bounds.h = size;

            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, noController);
            render_rect(bounds);
        }
#endif
        RwIm3DEnd();
        RwCameraEndUpdate(cam);
        RwCameraShowRaster(cam, NULL, 1);
        xSndMgrUpdate();
        iTime time = iTimeGet();
        dt = iTimeDiffSec(prevTime, time);
        prevTime = time;
        xPadUpdate(0, dt);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        if (globals.pad0->released && ignoreNextRelease) {
            ignoreNextRelease = false;
            globals.pad0->released = 0;
        }
#endif
    } while (!(globals.pad0->released & k_XPAD_START) && !(globals.pad0->released & k_XPAD_A));
#if IN_JUL19
    xSndMgrStop(hSound);
#endif
    xSndMgrUpdate();
    xSTSetLocalizationCode(gCountryCodes[highlighted]);
    xSTUnLoadSceneMany(IDTAG('M','N','L','S'), 1);
    xSndMgrSceneExit();
    xMemPopBase(0);
}

} // namespace

void main(S32 argc, char** argv)
{
    U32 options;

    zMainInitGlobals();
#if !IN_JUL19
    zCheatInit();
#endif

    globals.firstStartPressed = true;
#if PS2
    globals.profile = 3;
#endif
    ZPLAYER = NULL;

    options = 0;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    options = 4;
#endif
#if PS2
    options |= 2;

    for (S32 i = 1; i < argc; i++) {
        if (stricmp(argv[i], "-hostio") == 0)
            options |= 1;
        else if (stricmp(argv[i], "-cdrom") == 0)
            options &= ~1;
        else if (stricmp(argv[i], "-rebootiop") == 0)
            options |= 2;
        else if (stricmp(argv[i], "-norebootiop") == 0)
            options &= ~2;
        else if (stricmp(argv[i], "-exceptions") == 0)
            options |= 4;
        else if (stricmp(argv[i], "-noexceptions") == 0)
            options &= ~4;
    }
#endif

    const char* ini = "IN.INI";
    for (S32 i = 1; i < argc; i++) {
        if (xMemicmp(argv[i], "-launcher=", 10) == 0) {
            globals.fromLauncher = true;
            strcpy(globals.fromLauncherUser, argv[i] + 10);
            printf("Launcher detected; user=%s\n", argv[i] + 10);
        } else if (xMemicmp(argv[i], "-ini=", 5) == 0)
            ini = argv[i] + 5;
    }

    xrand_RandomInit();

#if PS2
    iSystemDemoDiskInit(options, argc, argv);
    if (IsPS2Demo())
        options &= ~4;
#endif

    iSystemInit(options);

    zMainOutputMgrSetup();

    iFMVSystemInit();

    xMemRegisterBaseNotifyFunc(zMainMemLvlChkCB);

    var_init();

    xTRCInit();

    zMainReadINI(ini);

    iSystemInitGraphics();

    xUtilStartup();

    xSerialStartup(128, g_xser_sizeinfo);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    globals.pad1 = NULL;

    if (IsPS2Demo()) {
        globals.option_vibration = 0;
    }
#endif

    zDispatcher_Startup();

    zAssetStartup();

    globals.pad0 = xPadEnable(globals.currentActivePad);
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    globals.pad1 = NULL;
#if IN_JUL19
    gDebugPad = NULL;
#endif

    if (IsPS2Demo())
        globals.option_vibration = 0;

    xPadRumbleEnable(globals.currentActivePad, globals.option_vibration);
#endif

    zMainLanguageSelection();

    zMainLoadFontHIP();
    xfont::init();
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    iTime startFirstScreen = iTimeGet();

    zMainFirstScreen(1);

    xPadRumbleEnable(globals.currentActivePad, globals.option_vibration);
#endif
#if !IN_JUL19 && !IN_AUG05
    xSubTitlesInit();
    xSubTitlesSetSize(xScrFxLetterBoxGetSizeInScreenPercent());
#endif

    xScrFxInit();
    xFXHighDynamicRangeInit();

    zExplosion::startup();

    zSplashStartup();
    xProjectedTextureStartup();
#if PS2
    zWaterStartup();
#endif

    xRenderBufferInit();

    iEnvStartup();

    zCameraTweakGlobal_Init();

    if (!IsPS2Demo())
        xSGStartup();

    xDebugTimestampScreen();

    zHud::hud_system::instance().startup();

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    zMainFirstScreen(1);
#endif

    if (!IsPS2Demo() && sShowMenuOnBoot) {
#if IN_RETAIL && !IN_SEP16
        xPadUpdate(globals.currentActivePad, SECS_PER_VBLANK);
#endif
        zMainMemCardSpaceQuery();
    }

    zShrapnel_GameInit();
    zCineFXStartup();

    zNPCMgr_Startup();
    zNPCCombatInit();
    zCombatSystemInit();

    xModelInitOnce();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    while (iTimeDiffSec(startFirstScreen, iTimeGet()) < 5.0f) {}
#endif

#if PS2
    if (IsPS2Demo() && (xglobals->PS2demo->play_mode == 1 || xglobals->PS2demo->play_mode == 3)) {
#else
    if (IsPS2Demo() && (xglobals->PS2demo->play_mode == 1 || xglobals->PS2demo->play_mode == 2)) {
#endif
        xCamScreen local_screen;
        globals.screen = &local_screen;
        globals.screen->create(FB_XRES, FB_YRES);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zFMVPlay(zFMVFileGetName(eFMVFile_AttractMode), -1, 0.1f);
#else
        zFMVPlay(zFMVFileGetName(eFMVFile_AttractMode), -1, 0.1f, 0, true, false, true);
#endif

        globals.screen->destroy();

        if (!globals.pad0->on) {
            xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_ATTRACT_COMPLETE;
            goto shutdown;
        }
    }

    zUIIncrediblesStartup();

    zMainLoop();

shutdown:
    zHud::hud_system::instance().shutdown();

    zNPCMgr_Shutdown();
    xBehaveMgr_Shutdown();

    zCineFXShutdown();

    zCineFXShutdown();

    xProjectedTextureShutdown();

    zAssetShutdown();

    zDispatcher_Shutdown();

    if (!IsPS2Demo())
        xSGShutdown();

    xSerialShutdown();
    xUtilShutdown();

    iSystemExit();

#if PS2
    if (IsPS2Demo())
        iSystemDemoDiskExit();
#endif
}

static void zMainOutputMgrSetup()
{
    xOutInfo(__FILE__, "xOutputMgr set up in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());
}

static void zMainInitGlobals()
{
    memset(&globals, 0, sizeof(globals));
    globals.sceneFirst = 1;

    xOutInfo(__FILE__, "globals inited in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());
}

static void zMainParseINIGlobals(xIniFile* ini)
{
    globals.player.g.AnalogMin = xIniGetInt(ini, "g.AnalogMin", 32);
    globals.player.g.AnalogMax = xIniGetInt(ini, "g.AnalogMax", 110);

    xScrFxLetterBoxSetSize(xIniGetFloat(ini, "ScrFxLetterBoxSize", 0.0f));
    xScrFxLetterBoxSetAlpha(xIniGetInt(ini, "ScrFxLetterBoxAlpha", 255));

    globals.player.g.TakeDamage = xIniGetInt(ini, "g.TakeDamage", 1);

    globals.player.g.DamageInvincibility = xIniGetFloat(ini, "g.DamageInvincibility", 5.0f);
    globals.player.g.Gravity = xIniGetFloat(ini, "g.Gravity", 30.0f);

    globals.noMovies = xIniGetInt(ini, "NoMovies", 0);

#if PS2
    displayPadDebugInfo = xIniGetInt(ini, "displayPadDebugInfo", 0);
#endif

    globals.option_vibration = xIniGetInt(ini, "option_vibration", 1);
    globals.option_subtitles = xIniGetInt(ini, "option_subtitles", 0);

#if PS2
    if (IsPS2Demo()) {
        S32 timeout = xIniGetInt(ini, "DemoGameplayTimeout", 0);
        if (timeout)
            globals.PS2demo->gameplay_timeout = timeout;
    }
#endif

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    SCENE_ID_MNU_INGAME = IDTAG(xIniGetString(ini, "MNUI", "MNUI")[0], xIniGetString(ini, "MNUI", "MNUI")[1],
                                xIniGetString(ini, "MNUI", "MNUI")[2], xIniGetString(ini, "MNUI", "MNUI")[3]);
#else
    GCN_DEMO_PARAM = xIniGetInt(ini, "GCNDemo", 0);

    if (GCN_DEMO_PARAM)
        SCENE_ID_MNU_INGAME = IDTAG(xIniGetString(ini, "MNUD", "MNUD")[0],
                                    xIniGetString(ini, "MNUD", "MNUD")[1], xIniGetString(ini, "MNUD", "MNUD")[2], xIniGetString(ini, "MNUD", "MNUD")[3]);
    else
        SCENE_ID_MNU_INGAME = IDTAG(xIniGetString(ini, "MNUI", "MNUI")[0],
                                    xIniGetString(ini, "MNUI", "MNUI")[1], xIniGetString(ini, "MNUI", "MNUI")[2], xIniGetString(ini, "MNUI", "MNUI")[3]);
#endif
    const char* SCENE_ID_MNU_START_TEXT = xIniGetString(ini, "MNUS", "MNUS");
    SCENE_ID_MNU_START = IDTAG(SCENE_ID_MNU_START_TEXT[0], SCENE_ID_MNU_START_TEXT[1],
                               SCENE_ID_MNU_START_TEXT[2], SCENE_ID_MNU_START_TEXT[3]);

    const char* videosys = "";
#if PS2
    if (IsPS2Demo()) {
        if (xglobals->PS2demo->vmode == 2)
            videosys = "PAL";
        else
            videosys = "NTSC";
    } else
#endif
        videosys = xIniGetString(ini, "VideoSystem", "");

    if (strcmp(videosys, "PAL") == 0) {
        zMainSetPAL();
        iSystemGetWidthHeight(FB_XRES, FB_YRES, true);
#if PS2
        FB_DEPTH = 32;
#else
        FB_DEPTH = 24;
#endif
        VBLANKS_PER_SEC = 50.0f;
    } else {
        if (strcmp(videosys, "NTSC") != 0) {
        }
        zMainSetNTSC();
        iSystemGetWidthHeight(FB_XRES, FB_YRES, false);
#if PS2
        FB_DEPTH = 32;
#else
        FB_DEPTH = 24;
#endif
        VBLANKS_PER_SEC = 60.0f;
    }

    char DEFAULT_REGION_NTSC[3] = "US";
    char DEFAULT_REGION_PAL[3] = "UK";
    const char* defaultregion = xIniGetString(ini, "DefaultRegion", "");
    if (xRegionCodeIsValid(defaultregion) == false) {
        if (strcmp(videosys, "PAL") == 0)
            defaultregion = DEFAULT_REGION_PAL;
        else
            defaultregion = DEFAULT_REGION_NTSC;
    }

    xSTSetLocalizationCode(defaultregion);

#if !IN_JUL19 && !IN_AUG05
    xtextbox::set_japanese_word_breaking(xSTGetLocalizationEnum() == eRegionJP);
#endif

#if !IN_JUL19
#if !IN_RETAIL
    if (xSTGetLocalizationEnum() == eRegionKR || xSTGetLocalizationEnum() == eRegionNL || xSTGetLocalizationEnum() == eRegionJP) {
#else
    if (xSTGetLocalizationEnum() == eRegionKR || xSTGetLocalizationEnum() == eRegionJP) {
#endif
        globals.option_subtitles = 1;
    }
#endif
    SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;

    const char* iniString = "";
    S32 idx = 0;

    iniString = xIniGetString(ini, "ScenePlayerMapping", "", idx);
    while (idx > 0) {
        S32 playerCount;

        while (isspace(*iniString))
            iniString++;
        U32 sceneTag = IDTAG(toupper(iniString[0]), toupper(iniString[1]), toupper(iniString[2]), toupper(iniString[3]));
        iniString += 4;

        playerCount = 0;
        while (playerCount < 4 && *iniString) {
            while (isspace(*iniString)) {
                iniString++;
            }
            U32 playerTag = IDTAG(toupper(iniString[0]), toupper(iniString[1]), toupper(iniString[2]), toupper(iniString[3]));
            zConfig_setScenePlayer_MapEntry(sceneTag, playerTag);
            playerCount++;
            iniString += 4;
        }
        iniString = xIniGetString(ini, "ScenePlayerMapping", "", idx);
    }

    ztalkbox::load_settings(*ini);

    sShowMenuOnBoot = xIniGetInt(ini, "ShowMenuOnBoot", 1);

    globals.asyncLoadingScreen = xIniGetInt(ini, "AsyncLoadingScreen", 1);
    globals.asyncLoadingFlags = xIniGetInt(ini, "AsyncLoadingFlags", 0);

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    globals.bAllowMasterCheats = xIniGetInt(ini, "AllowMasterCheats", 1) != 0;
#else
    globals.skipAsserts = xIniGetInt(ini, "SkipAsserts", 0) != 0;
    if (globals.fromLauncher)
        globals.skipAsserts = false;
#endif
    globals.demoType = (zGlobalDemoType)xIniGetInt(ini, "DemoType", 0);
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    globals.bAllowMasterCheats = xIniGetInt(ini, "AllowMasterCheats", 0) != 0;
#endif
    globals.FlashWIP = xIniGetInt(ini, "FlashWIP", 0) != 0;

    ShortbreadCookieJar = xIniGetFloat(ini, "ShortbreadCookieJar", 0.0f);

    globals.player.g.AttractModeDuringGameplay = xIniGetInt(ini, "g.AttractModeDuringGameplay", 0);
}

static void zMainMemLvlChkCB()
{
    zSceneMemLvlChkCB();
}

static void zMainLoop()
{
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zMainShowProgressBar(10);
#endif

#if !IN_JUL19
    zVarInit(zVarEntryTable);
#endif

    xMemPushBase();
    zSceneLoadPackFile(IDTAG('B','O','O','T'), XST_OPTS_HIP, false);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zMainShowProgressBar(20);
#endif

    zSceneLoadPackFile(IDTAG('P','L','A','T'), XST_OPTS_HIP, true);

    if (IsPS2Demo())
        zSceneLoadPackFile("DEMO", XST_OPTS_HIP, true);

    xShadowSimple_Init();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zMainShowProgressBar(30);
#endif

    xMemPushBase();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zMainShowProgressBar(40);
#endif

    zSceneLoadPackFile(SCENE_ID_MNU_INGAME, XST_OPTS_HIP, false);

    xMemPushBase();

    xTRCInitMessages();

    static U32 menuModeID = SCENE_ID_MNU_START;

    static U32 gameSceneID = IDTAG(globals.sceneStart[0], globals.sceneStart[1],
                                   globals.sceneStart[2], globals.sceneStart[3]);

    U32 newGameSceneID = gameSceneID;

    xMemPushBase();

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    zMainShowProgressBar(50);
#endif

#if PS2
    U32 iconDataSize = 0;
    void* iconData = xSTFindAsset(xStrHash("IncredibleIcon"), &iconDataSize);
    if (iconData)
        iSGIconInit(iconData, iconDataSize);
#endif

    for (bool stop = false; !stop;) {
        xSerialWipeMainBuffer();

        if (sShowMenuOnBoot) {
#if IN_JUL19 || IN_AUG05 || IN_AUG10
            zMenuInit(menuModeID);
#else
            extern S32 sFirstBoot;

            bool showLoadingScreen = !sFirstBoot && globals.asyncLoadingScreen;
            if (showLoadingScreen) {
                gzAsyncSceneID = menuModeID;
                loadSceneID = menuModeID;
                zLoadingScreen screen;
                globals.InitializingLoadingScreen = true;
                zAsync::Init(&screen);
                zAsync::Allocate();
                globals.InitializingLoadingScreen = false;

                iAsyncStart(zAsync::RenderThread);
            }
            zMainShowProgressBar(60);

            zMenuInitLoad(menuModeID);

            zMainShowProgressBar(80);

            if (showLoadingScreen) {
                iAsyncTerminate();

                zAsync::Free();
            }

            zMainShowProgressBar(90);

            zMenuInitSetMode(menuModeID);
#endif
            zMenuSetup();

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            newGameSceneID = zMenuLoop();
#else
            S32 force_draw_black = FALSE;
            zMainShowProgressBar(100);

            newGameSceneID = zMenuLoop(force_draw_black);
#endif
            zMenuExit();
        } else {
            sShowMenuOnBoot = TRUE;

            globals.firstStartPressed = true;

            zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(0);
        }

        if (newGameSceneID == 0) {
            zVarNewGame();
            iTimeSetGame(0.0f);

            gameSceneID = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                                globals.sceneStart[3]);
        } else {
            gameSceneID = newGameSceneID;

            iTimeSetGame(0.0f);
        }

        if (IsPS2Demo() && xglobals->PS2demo->quit)
            break;

        zGameInit(gameSceneID);
#if !IN_JUL19
        iTRC_CHECK();
#endif
        zGameSetup();

        iProfileClear(gameSceneID);
#if IN_JUL19
        zUICustomStatBox::collect_data();
#endif

        zGameLoop();
        zGameExit();

        if (IsPS2Demo() && xglobals->PS2demo->quit)
            break;
    }

    xMemPopBase(-1);

    return;
}

static void zMainReadINI(const char* iniName)
{
    const char* str;
    void* buf;
    U32 size;

    buf = iFileLoad(iniName, NULL, &size);
    if (buf) {
        xIniFile* ini = xIniParse((char*)buf, size);
        zUIIncrediblesInitINI(ini);

        if ((str = xIniGetString(ini, "PATH", NULL)))
            iFileSetPath(str);
        if ((str = xIniGetString(ini, "BOOT", NULL))) {
            if (xStricmp(str, "soak") == 0) {
                gSoak = TRUE;
                strcpy(globals.sceneStart, allsoaklevels[0]);
                soaklevels = allsoaklevels;
            } else {
                U32 num_levels = xStrTokCount(str, " ,", NULL);

                soaklevels = (char**)RwMalloc((num_levels + 1) * sizeof(char*), rwMEMHINTDUR_NADURATION);

                char* tok = strtok((char*)str, " ,");
                S32 level_count = 0;
                while (tok) {
                    if (strlen(tok) == 4) {
                        soaklevels[level_count] = (char*)RwMalloc(strlen(tok) + 1, rwMEMHINTDUR_NADURATION);
                        strcpy(soaklevels[level_count], tok);
                        level_count++;
                    }
                    tok = strtok(NULL, " ,");
                }

                soaklevels[num_levels] = NULL;
                strupr(soaklevels[0]);

                strcpy(globals.sceneStart, soaklevels[0]);
                if (level_count != 1)
                    gSoak = TRUE;
            }
        }

        strncpy(globals.profFunc[0], xIniGetString(ini, "ProfFuncTriangle", ""), sizeof(globals.profFunc[0])); globals.profFunc[0][sizeof(globals.profFunc[0]) - 1] = '\0';
        strncpy(globals.profFunc[1], xIniGetString(ini, "ProfFuncSquare", ""), sizeof(globals.profFunc[1])); globals.profFunc[1][sizeof(globals.profFunc[1]) - 1] = '\0';
        strncpy(globals.profFunc[2], xIniGetString(ini, "ProfFuncLeft", ""), sizeof(globals.profFunc[2])); globals.profFunc[2][sizeof(globals.profFunc[2]) - 1] = '\0';
        strncpy(globals.profFunc[3], xIniGetString(ini, "ProfFuncRight", ""), sizeof(globals.profFunc[3])); globals.profFunc[3][sizeof(globals.profFunc[3]) - 1] = '\0';
        strncpy(globals.profFunc[4], xIniGetString(ini, "ProfFuncUp", ""), sizeof(globals.profFunc[4])); globals.profFunc[4][sizeof(globals.profFunc[4]) - 1] = '\0';
        strncpy(globals.profFunc[5], xIniGetString(ini, "ProfFuncDown", ""), sizeof(globals.profFunc[5])); globals.profFunc[5][sizeof(globals.profFunc[5]) - 1] = '\0';

        globals.NoMusic = xIniGetInt(ini, "NoMusic", 0) != 0;
        globals.ForceMono = xIniGetInt(ini, "ForceMono", 0) != 0;
        if (globals.ForceMono)
            xSndSetMode(xSndMode_Mono);
        globals.NoCutscenes = xIniGetInt(ini, "NoCutscenes", 0) != 0;
        globals.NoPadCheck = xIniGetInt(ini, "NoPadCheck", 0) != 0;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        enableSuperSoaker = xIniGetInt(ini, "SuperSoaker", 0);
#endif

        const char* watermark = xIniGetString(ini, "Watermark", NULL);
        if (watermark)
            strcpy(globals.watermark, watermark);
        globals.watermarkAlpha = xIniGetInt(ini, "WatermarkAlpha", 48);
        globals.watermarkSize = xIniGetFloat(ini, "WatermarkSize", 40.0f);

        zMainParseINIGlobals(ini);

        zDispatcherParseINI(ini);

        zMainLanguageSelectionINI(ini);

        zCombo_ParseINI(ini);

        xIniDestroy(ini);
    }

    xOutInfo(__FILE__, "ini file parsed in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());

    RwFree(buf);
}

void zMainFirstScreen(S32 mode)
{
    RwCamera* cam = iCameraCreate(FB_XRES, FB_YRES);
    RwRGBA bg = { 0, 0, 0, 0 };

    for (S32 i = 0; i < 3; i++) {
        RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
        RwCameraBeginUpdateWrapper(cam);

        if (mode) {
            const char* str = NULL;
            if (globals.demoType)
                str = xTextFindString("LEGAL TEXT DEMO");
            if (!str)
                str = xTextFindString("LEGAL TEXT");

            xColor yellow = { 0xFF, 0xE6, 0x00, 0xC8 };
            xtextbox tb = xtextbox::create(xfont::create(1, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f, yellow));

            tb.set_text(str);
            tb.bounds = screen_bounds;
            tb.bounds.contract(0.1f);
            tb.bounds.h = tb.yextent();
            tb.bounds.y = 0.5f - 0.5f * tb.bounds.h;
            tb.render();
        }

        RwCameraEndUpdate(cam);
        RwCameraShowRaster(cam, NULL, 1);
    }

    RwCameraShowRaster(cam, NULL, 1);

    iTime startTime = iTimeGet();
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    while (iTimeDiffSec(startTime, iTimeGet()) < 5.0f) {
        iTRC_CHECK();
    }
#else
    F32 diffTime;
    do {
        iTRC_CHECK();
        diffTime = iTimeDiffSec(startTime, iTimeGet());
    } while (diffTime < 5.0f || diffTime > 200.0f);
#endif

    iCameraDestroy(cam);
}

void zMainMemCardSpaceQuery()
{
    S32 bytesNeeded, availOnDisk, neededFiles, do_chk, fullCard;
    bool formatInProgress, formatFailed;
    eStartupErrors startupError;
    S32 activeCard;
    char* workArea;
    S32 resultCode;
    S32 i;
    S32 formatStartBytes;
    if (globals.demoType == zDT_NONE) {
        bytesNeeded = 0;
        availOnDisk = 0;
        neededFiles = 0;
        do_chk = TRUE;
        fullCard = TRUE;
        formatInProgress = false;
        formatFailed = false;
        startupError = eNoError;
#if GAMECUBE
        activeCard = -1;
        formatStartBytes = 0;
        workArea = (char*)RwMalloc(CARD_WORKAREA_SIZE, rwMEMHINTDUR_NADURATION);
#endif

        while (true) {
#if IN_JUL19
            bytesNeeded = 0;
            availOnDisk = 0;
            neededFiles = 0;
#endif
            iTRC_CHECK();

            if (do_chk) {
                fullCard = zMenuCardCheckStartup(&bytesNeeded, &availOnDisk, &neededFiles);
            }

#if GAMECUBE
            if (bytesNeeded == -1 && availOnDisk == -1 && neededFiles == -1) {
                startupError = eNoFormat;
                activeCard = zMenuGetBadCard() - 1;
            }
            if (bytesNeeded == -5 && availOnDisk == -5 && neededFiles == -5) {
                startupError = eDamagedCard;
                activeCard = zMenuGetBadCard() - 1;
            }
            if (bytesNeeded == -2 && availOnDisk == -2 && neededFiles == -2) {
                startupError = eWrongDevice;
                activeCard = zMenuGetBadCard() - 1;
            }
            if (bytesNeeded == -3 && availOnDisk == -3 && neededFiles == -3) {
                startupError = eNoCards;
                activeCard = -1;
            }
            if (bytesNeeded == -4 && availOnDisk == -4 && neededFiles == -4) {
                startupError = eCorruptFile;
                activeCard = zMenuGetBadCard() - 1;
            }
#if !IN_JUL19
            if (bytesNeeded == -6 && availOnDisk == -6 && neededFiles == -6) {
                startupError = eMaxSaveFiles;
                activeCard = zMenuGetBadCard() - 1;
            }
#endif

            if (activeCard >= 0 && formatInProgress) {
                resultCode = CARDGetResultCode(activeCard);
#if !IN_RETAIL
                char progressBar[16];
                memset(progressBar, 0, sizeof(progressBar));
                strcpy(progressBar, "oooooooo");
                F32 progress = (CARDGetXferredBytes(activeCard) - formatStartBytes) / 40960.0f;
                S32 pos = progress * strlen(progressBar);
                progressBar[pos] = 'O';
                char text[256];
                sprintf(text, "{i:text_mem_card_formatting}{n}[%s]", progressBar);
                zMainMemCardRenderText(text, true);
#else
                zMainMemCardRenderText("{i:text_mem_card_formatting}", true);
#endif
                switch (resultCode) {
                case CARD_RESULT_READY:
                    CARDUnmount(activeCard);
                    do_chk = TRUE;
                    formatInProgress = false;
                    formatFailed = false;
                    startupError = eNoError;
                    activeCard = -1;
                    continue;
                case CARD_RESULT_BUSY:
                    break;
                case CARD_RESULT_NOCARD:
                    CARDUnmount(activeCard);
                    formatInProgress = false;
                    formatFailed = true;
                    activeCard = -1;
                    zMainMemCardRenderText("{i:text_mem_card_format_failed_yanked}", true);
                    break;
                default:
                    CARDUnmount(activeCard);
                    formatInProgress = false;
                    formatFailed = true;
                    activeCard = -1;
                    zMainMemCardRenderText("{i:text_mem_card_format_failed}", true);
                    break;
                }
            }
#endif

            if (!fullCard && startupError == eNoError) {
                break;
            }

            do_chk = FALSE;

            if (!formatInProgress && !formatFailed && startupError == eNoError) {
                zSceneCardCheckStartup_set(bytesNeeded, availOnDisk, neededFiles);
                zMainMemCardQueryPost(bytesNeeded, availOnDisk, neededFiles, TRUE);
            }
            else if (!formatInProgress) {
                switch (startupError) {
                case eNoFormat:
                    if (!formatFailed) {
                        zMainMemCardRenderText("{i:text_mem_card_no_format}", true);
                    }
                    break;
                case eDamagedCard:
                    zMainMemCardRenderText("{i:text_mem_card_damaged_card}", true);
                    break;
                case eWrongDevice:
                    zMainMemCardRenderText("{i:text_mem_card_wrong_device}", true);
                    break;
                case eNoCards:
                    zMainMemCardRenderText("{i:text_mem_card_no_card}", true);
                    break;
                case eCorruptFile:
                    zMainMemCardRenderText("{i:text_mem_card_corrupt_file}", true);
                    break;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
                case eNoController:
                    zMainMemCardRenderText("{i:text_no_controller}", true);
                    break;
#else
                case eMaxSaveFiles:
                    zMainMemCardRenderText("{i:text_mem_card_no_space_overwrite}", true);
                    break;
                case eNoController:
                    if (zMainIsNTSC()) {
                        zMainMemCardRenderText("{i:text_no_controller}", true);
                    } else {
                        zMainMemCardRenderText("{i:text_no_controller_pal}", true);
                    }
                    break;
#endif
                }
            }

            xPadUpdate(globals.currentActivePad, SECS_PER_VBLANK);

#if PS2
            if (globals.pad0->pressed & k_XPAD_C) {
#else
            if (globals.pad0->pressed & k_XPAD_D) {
#endif
                do_chk = TRUE;
                startupError = eNoError;
                formatInProgress = false;
                formatFailed = false;
                activeCard = -1;
                zMainMemCardRenderText("{i:text_retry}", true);
                continue;
            }

            if (globals.pad0->pressed & k_XPAD_A) {
                if (startupError != eNoController)
                    break;
                do_chk = TRUE;
                startupError = eNoError;
                continue;
            }

#if GAMECUBE
            if (globals.pad0->pressed & k_XPAD_B) {
                switch (startupError) {
                case eNoFormat:
#if IN_JUL19
                    if (!formatInProgress) {
                        if (activeCard >= 0) {
                            CARDMount(activeCard, workArea, NULL);
                            CARDCheck(activeCard);
                            CARDFormatAsync(activeCard, NULL);
                            formatStartBytes = CARDGetXferredBytes(activeCard);
                            formatInProgress = true;
                        }
                    } else if (formatFailed) {
                        do_chk = TRUE;
                        startupError = eNoError;
                        formatInProgress = false;
                        formatFailed = false;
                        activeCard = -1;
                    }
#else
                    if (!formatInProgress && !formatFailed && activeCard >= 0) {
                        while (CARDProbeEx(activeCard, NULL, NULL) == CARD_RESULT_BUSY) {
                        }
                        CARDMount(activeCard, workArea, NULL);
                        CARDCheck(activeCard);
                        CARDFormatAsync(activeCard, NULL);
                        formatStartBytes = CARDGetXferredBytes(activeCard);
                        formatInProgress = true;
                    }
#endif
                    break;
                case eDamagedCard:
                case eWrongDevice:
                case eNoCards:
                    break;
                case eCorruptFile:
#if !IN_JUL19
                    while (CARDProbeEx(activeCard, NULL, NULL) == CARD_RESULT_BUSY) {
                    }
#endif
                    CARDMount(activeCard, workArea, NULL);
#if IN_JUL19
                    CARDCheck(activeCard);
                    {
#else
                    if (CARDCheck(activeCard) == CARD_RESULT_READY) {
#endif
                        char fileNames[3][64];
                        S32 numFiles = zMenuGetCorruptFile(fileNames);
                        for (i = 0; i < numFiles; i++) {
                            zMainMemCardRenderText("{i:text_mem_card_deleting_file}", true);
#if IN_JUL19
                            resultCode = CARDDeleteAsync(activeCard, fileNames[i], NULL);
                            if (resultCode != CARD_RESULT_READY) {
#else
                            if (CARDDeleteAsync(activeCard, fileNames[i], NULL) != CARD_RESULT_READY) {
#endif
                                zMainMemCardRenderText("{i:text_mem_card_delete_failed}", true);
                            }
#if !IN_JUL19
                            resultCode = CARDGetResultCode(activeCard);
#endif
                            while (resultCode == CARD_RESULT_BUSY) {
                                resultCode = CARDGetResultCode(activeCard);
                                zMainMemCardRenderText("{i:text_mem_card_deleting_file}", true);
                            }
                            if (resultCode != CARD_RESULT_READY) {
                                zMainMemCardRenderText("{i:text_mem_card_delete_failed}", true);
                            }
                        }
                    }
                    CARDUnmount(activeCard);
                    do_chk = TRUE;
                    startupError = eNoError;
                    formatInProgress = false;
                    formatFailed = false;
                    activeCard = -1;
                    break;
#if !IN_JUL19
                case eMaxSaveFiles:
                case eNoController:
#endif
                default:
                    if (startupError != eWrongDevice && !fullCard && workArea) {
                        RwFree(workArea);
                        workArea = NULL;
                    }
                    OSResetSystem(OS_RESET_HOTRESET, 0, TRUE);
                    break;
                }
            }
#endif
        }

        zMainMemCardQueryPost(0, 0, 0, FALSE);
#if GAMECUBE
        if (workArea) {
            RwFree(workArea);
        }
#endif
    }
}

static void zMainMemCardQueryPost(S32 bytesNeeded, S32 availOnDisk, S32 neededFiles, S32 showMsg)
{
    RwCamera* cam = NULL;
    RwRGBA bg = { 0, 0, 0, 0 };
    cam = iCameraCreate(FB_XRES, FB_YRES);
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdateWrapper(cam);
    render_mem_card_no_space(bytesNeeded, availOnDisk, neededFiles, showMsg != 0);
    RwCameraEndUpdate(cam);
    RwCameraShowRaster(cam, NULL, 1);
    iCameraDestroy(cam);
}

void zMainMemCardRenderText(const char* text, bool enabled)
{
    RwCamera* cam = NULL;
    RwRGBA bg = { 0, 0, 0, 0 };
    cam = iCameraCreate(FB_XRES, FB_YRES);
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdateWrapper(cam);
    RenderText(text, enabled);
    RwCameraEndUpdate(cam);
    RwCameraShowRaster(cam, NULL, 1);
    iCameraDestroy(cam);
}

static void zMainLoadFontHIP()
{
    S32 bootVersionNumber = 0;

    xMemPushBase();

    zSceneLoadPackFile(IDTAG('F','O','N','T'), XST_OPTS_HIP, false);
}

// UNUSED (code from Rat GC)
const char* zStealthDebugGetAssertionInfo()
{
    const char* sceneStr = globals.sceneCur ? (const char*)&globals.sceneCur->sceneID : NULL;
    if (!sceneStr)
        sceneStr = "????";
    xVec3 pos = { 0.0f, 0.0f, 0.0f };
    if (ZPLAYER && ZPLAYER->frame)
        pos = ZPLAYER->frame->mat.pos;

    char playerstring[16];
    sprintf(playerstring, "%c%c%c%c", globals.playerTag >> 24, (globals.playerTag >> 16) & 0xFF,
            (globals.playerTag >> 8) & 0xFF, globals.playerTag & 0xFF);

    static char buffer[128];
    const char* config = "MASTER";
    sprintf(buffer, "%d %d\t%s\t%c%c%c%c\t%.4f %.4f %.4f\t%s", BUILDNUM, 0, config, sceneStr[3],
            sceneStr[2], sceneStr[1], sceneStr[0], pos.x, pos.y, pos.z, playerstring);
    return buffer;
}

// UNUSED (code from Rat GC)
const char* zStealthDebugGetAssertionHeader()
{
    return "BUILD\tCONFIG\tSCENE\tPOS\tPLAYER";
}

static void DisplayExitCard(U32 assetID, F32 min_time, F32 max_time);

#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
S32 percentageDone;

void zMainShowProgressBar(S32 percentage)
{
    extern S32 sFirstBoot;

    if (!sFirstBoot && globals.asyncLoadingScreen)
        return;

    if (percentage >= 0)
        percentageDone = percentage;
    if (percentageDone > 100)
        percentageDone = 100;

    const char* loadingText = xTextFindString("UI TXT LOADING");
    if (!loadingText || !*loadingText)
        loadingText = "Loading";

    S32 spotToInsertColor = textstrlen(loadingText) * percentageDone / 100;
    if (spotToInsertColor < 0)
        spotToInsertColor = 0;
    if (spotToInsertColor > textstrlen(loadingText))
        spotToInsertColor = textstrlen(loadingText);
    char textBuffer[128];
    char* working;
    const char* restOfString;
    strcpy(textBuffer, "{font=0}{h*2}{w*2}");
    working = textBuffer + strlen(textBuffer);
    textstrncpy(working, loadingText, spotToInsertColor, &working, &restOfString);
    strcpy(working, "{color=FFFFFFFF}");
    strcat(working, restOfString);
    strcat(working, "{~:c}");

    RwCamera* cam = NULL;
    RwRGBA bg = { 0, 0, 0, 0 };
    cam = iCameraCreate(FB_XRES, FB_YRES);
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdateWrapper(cam);

    xColor c1 = { 0xFF, 0xE6, 0x00, 0xFF };
    static xtextbox backGroundTexture = xtextbox::create(xfont::create(0, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f, c1));

    const char* str = xTextFindString("startup_loading_background");
    if (!str) {
        backGroundTexture.set_text("");
    } else {
        backGroundTexture.set_text(str);
    }

    backGroundTexture.bounds = screen_bounds;
    backGroundTexture.bounds.contract(0.1f);
    backGroundTexture.bounds.h = backGroundTexture.yextent();
    backGroundTexture.bounds.y = 0.5f - 0.5f * backGroundTexture.bounds.h;
    backGroundTexture.render();

    RenderText(textBuffer, true);

    RwCameraEndUpdate(cam);
    RwCameraShowRaster(cam, NULL, 1);

    iCameraDestroy(cam);
}
#endif
