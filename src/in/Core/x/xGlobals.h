#ifndef XGLOBALS_H
#define XGLOBALS_H

#include "xMath3.h"
#include "xPad.h"
#include "xUpdateCull.h"
#include "iFog.h"
#include "iSnd.h"
#include "iTime.h"

#include <rpworld.h>

struct zScene;
struct zPlayer;
struct xCamGroup;
struct xCamScreen;

enum sceDemoEndReason
{
    SCE_DEMO_ENDREASON_ATTRACT_INTERRUPTED,
    SCE_DEMO_ENDREASON_ATTRACT_COMPLETE,
    SCE_DEMO_ENDREASON_PLAYABLE_INACTIVITY_TIMEOUT,
    SCE_DEMO_ENDREASON_PLAYABLE_GAMEPLAY_TIMEOUT,
    SCE_DEMO_ENDREASON_PLAYABLE_COMPLETE,
    SCE_DEMO_ENDREASON_PLAYABLE_QUIT,
    SCE_DEMO_ENDREASON_NETCONFIG_REQUEST,
    SCE_DEMO_ENDREASON_NETCONFIG_COMPLETE
};

struct PS2DemoGlobals
{
    U16 language;
    U16 aspect;
    U16 play_mode;
    U16 inactive_timeout;
    U16 gameplay_timeout;
    sceDemoEndReason exit_code;
    U32 FMV_playing : 1;
    U32 more_padding : 31;
    F32 bail_timer;
    F32 inactive_timer;
    F32 gameplay_timer;
    char subdir[16];
    U16 quit;
    U16 vmode;
};

struct xGlobals
{
    xCamGroup* cam;
    xCamScreen* screen;
    xVec4 frustplane[12];
    union
    {
        struct
        {
            xPad* pad0;
            xPad* pad1;
            xPad* pad2;
            xPad* pad3;
        };
        xPad* pad[4];
    };
    S32 profile;
    char profFunc[6][128];
    xUpdateCullMgr* updateMgr;
    S32 sceneFirst;
    char sceneStart[32];
    RpWorld* currWorld;
    iFogParams fog;
    iFogParams fogA;
    iFogParams fogB;
    iTime fog_t0;
    iTime fog_t1;
    S32 option_vibration;
    S32 option_subtitles;
    U32 slowdown;
    F32 update_dt;
    S16 ForceCinematic;
    S32 useHIPHOP;
    bool NoMusic;
    bool NoCutscenes;
    bool NoPadCheck;
    char currentActivePad;
    bool firstStartPressed;
    bool fromLauncher;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool skipAssertWithController;
#endif
    bool FlashWIP;
    bool inLoadingScreen;
    bool LoadingScene;
    bool InitializingLoadingScreen;
    bool ForceMono;
    U32 minVSyncCnt;
    bool dontShowPadMessageDuringLoadingOrCutScene;
    bool autoSaveFeature;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool skipAsserts;
    bool beforeFirstFrame;
#endif
    S32 asyncLoadingScreen;
    S32 asyncLoadingFlags;
    char fromLauncherUser[32];
    zPlayer* ___player_ent_dont_use_directly;
    zScene* sceneCur;
    zScene* scenePreload;
    PS2DemoGlobals* PS2demo;
    char watermark[127];
    U8 watermarkAlpha;
    F32 watermarkSize;
};

extern xGlobals* xglobals;

#if PS2
inline bool IsPS2Demo() { return xglobals->PS2demo != NULL; }
#else
inline bool IsPS2Demo() { return false; }
#endif

extern U32 FB_XRES;
extern U32 FB_YRES;

#endif
