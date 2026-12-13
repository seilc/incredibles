#ifndef ZINTERACTIONASSET_H
#define ZINTERACTIONASSET_H

#include "xDynAsset.h"

struct zTurnAsset : xDynAsset
{
    U32 forwardScript;
    U32 backwardScript;
    U32 turnObject;
    F32 increment;
    F32 turnRate;
    F32 restoreRate;
    S32 goalIncrement;
    S32 minIncrement;
    S32 maxIncrement;
    U32 turnFlags;
};

struct zLaunchAsset : xDynAsset
{
    U32 launchType;
    U32 launchObject;
    U32 targetAsset;
    F32 gravity;
    F32 height;
    U32 leaves_bone;
    U32 launchFlags;
};

// zLiftAsset::liftFlags
#define k_ZLIFT_TILT 0x1 // GUESSED NAME

struct zLiftAsset : xDynAsset
{
    U32 forwardScript;
    U32 backwardScript;
    U32 liftObject;
    U32 standPointer;
    F32 buttonFreq;
    F32 progressSpeed;
    F32 slipSpeed;
    F32 finalPos;
    F32 tossSpeed;
    F32 dropGravity;
    U32 liftFlags;
};

#endif
