#ifndef ZBULLETTIMEASSET_H
#define ZBULLETTIMEASSET_H

#include "xDynAsset.h"

class zBulletTimeAsset : public xDynAsset
{
public:
    F32 frequency;
    F32 fadeout;
    F32 originaltimer;
    F32 originalscale;
    U8 global;
};

#endif
