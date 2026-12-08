#ifndef ZICONASSET_H
#define ZICONASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

struct zIconAsset : xDynAsset
{
    xVec3 position;
    F32 yaw;
    F32 pitch;
    F32 roll;
    F32 radius;
    U32 flags;
};

#endif
