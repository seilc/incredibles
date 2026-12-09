#ifndef ZFLAMETHROWERASSET_H
#define ZFLAMETHROWERASSET_H

#include "xDynAsset.h"
#include "xColor.h"
#include "xVec3.h"

struct zFlameThrowerAsset : xDynAsset
{
    enum { VERSION = 3 };

    xVec3 position;
    union
    {
        xVec3 rotation;
        xVec3 direction;
    };
    U8 visible;
    F32 on_length;
    F32 off_length;
    xColor color;
    S32 damage;
    F32 knockback;
    F32 damage_radius;
};

#endif
