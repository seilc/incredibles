#ifndef ZGRASSMESHASSET_H
#define ZGRASSMESHASSET_H

#include "xBaseAsset.h"
#include "xVec3.h"

struct zGrassMeshAsset : xBaseAsset
{
    S32 numVertices;
    S32 numFaces;
    xVec3 min;
    xVec3 max;
};

struct zGrassMeshVertex
{
    xVec3 position;
    F32 height;
    xVec3 normal;
    U8 r;
    U8 g;
    U8 b;
    U8 a;
};

struct zGrassMeshFace
{
    U16 a;
    U16 b;
    U16 c;
};

#endif
