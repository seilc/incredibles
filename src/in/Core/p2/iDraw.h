#ifndef IDRAW_H
#define IDRAW_H

#include "types.h"

inline void iDrawBegin() {}
inline void iDrawEnd() {}

void iDrawSetFBMSK(U32 abgr, U32 setMask = 0xFFFFFFFF, bool plusFrame2 = true);
void iDrawSetFBA1(S32 value);
void iDrawSetTEST2(S32 value);

extern U32 lastSetFBMSK;

inline U32 iDrawGetFBMSK()
{
    return lastSetFBMSK;
}

void iDrawSetDisplayOffset(F32 x, F32 y);

#endif
