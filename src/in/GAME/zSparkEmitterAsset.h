#ifndef ZSPARKEMITTERASSET_H
#define ZSPARKEMITTERASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

struct zSparkEmitterAsset : xDynAsset
{
    bool initially_on : 1;
    U32 attach_obj_id;
    xVec3 position;
    F32 yaw;
    F32 pitch;
    F32 dir_vary;
    F32 period;
    F32 lifetime_min;
    F32 lifetime_rand;
    F32 velocity_min;
    F32 velocity_rand;
    S32 num_sparks;
};

#endif
