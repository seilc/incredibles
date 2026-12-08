#ifndef ZPLATFORM_H
#define ZPLATFORM_H

#include "xEntDrive.h"
#include "xEntMotion.h"
#include "zEnt.h"
#include "iSnd.h"

struct xMovePoint;
struct xPlatformAsset;
struct zDestructible;
struct zPlatFMRunTime;

enum
{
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

void zPlatform_Shake(zPlatform* plat, F32, F32 ampl = 0.2f, F32 freq = 12.0f * PI);
void zPlatform_Mount(zPlatform* plat);
void zPlatform_Dismount(zPlatform* plat);

#endif
