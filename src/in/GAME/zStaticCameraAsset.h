#ifndef ZSTATICCAMERAASSET_H
#define ZSTATICCAMERAASSET_H

#include "xDynAsset.h"

struct zStaticCameraAsset : xDynAsset
{
    F32 x;
    F32 y;
    F32 z;
    F32 blend_time;
    F32 fovfilter_period;
    F32 start_fov;
    F32 end_fov;
};

#endif
