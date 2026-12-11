#ifndef ZUIBOXASSET_H
#define ZUIBOXASSET_H

#include "zUIAsset.h"
#include "xColor.h"

struct zUIBoxAsset : zUIAsset
{
    struct Part
    {
        U32 image;
        xColor color;
        F32 u1;
        F32 v1;
        F32 u2;
        F32 v2;
        F32 u3;
        F32 v3;
        F32 u4;
        F32 v4;
        S32 rotation;
        bool enabled;
        U8 pad[3];
    };

    Part parts[9];
    F32 borderWidth;
    F32 borderHeight;
    F32 widthPerUV;
    F32 heightPerUV;
    F32 centerWidthPerUV;
    F32 centerHeightPerUV;
    bool scaleHSide;
    bool scaleVSide;
    bool scaleCenter;
    bool stretchUVsOnMotionScale;
#if !IN_JUL19
    bool forceAlphaWrite;
#endif
};

#endif
