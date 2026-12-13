#ifndef IMATH_H
#define IMATH_H

#include "types.h"

#include <dtrigf.h>

#define iabs(x) (float)(__fabs((float)(x))) // GUESSED NAME

F32 isin(F32 f);
F32 icos(F32 f);
F32 itan(F32 f);

#endif
