#ifndef XTRIGGERASSET_H
#define XTRIGGERASSET_H

#include "xMath3.h"

struct xTriggerAsset
{
    xVec3 p[4];
    xVec3 direction;
    U32 flags;
};

// xTriggerAsset::flags
enum
{
    eDirectionalTrigger = 0x1 // GUESSED NAME
};

#endif
