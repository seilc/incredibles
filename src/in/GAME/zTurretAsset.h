#ifndef ZTURRETASSET_H
#define ZTURRETASSET_H

#include "xColor.h"
#include "xDynAsset.h"
#include "xSndMgr.h"
#include "xVec3.h"

#define MAX_TURRET_GUNS 2 // GUESSED NAME

struct zTurretAsset : xDynAsset
{
    U32 baseObject;
    U32 gunObject;
    F32 yawRange;
    F32 yawSpeed;
    F32 pitchRange;
    F32 pitchSpeed;
    F32 recoveryTime;
    F32 overheatFraction;
    F32 coolingSpeed;
    F32 overheatTime;
    S16 hitPoints;
    U16 damage;
    xVec3 cameraOffset;
    U32 finalPointer;
    xColor laserColor;
    xVec3 offsets[MAX_TURRET_GUNS];
    F32 laserLength;
    F32 laserThickness;
    F32 laserSpeed;
    union
    {
        U32 laserSoundGroupId;
        xSndGroupHandle laserSoundGroup;
    };
    union
    {
        U32 targetTextureId;
        RwRaster* targetTextureRaster;
    };
    F32 targetTextureSizeX;
    F32 targetTextureSizeY;
};

#endif
