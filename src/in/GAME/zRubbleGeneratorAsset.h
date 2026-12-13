#ifndef ZRUBBLEGENERATORASSET_H
#define ZRUBBLEGENERATORASSET_H

#include "xDynAsset.h"
#include "xSnd.h"

enum zRubbleLandType
{
    ezRubbleLandType_None,
    ezRubbleLandType_Dust,
    ezRubbleLandType_ForceSize = FORCEENUMSIZEINT
};

// zRubbleGeneratorAsset::flags
// GUESSED NAMES
#define k_ZRUBBLEGENERATORASSET_START_ON 0x1
#define k_ZRUBBLEGENERATORASSET_INITIAL_GENERATION 0x2

struct zRubbleGeneratorAsset : xDynAsset
{
    U32 flags;
    U32 spawnFrom;
    U32 spawnTo;
    U32 modelCount;
    U32 modelOffset;
    F32 spawnRate;
    U32 spawnLimit;
    F32 minVelocity;
    F32 maxVelocity;
    U32 minRotations;
    U32 maxRotations;
    zRubbleLandType landEffectType;
    U32 repeatType;
    union
    {
        U32 launchSoundGroupId;
        xSndGroupHandle launchSoundGroup;
    };
    union
    {
        U32 landSoundGroupId;
        xSndGroupHandle landSoundGroup;
    };
};

#endif
