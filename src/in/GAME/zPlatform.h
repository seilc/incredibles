#ifndef ZPLATFORM_H
#define ZPLATFORM_H

#include "xEntDrive.h"
#include "xEntMotion.h"
#include "zDestructible.h"
#include "zEnt.h"
#include "iSnd.h"

struct xMovePoint;
struct xPlatformAsset;
struct xSerial;

enum
{
    // GUESSED NAMES, except ePlatformTypeMech, ePlatformTypePaddle
    ePlatformTypeER,
    ePlatformTypeOrbit,
    ePlatformTypeSpline,
    ePlatformTypeMP,
    ePlatformTypeMech,
    ePlatformTypePen,
    ePlatformTypeConvBelt,
    ePlatformTypeFalling,
    ePlatformTypeFR,
    ePlatformTypeBreakaway,
    ePlatformTypeSpringboard,
    ePlatformTypeTeeter,
    ePlatformTypePaddle,
    ePlatformTypeFM
};

#define ZPLATFM_NUMEVENTS 13 // GUESSED NAME

struct zPlatFMRunTime
{
    U32 flags;
    F32 tmrs[ZPLATFM_NUMEVENTS];
    F32 ttms[ZPLATFM_NUMEVENTS];
    F32 atms[ZPLATFM_NUMEVENTS];
    F32 dtms[ZPLATFM_NUMEVENTS];
    F32 vms[ZPLATFM_NUMEVENTS];
    F32 dss[ZPLATFM_NUMEVENTS];
    F32 total_change[ZPLATFM_NUMEVENTS];
};

struct zPlatform : zEnt
{
    xPlatformAsset* plat_asset;
    xEntMotion motion;
    U16 state;
    U16 plat_flags;
    F32 tmr;
    S32 ctr;
    xMovePoint* src;
    xModelInstance* am;
    xModelInstance* bm;
    S32 moving;
    xEntDrive drv;
    zPlatFMRunTime* fmrt;
    zDestructible* destructible;
    F32 elapsedTime;
    xEntOpacity opacity;
    iSndHandle sndID;
};

void zPlatform_ScenePrepare();
void zPlatform_Init(void* plat, void* asset);
void zPlatform_Init(zPlatform* plat, xEntAsset* asset);
void zPlatform_Setup(zPlatform* plat, xScene* sc);
void zPlatform_Save(zPlatform* ent, xSerial* s);
void zPlatform_Load(zPlatform* ent, xSerial* s);
void zPlatform_ReReset(zPlatform* plat, xScene*);
void zPlatform_Reset(zPlatform* plat, xScene* sc);
void zPlatform_PaddleStartRotate(xEnt* entplat, S32 direction, S32 stutter);
void zPlatformBreakaway_Update(zPlatform* plat, xScene* sc, F32 dt);
void zPlatform_Update(xEnt* entplat, xScene* sc, F32 dt);
void zPlatform_Move(xEnt* entplat, xScene* s, F32 dt, xEntFrame* frame);
void zPlatform_Shake(zPlatform* plat, F32, F32 ampl = 0.2f, F32 freq = 12.0f * M_PI);
void zPlatform_Mount(zPlatform* plat);
void zPlatform_Dismount(zPlatform* plat);
void zPlatformEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID);

#endif
