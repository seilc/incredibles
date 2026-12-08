#ifndef ZWATERHOSEASSET_H
#define ZWATERHOSEASSET_H

#include "xDynAsset.h"
#include "xColor.h"
#include "xVec3.h"

struct zWaterhoseAsset : xDynAsset
{
    enum { VERSION = 2 };

    xVec3 startPos;
    xVec3 endPos;
    xColor color;
    U32 sound;
    U32 soundHit;
};

#endif
