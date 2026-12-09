#ifndef XTABLEASSET_H
#define XTABLEASSET_H

#include "xBaseAsset.h"

struct xTableAsset : xBaseAsset
{
    U32 version;
    U32 numRows;
};

#endif
