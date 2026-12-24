#ifndef IMATH_H
#define IMATH_H

#include "types.h"

#include <cmath>

inline F32 isin(F32 f)
{
    return std::sinf(f);
}
inline F32 icos(F32 f)
{
    return std::cosf(f);
}
inline F32 itan(F32 f)
{
    return std::tanf(f);
}

#endif
