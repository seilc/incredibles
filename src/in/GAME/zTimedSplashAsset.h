#ifndef ZTIMEDSPLASHASSET_H
#define ZTIMEDSPLASHASSET_H

#include "xDynAsset.h"
#include "xMath3.h"

struct zTimedSplashAsset : xDynAsset
{
    xVec3 position;
    U32 motion_type;
    U32 soundgroup;
};

#endif
